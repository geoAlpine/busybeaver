import sys
# agCT_dfa.py (agent CT, 2026-12-20): left DFA for agCK_pds: "the left side has no isolated 0 (pattern 1 0 1) except among the
# last D cells". States: the last D+2 cells, or '#' (garbage, absorbing) once a 1 0 1 has left the last-D zone.
# usage: python3 agCT_dfa.py D > file.dfa   (NAMES=file writes state names; garbage name '#')
import os
D=int(sys.argv[1]); K=D+2
start=(0,)*K
def step(s,a):
    if s=='#': return '#'
    t=s[1:]+(a,)
    # the cell window t[0..K-1]; the triple t[0],t[1],t[2] has its 0 at index 1, i.e. D cells or more from the end -> forbidden
    if t[0]==1 and t[1]==0 and t[2]==1: return '#'
    return t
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
if os.environ.get('NAMES'): open(os.environ['NAMES'],'w').write('\n'.join('%d %s'%(j,'#' if o=='#' else ''.join(map(str,o))) for j,o in enumerate(order))+'\n')
