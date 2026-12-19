"""agAW_law.py (agent AW, 2026-12-19): #10 1RB0LD_0RC0LE_1RD1RA_0RE1RF_1LF0RC_0LA---, exact phase law check.
Reads agAV_ends MODE 1 output (left visits; C does all machine stepping), parses each left visit into
    (L, [(f1,c1,e1), ..., (fK,cK,eK)])     tape  m2 x^L [f1]Y^c1 x^e1 ... [fK]Y^cK m2   (segment K = the counter N)
(a lone marker m followed by x^(e+1) is the segment (1,0,e): the gap word 12 = y is m x),
applies the phase law `step` (AGAW_2026-12-19.md section 2) until L reaches the next left visit's L, and compares
the whole state.  Usage: python3 agAW_law.py lv.txt [-v]
No machine stepping here: one law application per phase."""
import sys
def parse(toks):
    res=[]
    def push(s,k):
        if k<=0: return
        if res and res[-1][0]==s: res[-1][1]+=k
        else: res.append([s,k])
    buf=''
    def flush():
        nonlocal buf
        i=0
        while i<len(buf):
            if buf.startswith('110',i): push('Y',1); i+=3
            elif buf[i]=='2': push('x',1); i+=1
            elif buf.startswith('12',i): push('y',1); i+=2
            elif buf.startswith('01',i): push('X',1); i+=2
            elif buf[i]=='1': push('m',1); i+=1
            else: push('?'+buf[i],1); i+=1
        buf=''
    for t in toks:
        if t=='<H>': continue
        if '^' in t:
            w,n=t.split('^'); n=int(n)
            if w in ('2','110','12','01'):
                flush(); push({'2':'x','110':'Y','12':'y','01':'X'}[w],n); continue
            buf+=w*n
        else: buf+=t
    flush(); return res
def tup(r):
    if not r or r[0]!=['m',2]: return None
    i=1; L=0
    if i<len(r) and r[i][0]=='x': L=r[i][1]; i+=1
    segs=[]
    while i<len(r) and r[i]!=['m',2]:
        f=c=e=0
        if r[i]==['m',1]:
            i+=1
            if i<len(r) and r[i][0]=='x': e=r[i][1]; i+=1
            segs.append((1,0,e-1)) if e>=1 else segs.append((2,0,0)); continue
        if r[i][0]=='y': f=r[i][1]; i+=1
        if i<len(r) and r[i][0]=='Y': c=r[i][1]; i+=1
        if i<len(r) and r[i][0]=='x': e=r[i][1]; i+=1
        if f==0 and c==0 and e==0: return None
        if f>1: return None
        segs.append((f,c,e))
    if i!=len(r)-1: return None
    return L,segs
def load(fn):
    out=[]
    for line in open(fn):
        if not line.endswith('\n') or ':' not in line: continue
        T=int(line.split()[0]); t=tup(parse(line.split(':',1)[1].split()))
        out.append((T,t))
    return out
def step(L,s):
    """one phase of the observed phase law. returns ((L',segs'),info) or (None,reason)"""
    K=len(s)
    fl=[x[0] for x in s]
    lev=next((j for j in range(1,K) if fl[j]),None)
    if lev is None: return None,'overflow'
    Yt=[x[0]+x[1] for x in s]; e=[x[2] for x in s]
    cost=2*sum(Yt[:lev])+sum(e[:lev])
    nf=[L&1]+[e[i-1]&1 for i in range(1,lev+1)]
    Yt2=list(Yt); Yt2[0]-=1; Yt2[lev]-=1; e2=list(e); e2[lev-1]+=1
    f2=nf+fl[lev+1:]
    L2=L+3
    segs=[[f2[i],Yt2[i],e2[i]] for i in range(K)]   # [f,Yt,e]
    ev=''
    if Yt2[lev]==0:          # receiver exhausted: removed, x-runs merge, next flag toggles
        if lev==K-1: return None,'N-exhausted'
        segs[lev-1][2]+=segs[lev][2]
        segs[lev+1][0]^=segs[lev][0]
        del segs[lev]; ev+='M'
    if segs[0][1]==0:        # first segment exhausted: its x-run joins the left block, next flag toggles
        L2+=segs[0][2]; segs[1][0]^=segs[0][0]; del segs[0]; ev+='F'
    dF=sum(x[0] for x in segs)-sum(fl)
    num=L-cost+3+fl[0]+dF
    if num%2: return None,'odd'
    dN=num//2
    segs[-1][1]+=dN
    return (L2,[(f,Y-f,e) for f,Y,e in segs]),(lev,cost,dN,ev)
if __name__=='__main__':
    d=load(sys.argv[1]); from collections import Counter; C=Counter(); bad=[]
    for (T0,a),(T1,b) in zip(d,d[1:]):
        if not a or not b: C['unparsed']+=1; continue
        cur=a; info=[]
        while cur[0]<b[0]:
            r,inf=step(*cur)
            if r is None: info.append(inf); break
            cur=r; info.append(inf)
        if cur==b: C['ok %s'%('single' if len(info)==1 else 'multi')]+=1
        else:
            C['FAIL']+=1; bad.append((T0,a,b,cur,info))
    print(C)
    for T0,a,b,cur,info in bad:
        print(T0,'L',a[0],'->',b[0],'K',len(a[1]),'->',len(b[1]),'Nbefore',(sum(a[1][-1][:2]) if a[1] else 0),'events',[i if isinstance(i,str) else i[3] for i in info if isinstance(i,str) or i[3]][:6], 'nphases',len(info))
