# agEI e0.py -- summarizer only (no machine loop): (E0) slack at every root return from agEH_fast/agEE_fast MODE 1 output.
# exact (E0) slack: min over prefix digits i of log2(intake_i) - need_i, intake_0 = 2^(j_root-1), gains D3 1/4, D_p 2^(j_p-2);
# Psi := (j_root-3) - 2#D3_pre - #D4_pre  (a lower bound of the exact slack); also J = sum_{prefix D_p, j>=3}(j_p-2), nu=|V|.
import sys,re
fn=sys.argv[1]; init=int(sys.argv[2])
def parse(toks):
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); d.append((int(p),int(s)))
        else: return None
    return d
rows=[]
for L in open(fn):
    if not L.startswith('RET #'): continue
    m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n=int(m.group(1)),int(m.group(2))
    if k<init or n<4: continue
    d=parse(m.group(3).split())
    if d is None: rows.append((k,n,None)); continue
    a=len(d)
    while a>0 and d[a-1][0]=='3': a-=1
    jr=(n-1)//3; lg=jr-1; ex=10**9
    for (p,s) in d[:a]:
        need=2 if p=='3' else 1
        ex=min(ex,lg-need)
        lg+= -2 if p=='3' else ((p-1)//3-2)
    nD3=sum(1 for p,s in d[:a] if p=='3'); nD4=sum(1 for p,s in d[:a] if p==4)
    J=sum((p-1)//3-2 for p,s in d[:a] if p!='3' and (p-1)//3>=3)
    psi=(jr-3)-2*nD3-nD4
    rows.append((k,n,(ex if a>0 else None,psi,J,len(d)-a,a,nD3,nD4)))
import collections
bad=[r for r in rows if r[2] and r[2][0] is not None and r[2][0]<0]
print('returns',len(rows),'unparsed',sum(1 for r in rows if r[2] is None),'exact-slack<0:',len(bad),bad[:3])
pv=[r for r in rows if r[2] and r[2][0] is not None]
print('min exact slack',min(r[2][0] for r in pv),'min Psi',min(r[2][1] for r in pv))
for r in sorted(pv,key=lambda r:r[2][1])[:6]: print('  low Psi',r[0],'n',r[1],'(slack,Psi,J,|V|,|pre|,#D3pre,#D4pre)=',r[2])
print('max J',max(r[2][2] for r in pv), 'max J-2|V|', max(r[2][2]-2*r[2][3] for r in pv))
print('max #pre digits',max(r[2][4] for r in pv),' max 2#D3pre+#D4pre',max(2*r[2][5]+r[2][6] for r in pv))
# first return after which slack>=0 forever
