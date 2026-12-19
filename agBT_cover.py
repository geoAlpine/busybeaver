# agBT_cover.py -- agent BT, 2026-12-20. Reads "M2 ..." lines of agBT_u (M2PR=1) and classifies R = C(n-2) W tau V
# (W in C(even)*) against the turn rules of agBT_m2.rule (AGBT section 3). Python only tabulates C output.
import sys,re,collections
def expand(R):
    out=[]
    for t in R.split():
        m=re.match(r'(C|H|E1|E0)\((-?\d+)\)(?:\^(\d+))?$',t); k=int(m.group(3) or 1)
        out+= [(m.group(1),int(m.group(2)))]*k
    return out
def covered(n,toks):
    if not toks or toks[0]!=('C',n-2): return 'nostart'
    i=1
    while i<len(toks) and toks[i][0]=='C' and toks[i][1]>=0 and toks[i][1]%2==0: i+=1
    if i>=len(toks): return 'noend?'
    t=toks[i]; nxt=toks[i+1] if i+1<len(toks) else None; nn=toks[i+2] if i+2<len(toks) else None
    def s0(x): return x is None or not (x[0]=='C' and x[1]==-1)          # next cell 0 (blank counts)
    def s011(x): return x is not None and ((x[0]=='C' and x[1]>=0) or (x[0] in ('H','E1','E0') and x[1]>=1))
    if t==('C',-1): return 'C(-1).0' if s0(nxt) else 'X:C(-1).1'
    if t[0]=='C' and t[1]%2==1: return 'C(odd).0' if s0(nxt) else 'X:C(odd).1'
    if t[0]=='H' and t[1]%2==1: return 'H(odd).0' if s0(nxt) else 'X:H(odd).1'
    if t[0]=='H' and t[1]%2==0:
        if s011(nxt): return 'H(even).011'
        if nxt==('C',-1) and s0(nn): return 'H(even).10'
        return 'X:H(even).'+str(nxt)
    if t[0]=='E1' and t[1]%2==0: return 'E1(even)'
    if t[0]=='E0' and t[1]%2==1: return 'E0(odd)'
    return 'X:'+str(t)
c=collections.Counter(); ret=collections.Counter(); ex={}
for f in sys.argv[1:]:
    for l in open(f):
        if not l.startswith('M2 ') or ' ev=' not in l: continue
        n=int(re.search(r' n=(\d+)',l).group(1)); R=l.split(' R=')[1].split(' ev=')[0]; ev=l.split(' ev=')[1].strip()
        k=covered(n,expand(R)); c[k]+=1; ret[(k.startswith('X'),ev)]+=1; ex.setdefault(k,l.strip()[:200])
tot=sum(c.values())
for k,v in c.most_common(): print(v,k,'   e.g.',ex[k] if k.startswith('X') or k.startswith('no') else '')
print('total',tot,'covered',sum(v for k,v in c.items() if not k.startswith('X') and not k.startswith('no')))
for k,v in ret.items(): print(k,v)
