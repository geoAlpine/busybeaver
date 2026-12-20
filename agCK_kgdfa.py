# agCK_kgdfa.py (agent CK): left DFA = observed K-windows next to the head (from agCK_kg output); unseen window -> garbage state "#".
# usage: python3 agCK_kgdfa.py K L|R files... > l.dfa   (R: windows of the right side, mirrored, for the mirror machine)
import sys
# build left DFA from observed windows. usage: kgdfa.py K side(L|R) files...
K=int(sys.argv[1]); side=sys.argv[2]
obs=set()
for fn in sys.argv[3:]:
    for line in open(fn):
        t,w=line.split() if len(line.split())==2 else (line.split()[0],'')
        if t!=side: continue
        if side=='R': # mirror: near end first, '$' anchor -> make it look like a left window: far end first with '^'
            w=w[::-1].replace('$','^')
        obs.add(w)
obs.add('^')
idx={'^':0}; order=['^']; rows=[]
G=None
i=0
while i<len(order):
    w=order[i]; r=[]
    for a in '01':
        if w=='^' and a=='0': r.append(0); continue
        if w=='#': r.append(idx['#']); continue
        if w.startswith('^'):
            t=w+a
            if len(t)-1>K: t=t[1:][-K:]
        else:
            t=(w+a)[-K:]
        if t not in obs: t='#'
        if t not in idx: idx[t]=len(order); order.append(t)
        r.append(idx[t])
    rows.append(r); i+=1
sys.stderr.write('states %d garbage %s\n'%(len(rows),'#' in idx))
print(len(rows))
for r in rows: print(*r)
open('states.txt','w').write('\n'.join(order))
