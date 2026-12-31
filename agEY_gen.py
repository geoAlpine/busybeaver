# gen.py (agent EY): left-side grammar DFA = 0* P B' with B' = prefix(B) . junk*, x window K x position parity M.
# The junk state J (absorbing) can be entered from any body state; a word that dies inside 0*P goes to DEAD (last state).
# Window/parity are kept as DFA information (minimization keeps them). usage: gen.py P B K M out.dfa [JW]
#   JW=1: window/parity only in states whose grammar set is {J} (pure junk); else everywhere.
import sys, os; sys.path.insert(0,'.'); from agEY_redfa import parse, build, NFA, minimize, write
P=sys.argv[1]; B=sys.argv[2]; K=int(sys.argv[3]); M=int(sys.argv[4]); fn=sys.argv[5]; JW=len(sys.argv)>6 and sys.argv[6]=='1'
n=NFA(); s1,f1=build(n,parse('0*('+P+')')); nb0=len(n.eps); s2,f2=build(n,parse(B)); nb1=len(n.eps)
n.eps[f1].append(s2); J=n.new(); body=set(range(nb0,nb1))
def cl(S):
    st=list(S); S=set(S)
    while st:
        u=st.pop()
        for v in n.eps[u]:
            if v not in S: S.add(v); st.append(v)
    return S
# alive: can reach f2 or is body/J
rev={}
for u in range(len(n.eps)):
    for v in n.eps[u]: rev.setdefault(v,[]).append(u)
    for c,v in n.tr[u]: rev.setdefault(v,[]).append(u)
alive=set([f2,J])|body; st=list(alive)
while st:
    v=st.pop()
    for u in rev.get(v,[]):
        if u not in alive: alive.add(u); st.append(u)
JALL=os.environ.get('JALL')
started_flag=[False]
def step_set(S,b):
    T=set()
    for u in S:
        if u==J: T.add(J); continue
        for c,v in n.tr[u]:
            if c==b: T.add(v)
        if u in body or (JALL and started_flag[0]): T.add(J)
    T=cl(T); return frozenset(x for x in T if x in alive)
mask=(1<<K)-1
S0=frozenset(x for x in cl([s1]) if x in alive)
S0=step_set(S0,0); assert step_set(S0,0)==S0
def step(s,b):
    S,w,p,started=s
    started_flag[0]=started or b==1
    T=step_set(S,b); started=started or b==1
    if not T: return ('DEAD',)
    w2=((w<<1)|b)&mask; p2=(p+1)%M if started else 0
    if JW and T!=frozenset([J]): w2=0; p2=0
    return (T,w2,p2,started)
s0=(S0,0,0,False); idx={s0:0}; L=[s0]; tr=[]; i=0
while i<len(L):
    if L[i]==('DEAD',): tr.append([i,i]); i+=1; continue
    row=[]
    for b in (0,1):
        t=step(L[i],b)
        if t not in idx: idx[t]=len(L); L.append(t)
        row.append(idx[t])
    tr.append(row); i+=1
import os
FULL=os.environ.get('FULL')
lab=[('D',) if s==('DEAD',) else ((s[0] - {J}) if FULL else None, s[1],s[2]) for s in L]; key={}; cls=[key.setdefault(x,len(key)) for x in lab]
nd,order,m,c=minimize(tr,cls)
deadi=[i for i,o in enumerate(order) if L[o]==('DEAD',)]
N=len(nd)
if deadi:
    kk=deadi[0]; perm=[x for x in range(N) if x!=kk]+[kk]; inv={o:i for i,o in enumerate(perm)}
    nd=[[inv[nd[o][0]],inv[nd[o][1]]] for o in perm]; order=[order[o] for o in perm]
else:
    nd.append([N,N]); order.append(None)
assert nd[0][0]==0
def nm(s):
    if s is None or s==('DEAD',): return 'DEAD'
    S,w,p,_=s; g='J' if S==frozenset([J]) else ('j' if J in S else 'g')
    return '%s%d/%s/%d'%(g,len(S),format(w,'0%db'%K) if K else '',p)
write(fn,nd,[nm(L[o]) if o is not None else 'DEAD' for o in order]); print(len(nd),'states (dead last)',file=sys.stderr)
