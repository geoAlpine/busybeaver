# text only: from HRW snapshots (created word while the front eats), measure per 5-token block: tokens eaten, tokens created, depth of rewrite at the created word's left end
import sys,re
from collections import Counter
sys.path.insert(0,'/home/bear/busybeaver')
from agHZ_load import real
r=real()
a=int(sys.argv[1]); f='/tmp/claude-1000/s/446330069410/scratchpad/hr/r%d.txt'%(a+1)
A=r[a][1]; n=len(A)
snaps=[]
for l in open(f,errors='replace'):
    if l.startswith('HRW a=0 '):
        m=int(re.search(r' m=(\d+) ',l).group(1)); w=l.split(':',1)[1].split(); snaps.append((m,w))
rew=Counter(); ex=[]
for (m0,w0),(m1,w1) in zip(snaps,snaps[1:]):
    # common suffix of w0 and w1
    k=0
    while k<len(w0) and k<len(w1) and w0[-1-k]==w1[-1-k]: k+=1
    depth=len(w0)-k   # tokens of the old created word that were rewritten
    eaten=A[m1:m0] if m1<m0 else []
    rew[depth]+=1
    wmax=max(int(t[:-1]) for t in eaten) if eaten else 0
    if wmax>=8 and len(ex)<25: ex.append((m0,m1,' '.join(eaten),'|rewritten %d|'%depth,' '.join(w1[:len(w1)-k])))
print('snapshots',len(snaps),'rewrite-depth histogram',sorted(rew.items()))
for e in ex: print(e)
