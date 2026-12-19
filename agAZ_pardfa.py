#!/usr/bin/env python3
"""agAZ_pardfa.py FACFILE OUT [RESETS] [FLIPS]: LREGEX-format DFA (agE_pds) = K-factor DFA x one parity bit.
Reads cells from the far end towards the head.  After each letter: if the word read ends with one of RESETS
(comma list, default 1110) the bit becomes 0, else if it ends with one of FLIPS (default 110) the bit flips.
A letter is allowed iff the K-factor is listed in FACFILE (else dead sink).  Builds an automaton only."""
import sys
facs = [l.strip() for l in open(sys.argv[1]) if l.strip()]
K = len(facs[0]); S = set(facs)
RES = (sys.argv[3] if len(sys.argv) > 3 else "1110").split(",")
FLP = (sys.argv[4] if len(sys.argv) > 4 else "110").split(",")
M = max(len(p) for p in RES + FLP)
W = max(K - 1, M)
# state: (last W letters, bit); factor check uses last K-1 letters + new letter
start = ('0' * W, 0)
idx = {start: 0}; st = [start]; tr = []
i = 0
while i < len(st):
    w, b = st[i]; row = []
    for x in '01':
        f = w[len(w) - (K - 1):] + x
        if f not in S: row.append(-1); continue
        nw = (w + x)[1:]
        if any(nw.endswith(p) for p in RES): nb = 0
        elif any(nw.endswith(p) for p in FLP): nb = b ^ 1
        else: nb = b
        t = (nw, nb)
        if t not in idx: idx[t] = len(st); st.append(t)
        row.append(idx[t])
    tr.append(row); i += 1
n = len(st); dead = n
with open(sys.argv[2], 'w') as o:
    o.write(f"{n+1}\n" + " ".join(str(q) for q in range(n)) + "\n")
    for row in tr: o.write(" ".join(str(dead if t < 0 else t) for t in row) + "\n")
    o.write(f"{dead} {dead}\n")
print("states", n + 1, file=sys.stderr)
