# junk.py (agent EY): DFA for prefix(G)·Σ^{<=k} (G = regex), optionally x last-K-bits window; dead state last.
# usage: junk.py REGEX k K out.dfa
import sys; sys.path.insert(0,'.'); from agEY_redfa import todfa, minimize, write
rx=sys.argv[1]; k=int(sys.argv[2]); K=int(sys.argv[3]); fn=sys.argv[4]
d,acc,dead=todfa(rx)
gd,order,m,c=minimize(d,[1 if x else 0 for x in dead])
gdead=[i for i,q in enumerate(order) if dead[q]]; gdead=gdead[0] if gdead else -1
mask=(1<<K)-1
def step(S,b):
    st,w=S; T=set()
    for (g,j) in st:
        if j==0 and gd[g][b]!=gdead: T.add((gd[g][b],0))
        if j<k: T.add((g,j+1))
    T=frozenset(T)
    return (T, ((w<<1)|b)&mask if T else 0)
s0=(frozenset([(0,0)]),0)
idx={s0:0}; L=[s0]; tr=[]; i=0
while i<len(L):
    row=[]
    for b in (0,1):
        t=step(L[i],b)
        if t not in idx: idx[t]=len(L); L.append(t)
        row.append(idx[t])
    tr.append(row); i+=1
# minimize with dead class separate
cls=[(1 if s[0] else 0, s[1]) for s in L]
key={}; cls=[key.setdefault(x,len(key)) for x in cls]
nd,order2,m2,c2=minimize(tr,cls)
deadi=[i for i,o in enumerate(order2) if not L[o][0]]
n=len(nd)
if deadi:
    kk=deadi[0]; perm=[x for x in range(n) if x!=kk]+[kk]; inv={o:i for i,o in enumerate(perm)}
    nd=[[inv[nd[o][0]],inv[nd[o][1]]] for o in perm]
else:
    nd.append([n,n])
assert nd[0][0]==0
write(fn,nd); print(len(nd),'states (dead last)',file=sys.stderr)
