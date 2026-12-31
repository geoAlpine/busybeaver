# agEY_redfa.py (agent EY, 2026-12-31): tiny regex -> DFA over {0,1}; writes tables only, steps no machine.
# redfa.py (agent EY): tiny regex -> minimal DFA over {0,1}; no machine stepping.
# regex syntax: 0 1 ( ) | * + ?  ; '.' = (0|1)
import sys
def parse(s):
    pos=[0]
    def peek(): return s[pos[0]] if pos[0]<len(s) else None
    def alt():
        a=[cat()]
        while peek()=='|': pos[0]+=1; a.append(cat())
        return ('alt',a) if len(a)>1 else a[0]
    def cat():
        a=[]
        while peek() not in (None,'|',')'): a.append(rep())
        return ('cat',a)
    def rep():
        x=atom()
        while peek() in ('*','+','?'):
            o=s[pos[0]]; pos[0]+=1; x=(o,x)
        return x
    def atom():
        c=peek(); pos[0]+=1
        if c=='(':
            x=alt(); assert peek()==')',s; pos[0]+=1; return x
        if c in '01': return ('ch',int(c))
        if c=='.': return ('alt',[('ch',0),('ch',1)])
        raise ValueError('bad char %r in %s'%(c,s))
    x=alt(); assert pos[0]==len(s),s; return x
class NFA:
    def __init__(s): s.eps=[]; s.tr=[]
    def new(s): s.eps.append([]); s.tr.append([]); return len(s.eps)-1
def build(n,x):
    t=x[0]
    if t=='ch':
        a=n.new(); b=n.new(); n.tr[a].append((x[1],b)); return a,b
    if t=='cat':
        a=n.new(); cur=a
        for y in x[1]:
            p,q=build(n,y); n.eps[cur].append(p); cur=q
        return a,cur
    if t=='alt':
        a=n.new(); b=n.new()
        for y in x[1]:
            p,q=build(n,y); n.eps[a].append(p); n.eps[q].append(b)
        return a,b
    p,q=build(n,x[1]); a=n.new(); b=n.new()
    n.eps[a].append(p); n.eps[q].append(b)
    if t in '*?': n.eps[a].append(b)
    if t in '*+': n.eps[q].append(p)
    return a,b
def todfa(rx):
    n=NFA(); s,f=build(n,parse(rx))
    def cl(S):
        st=list(S); S=set(S)
        while st:
            u=st.pop()
            for v in n.eps[u]:
                if v not in S: S.add(v); st.append(v)
        return frozenset(S)
    # co-reachability to f: prune dead NFA states -> dead subset
    rev={}
    for u in range(len(n.eps)):
        for v in n.eps[u]: rev.setdefault(v,[]).append(u)
        for c,v in n.tr[u]: rev.setdefault(v,[]).append(u)
    alive={f}; st=[f]
    while st:
        v=st.pop()
        for u in rev.get(v,[]):
            if u not in alive: alive.add(u); st.append(u)
    def cl2(S): return frozenset(x for x in cl(S) if x in alive)
    s0=cl2([s]); idx={s0:0}; order=[s0]; d=[]; i=0
    while i<len(order):
        S=order[i]; row=[]
        for c in (0,1):
            T=cl2([v for u in S for (cc,v) in n.tr[u] if cc==c])
            if T not in idx: idx[T]=len(order); order.append(T)
            row.append(idx[T])
        d.append(row); i+=1
    acc=[f in S for S in order]; dead=[len(S)==0 for S in order]
    return d,acc,dead
def minimize(d,cls):
    # Moore refinement; cls = initial class labels
    n=len(d); c=list(cls)
    while True:
        key={}; nc=[]
        for q in range(n):
            k=(c[q],c[d[q][0]],c[d[q][1]])
            if k not in key: key[k]=len(key)
            nc.append(key[k])
        if len(set(nc))==len(set(c)): c=nc; break
        c=nc
    # renumber from state 0 by BFS
    rep={}; order=[]; m={}
    st=[0]; m[c[0]]=0; order.append(0)
    i=0
    while i<len(order):
        q=order[i]
        for b in (0,1):
            r=d[q][b]
            if c[r] not in m: m[c[r]]=len(order); order.append(r)
        i+=1
    nd=[[m[c[d[q][0]]],m[c[d[q][1]]]] for q in order]
    return nd,order,m,c
def write(fn,d,names=None):
    with open(fn,'w') as g:
        g.write('%d 0\n'%len(d))
        for r in d: g.write('%d %d\n'%tuple(r))
    if names:
        with open(fn+'.names','w') as g:
            for x in names: g.write(str(x)+'\n')
