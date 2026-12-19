#!/usr/bin/env python3
"""agAZ_facdfa.py FACFILE OUT: K-factor (de Bruijn restricted) DFA in agE_pds LREGEX format.
FACFILE: one K-letter word per line (words read from the far end towards the head).  States = the last K-1 letters
read (start = 0^(K-1), loops on 0), plus a dead sink.  A letter is allowed iff the K-factor (state + letter) is listed.
Builds an automaton only (no machine stepping)."""
import sys
facs = [l.strip() for l in open(sys.argv[1]) if l.strip()]
K = len(facs[0]); S = set(facs)
states = {}; order = []
def sid(w):
    if w not in states: states[w] = len(order); order.append(w)
    return states[w]
sid('0' * (K - 1))
# reachable windows from the start
i = 0; trans = []
while i < len(order):
    w = order[i]; row = []
    for x in '01':
        f = w + x
        row.append(sid(f[1:]) if f in S else -1)
    trans.append(row); i += 1
n = len(order); dead = n
with open(sys.argv[2], 'w') as o:
    o.write(f"{n+1}\n" + " ".join(str(q) for q in range(n)) + "\n")
    for row in trans: o.write(" ".join(str(dead if t < 0 else t) for t in row) + "\n")
    o.write(f"{dead} {dead}\n")
print("states", n + 1, file=sys.stderr)
