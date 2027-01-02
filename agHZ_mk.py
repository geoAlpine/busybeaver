# agHZ_mk.py (agent HZ): text only. Builds the intervention words of AGHZ §4 from existing word files.
# g<j>.txt: W_206 (K=300, fz/W206_300.txt) with j extra 4L between the trigger unit and the next unit (restart gap 4+j).
# h1..h4: W_210 (K300 iteration, gc/w_k300.txt) with the gap between the first two units changed 7 -> 8, 4, 9, 5.
import sys
S='/tmp/claude-1000/s/446330069410/scratchpad'
sys.path.insert(0,'.')
from agHZ_load import w300
t=open(S+'/fz/W206_300.txt').read().split()
for j in (0,1,2,3,4,5,6,8):
    open('g%d.txt'%j,'w').write(' '.join(t[:-6]+['4L']*j+t[-6:])+'\n')
u=w300()[210]; n=len(u)
for name,w in (('h1',u[:n-7]+['4L']+u[n-7:]),('h2',u[:n-10]+u[n-7:]),('h3',u[:n-7]+['4L','4L']+u[n-7:]),('h4',u[:n-9]+u[n-7:])):
    open(name+'.txt','w').write(' '.join(w)+'\n')
