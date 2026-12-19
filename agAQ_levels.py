# agAQ_levels.py (agent AQ, 2026-12-19): reads agZ_hyb SHAPE=2 output (SH lines) and prints, whenever the set of
# occupied levels changes, the number of runs whose count equals the level-k unit exponent s_k (s_0=51, s_{k+1}=5 s_k - 14)
# and the last three counts.  Only reads C output; no machine loop here.
import sys
S=[51,241,1191,5941,29691,148441,742191,3710941]
prev=None
for line in open(sys.argv[1],errors='replace'):
    f=line.split()
    if len(f)<3 or f[0]!='SH': continue
    c=[int(x) for x in f[3:] if x.isdigit()]
    cnt=[c.count(s) for s in S]
    while cnt and cnt[-1]==0: cnt.pop()
    key=tuple(1 if x else 0 for x in cnt)
    if key!=prev: print(f[1], cnt, 'tail', c[-3:]); prev=key
