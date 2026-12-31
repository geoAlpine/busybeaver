# agET_chain.py (agent ET): dependency chains in a verbose agET_close log. Usage: python3 -I agET_chain.py LOG R WORD
# From a verbose agET_close64 log: for a word w dropped in round r, list the words dropped in round r-1 that occur
# (on the right side of the head, fully known) in w's printed open branch -> one dependency step.  Reads C output only.
import sys,re
log=open(sys.argv[1]).read().split('\n')
rnd=1; drop={}; branch={}; cur=None
for l in log:
    m=re.match(r'OPEN ([RL]) (\S+) ',l)
    if m: cur=(m.group(1),m.group(2)); drop[cur]=rnd; branch[cur]=[]; continue
    if l.startswith('round'): rnd+=1; cur=None; continue
    if cur and l.strip().startswith('t-'): branch[cur].append(l.split()[-1])
def deps(w):
    r=drop[w]; out=set()
    cand=[x for x in drop if drop[x]==r-1]
    for tape in branch[w]:
        h=tape.index('['); s=tape.replace('[','').replace(']','')
        right=s[h+1:]; left=s[:h]
        for side,word in cand:
            if side=='R' and word in right.replace('.','x'): out.add(('R',word))
            if side=='L' and word in left.replace('.','x'): out.add(('L',word))
    return r,sorted(out,key=lambda x:len(x[1]))
w=(sys.argv[2],sys.argv[3])
for _ in range(40):
    if w not in drop: break
    r,d=deps(w); print(r,w[0],w[1],'<- needs one of',len(d),':',' '.join(x[0]+':'+x[1] for x in d[:4]))
    if not d: break
    w=d[0]
