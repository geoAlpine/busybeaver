# agFT_check.py (agent FT): the birth maps against agFO_fast MODE 7 output (V lines around episode calls). Parsing + big-int formulas only.
import sys,re
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import agFT_bmap as bmap
from agFT_bmap import tok,WCLS,fmt
from collections import Counter
def vparse(line):
    m=re.match(r'V (\d+) n=(\d+) : (.*?)\| nu=(\d+) val=([0-9a-f]+) (\|.*)$',line)
    k,n,pre,nu,val,W=int(m.group(1)),int(m.group(2)),m.group(3).split(),int(m.group(4)),int(m.group(5),16),m.group(6).strip()
    digs=[tok(t) for t in pre]
    ok=all(d is not None for d in digs) and W in WCLS
    V=[(val>>(2*i))&3 for i in range(nu)]
    return dict(k=k,n=n,pre=digs,V=V,nu=nu,val=val,W=W,Wc=WCLS.get(W),ok=ok,digs=digs+[('3',0,s) for s in V])
Vs={};Rs={}
for line in open(sys.argv[1]):
    if line.startswith('V '): r=vparse(line.strip()); Vs[r['k']]=r
    elif line.startswith('R '):
        m=re.match(r'R (\d+) n=\d+ next=\d+ \| (.*)$',line.strip()); Rs[int(m.group(1))]=[e.strip()[3:] for e in m.group(2).split(';') if e.strip()]
C=Counter(); bad=[]
for k,evs in sorted(Rs.items()):
    if not evs or not (evs[0].startswith('CUT') or evs[0].startswith('D1 ')): continue
    typ=evs[0].split()[0]
    if k not in Vs or k+1 not in Vs: C[(typ,'noV')]+=1; continue
    a,b=Vs[k],Vs[k+1]
    if not (a['ok'] and b['ok']): C[(typ,'unparsed')]+=1; continue
    pr,err=bmap.birth_all(a)
    if err: C[(typ,'err',err)]+=1; continue
    n2,digs,W2,desc=pr
    ok=(n2==b['n'] and digs==b['digs'] and W2==b['Wc'])
    C[(typ,ok)]+=1
    if not ok: bad.append(k)
for kk,v in sorted(C.items(),key=str): print(v,kk)
print('bad',bad[:20])
