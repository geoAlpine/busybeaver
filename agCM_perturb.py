#!/usr/bin/env python3
"""agCM_perturb.py (agent CM): build perturbed input tapes for agCG_run (no machine steps here).
usage: agCM_perturb.py ATLINE_FILE NTRIALS MODE SEED
  ATLINE_FILE: one line of agCM_at output ("t state head lo TAPE").
  MODE gaps:  every maximal background run (11100)^k with k>=2 gets a random length k' in [max(1,k-3), k+3]
  MODE gapsR: same, but only runs right of the head... (head is at the left end at left records, so = gaps)
  MODE par:   only change k by +-1 (parity flip) for one random run
  MODE dig:   every defect string (maximal non-background piece between background runs, k>=1) equal to
              100 or 000 is replaced by a random one of {100, 000}; 1110/1100 likewise
  MODE shuf:  the defect strings strictly between the first and the last background run are randomly permuted
Output: tapes with the head shown as the state letter before its cell."""
import sys, random, re
line = open(sys.argv[1]).read().split()
t, st, h, lo, tape = line[0], line[1], int(line[2]), int(line[3]), line[4]
hp = h - lo
n, mode = int(sys.argv[2]), sys.argv[3]
random.seed(int(sys.argv[4]))
# split into tokens: ('B',k) for (11100)^k with k>=2 starting at index i, else literal chars
toks = []; i = 0; L = len(tape)
while i < L:
    j = i
    while tape.startswith('11100', j): j += 5
    k = (j - i) // 5
    if k >= (1 if mode in ('dig','shuf') else 2) and not (i <= hp < j):
        toks.append(('B', k, i)); i = j
    else:
        toks.append(('C', tape[i], i)); i += 1
bidx = [x for x in range(len(toks)) if toks[x][0] == 'B']
# group literal chars into defect strings
groups=[]; cur=[]
for tk in toks:
    if tk[0]=='C': cur.append(tk)
    else:
        if cur: groups.append(('D',cur)); cur=[]
        groups.append(tk)
if cur: groups.append(('D',cur))
def emit(g,out,newstr=None):
    if newstr is None:
        for tk in g[1]:
            if tk[2]==hp: out.append(st)
            out.append(tk[1])
    else: out.append(newstr)
alts={'100':['100','000'],'000':['100','000'],'1110':['1110','1100'],'1100':['1110','1100']}
if mode in ('dig','shuf'):
    bpos=[x for x,g in enumerate(groups) if g[0]=='B']
    inner=[x for x,g in enumerate(groups) if g[0]=='D' and bpos[0]<x<bpos[-1] and not any(tk[2]==hp for tk in g[1])]
    for _ in range(n):
        out=[]; rep={}
        if mode=='shuf':
            strs=[''.join(tk[1] for tk in groups[x][1]) for x in inner]; random.shuffle(strs); rep=dict(zip(inner,strs))
        for x,g in enumerate(groups):
            if g[0]=='B': out.append('11100'*g[1]); continue
            sg=''.join(tk[1] for tk in g[1])
            if mode=='dig' and x in inner and sg in alts: emit(g,out,random.choice(alts[sg]))
            elif mode=='shuf' and x in rep: emit(g,out,rep[x])
            else: emit(g,out)
        print(''.join(out))
    sys.exit(0)
for _ in range(n):
    out = []
    chosen = random.choice(bidx) if mode == 'par' else None
    for x, tk in enumerate(toks):
        if tk[0] == 'C':
            if tk[2] == hp: out.append(st)
            out.append(tk[1])
        else:
            k = tk[1]
            if mode == 'gaps': k = random.randint(max(1, k - 3), k + 3)
            elif mode == 'par' and x == chosen: k = k + random.choice([-1, 1])
            out.append('11100' * k)
    print(''.join(out))
