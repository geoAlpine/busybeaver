# tagged.py (agent EY): DFA for the union of regexes R_i (each prefix-closed), keeping which alternatives are alive in the
# state label (so minimization does not merge different alternatives). Optional exact suffix window K and junk suffix <= k
# (junk: after any alive state, up to k free symbols; the window keeps the last K symbols).  Dead state last.
# usage: tagged.py k K out.dfa R_1 R_2 ...
import sys; sys.path.insert(0,'.'); from agEY_redfa import parse, build, NFA, minimize, write
k=int(sys.argv[1]); K=int(sys.argv[2]); fn=sys.argv[3]; R=sys.argv[4:]
n=NFA(); starts=[]; finals=[]; tag={}
for i,r in enumerate(R):
    a=len(n.eps); s,f=build(n,parse(r)); b=len(n.eps)
    for x in range(a,b): tag[x]=i
    starts.append(s); finals.append(f)
def cl(S):
    st=list(S); S=set(S)
    while st:
        u=st.pop()
        for v in n.eps[u]:
            if v not in S: S.add(v); st.append(v)
    return S
rev={}
for u in range(len(n.eps)):
    for v in n.eps[u]: rev.setdefault(v,[]).append(u)
    for c,v in n.tr[u]: rev.setdefault(v,[]).append(u)
alive=set(finals); st=list(alive)
while st:
    v=st.pop()
    for u in rev.get(v,[]):
        if u not in alive: alive.add(u); st.append(u)
mask=(1<<K)-1
def step(s,b):
    S,w=s; T=set()
    for (u,j) in S:
        if j==0:
            for c,v in n.tr[u]:
                if c==b: T.add((v,0))
        if j<k: T.add((u,j+1))
    T2=set()
    for (u,j) in T:
        if j==0:
            for v in cl([u]):
                if v in alive: T2.add((v,0))
        else: T2.add((u,j))
    T2=frozenset(T2)
    return (T2,((w<<1)|b)&mask if T2 else 0)
S0=frozenset((v,0) for s in starts for v in cl([s]) if v in alive)
s0=(S0,0); S1=step(s0,0)
assert step(S1,0)==S1, 'leading zeros not absorbed'
s0=S1
idx={s0:0}; L=[s0]; tr=[]; i=0
while i<len(L):
    row=[]
    for b in (0,1):
        t=step(L[i],b)
        if t not in idx: idx[t]=len(L); L.append(t)
        row.append(idx[t])
    tr.append(row); i+=1
lab=[(frozenset(tag[u] for (u,j) in s[0]), s[1] if s[0] else -1) for s in L]; key={}; cls=[key.setdefault(x,len(key)) for x in lab]
nd,order,m,c=minimize(tr,cls)
deadi=[i for i,o in enumerate(order) if not L[o][0]]
N=len(nd)
if deadi:
    kk=deadi[0]; perm=[x for x in range(N) if x!=kk]+[kk]; inv={o:i for i,o in enumerate(perm)}
    nd=[[inv[nd[o][0]],inv[nd[o][1]]] for o in perm]; order=[order[o] for o in perm]
else: nd.append([N,N]); order.append(None)
assert nd[0][0]==0
names=[]
for o in order:
    if o is None or not L[o][0]: names.append('DEAD'); continue
    S,w=L[o]; tags=sorted(set(tag[u] for (u,j) in S)); jm=max(j for (u,j) in S)
    names.append('t%s/j%d/%s'%(','.join(map(str,tags)) if len(tags)<6 else '%d tags'%len(tags), jm, format(w,'0%db'%K) if K else ''))
write(fn,nd,names); print(len(nd),'states (dead last)',file=sys.stderr)
