# build "junk (<= J runs) then zone" DFAs for both sides by subset construction (automata only; no machine)
import sys
J=int(sys.argv[1]); out=sys.argv[2]
def side(zone, zstart, zacc):
    # NFA states: ('z',q) zone; ('j',k,b) junk; 'st'
    def eps(S):
        S=set(S)
        for x in list(S):
            if x=='st' or x[0]=='j': S|={('z',q) for q in zstart}
        return frozenset(S)
    def step(S,b):
        T=set()
        for x in S:
            if x=='st': T.add(('j',1,b))
            elif x[0]=='j':
                _,k,c=x
                if c==b: T.add(x)
                elif k<J: T.add(('j',k+1,b))
            else:
                n=zone[x[1]][b]
                if n is not None: T.add(('z',n))
        return eps(T)
    def acc(S): return any(x[0]=='z' and zacc[x[1]] for x in S if x!='st')
    seeds=[eps({'st'})]+[frozenset({('z',q)}) for q in zone]
    return seeds,step,acc
# right zone: y0,y1,y2 (zeros since last 1 mod 3); 1 only at y2
zR={'y0':['y1',None],'y1':['y2',None],'y2':['y0','y0']}
# also a first 0-run of any length: c
zR['c']=['c','y0']
R=side(zR,['c'],{'y0':1,'y1':1,'y2':1,'c':1})
# left zone: S start of run, O odd, E even, Z blank
zL={'S':[None,'O'],'O':['S','E'],'E':['Z','O'],'Z':['Z',None]}
L=side(zL,['S','Z'],{'S':0,'O':0,'E':1,'Z':1})
states=[];idx={};rows=[];names=[]
def build(sd,tag):
    seeds,step,acc=sd
    todo=list(seeds)
    for s in seeds:
        if (tag,s) not in idx: idx[(tag,s)]=len(states); states.append((tag,s))
    i0=len(rows)
    k=0
    while k<len(states):
        t,s=states[k]
        if t==tag and k>=i0 and len(rows)<=k:
            r=[]
            for b in (0,1):
                n=step(s,b)
                if (tag,n) not in idx: idx[(tag,n)]=len(states); states.append((tag,n))
                r.append(idx[(tag,n)])
            rows.append((1 if acc(s) else 0,r[0],r[1]))
        k+=1
build(L,'L'); nL=len(states); build(R,'R')
# dead states are just empty sets
f=open(out,'w'); f.write("%d\n"%len(rows))
for a,d0,d1 in rows: f.write("%d %d %d\n"%(a,d0,d1))
f.close()
def nm(s): return ",".join(sorted("%s"%(x if x=='st' else "".join(map(str,x))) for x in s))
for i,(t,s) in enumerate(states): print(i,t,nm(s),file=sys.stderr)
print("LSTATES",nL)
