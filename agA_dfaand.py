#!/usr/bin/env python3
"""agA_dfaand.py (agent A): intersection of two 14-letter DFA files (agA_regex14.py format), minimised.
Only automata are built here; no machine is simulated.   python3 agA_dfaand.py A B OUT"""
import sys
def rd(fn):
    L = open(fn).read().split("\n"); n = int(L[0]); acc = set(map(int, L[1].split()))
    d = [list(map(int, L[2 + i].split())) for i in range(n)]; return n, acc, d
na, aa, da = rd(sys.argv[1]); nb, ab, db = rd(sys.argv[2])
ids = {(0, 0): 0}; order = [(0, 0)]; tr = []
i = 0
while i < len(order):
    a, b = order[i]; row = []
    for x in range(14):
        k = (da[a][x], db[b][x])
        if k not in ids: ids[k] = len(order); order.append(k)
        row.append(ids[k])
    tr.append(row); i += 1
acc = [int(a in aa and b in ab) for a, b in order]
cls = acc[:]
while True:
    sig = {}; new = []
    for q in range(len(order)):
        new.append(sig.setdefault((cls[q],) + tuple(cls[tr[q][x]] for x in range(14)), len(sig)))
    done = len(sig) == len(set(cls)); cls = new
    if done: break
ren = {cls[0]: 0}
for q in range(len(order)): ren.setdefault(cls[q], len(ren))
n = len(ren); d = [None] * n; A = [0] * n
for q in range(len(order)):
    c = ren[cls[q]]; d[c] = [ren[cls[tr[q][x]]] for x in range(14)]; A[c] = acc[q]
assert d[0][0] == 0
with open(sys.argv[3], "w") as f:
    f.write(f"{n}\n" + " ".join(str(i) for i in range(n) if A[i]) + "\n")
    for r in d: f.write(" ".join(map(str, r)) + "\n")
print(f"{sys.argv[3]}: {n} states, {sum(A)} accepting")
