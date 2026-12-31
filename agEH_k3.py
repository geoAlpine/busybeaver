# agEH_k3.py (agent EH) -- summarizer only: parses agEE_fast / agEH_fast MODE 1 output; no machine loop
# summarizer: check K3 (deficit 3i of a CUT owner reaches the feeder: D_q -> D_{q-3i}, i=(f+3)/3; new prefix 1^{3K}0, K=i-2)
import sys,re,collections
C=collections.Counter()
def parse(toks):
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); d.append((int(p),int(s)))
        else: return None
    return d
for fn,init in ((sys.argv[1],31),(sys.argv[2],26)):
    prev=None; ev=[]
    for L in open(fn):
        if L.startswith('RA '): ev.append(L)
        if not L.startswith('RET #'): continue
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n,toks=int(m.group(1)),int(m.group(2)),m.group(3).split()
        d=parse(toks)
        cuts=[e for e in ev if e.startswith('RA CUT') and ' r=0 ' not in e]
        if prev and prev[0]>=init and len(cuts)==1 and d and prev[2] and not any(e.startswith('RA DP1') for e in ev):
            f=int(re.search(r' f=(\d+)',cuts[0]).group(1)); i=(f+3)//3; K=i-2
            pd=prev[2]; a=len(pd)
            while a>0 and pd[a-1][0]=='3': a-=1
            if a>0:
                q=pd[a-1][0]; newp=q-3*i
                exp=('3' if newp==1 else newp)
                got=d[a-1][0] if len(d)>=a else None
                same_prefix = d[:a-1]==pd[:a-1] or [x[0] for x in d[:a-1]]==[x[0] for x in pd[:a-1]]
                nxt = d[a][0] if len(d)>a else None
                expn = ('3' if K==1 else (3*K-2 if K>=2 else '3'))
                C[('feeder', 'ok' if (got==exp and same_prefix and (K==0 or nxt==expn)) else 'BAD q=%s i=%d got=%s nxt=%s'%(q,i,got,nxt))]+=1
        prev=(k,n,d); ev=[]
for k,v in C.items(): print(v,k)
