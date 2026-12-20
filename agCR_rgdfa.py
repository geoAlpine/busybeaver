# agCR_rgdfa.py (agent CR, 2026-12-20): left DFA from agCR_rgram output: the run-level K-testable language
# "every window of the last K runs (classes: exact below CAP, else length mod MOD) that occurs while reading is an observed gram".
# An unobserved gram leads to the garbage state '#'.  usage: python3 agCR_rgdfa.py K CAP MOD files... > l.dfa ; names to NAMES env file.
import sys,os
K=int(sys.argv[1]); CAP=int(sys.argv[2]); MOD=int(sys.argv[3])
obs=set()
for fn in sys.argv[4:]:
    for line in open(fn):
        t=line.split()
        if not t or t[0] in('HALT','OUT'): continue
        anch = len(t)>1 and t[1].startswith('^')
        toks=[x for x in t[1:] if x!='^']
        if toks and toks[0].startswith('^'): toks[0]=toks[0][1:]
        runs=[]
        for x in toks:
            if not x: continue
            sy=int(x[0])
            runs.append((sy, ('m',int(x[2:])) if x[1]=='m' else int(x[1:])))
        obs.add((anch,tuple(runs)))
def grow(cl):
    if isinstance(cl,int):
        l=cl+1
        return l if l<CAP else ('m',l%MOD)
    return ('m',(cl[1]+1)%MOD)
def step(s,a):
    if s=='#': return '#'
    anch,runs=s
    if anch and not runs and a==0: return s
    if runs and runs[-1][0]==a: runs=runs[:-1]+((a,grow(runs[-1][1])),)
    else: runs=runs+((a,1 if 1<CAP else ('m',1%MOD)),)
    if len(runs)>K: runs=runs[1:]; anch=False
    t=(anch,runs)
    return t if t in obs else '#'
start=(True,())
idx={start:0}; order=[start]; rows=[]; i=0
while i<len(order):
    s=order[i]; r=[]
    for a in (0,1):
        t=step(s,a)
        if t not in idx: idx[t]=len(order); order.append(t)
        r.append(idx[t])
    rows.append(r); i+=1
print(len(rows))
for r in rows: print(*r)
sys.stderr.write('states %d garbage %s\n'%(len(rows),'#' in idx))
if os.environ.get('NAMES'):
    def nm(s):
        if s=='#': return '#'
        anch,runs=s
        return ('^' if anch else '')+' '.join('%d%s'%(a,(str(c) if isinstance(c,int) else 'm%d'%c[1])) for a,c in runs)
    open(os.environ['NAMES'],'w').write('\n'.join('%d %s'%(i,nm(s)) for i,s in enumerate(order))+'\n')
