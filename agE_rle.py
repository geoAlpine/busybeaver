"""agE_rle.py: write a left DFA for agE_pds (LFILE): the last K runs of the tape read left to right, run lengths
exact up to C, then counted mod M (M=0: capped).  Only builds an automaton (no simulation).
    python3 agE_rle.py K C M0 M1 OUT        (M0: modulus for 0-runs, M1: for 1-runs)"""
import sys
K, C, M0, M1, out = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
def grow(n, m):
    n += 1
    if n > C:
        n = C + 1 if m == 0 else C + 1 + (n - C - 1) % m
    return n
start = ((0, C + 1 if M0 == 0 else C + 1),)   # one long 0 run
# a long 0 run: in mod mode, its residue is unknown -> use a special length -1 meaning "infinite"
start = ((0, -1),)
ids = {start: 0}; order = [start]; d = []
i = 0
while i < len(order):
    st = order[i]; i += 1; row = []
    for x in (0, 1):
        sym, ln = st[-1]
        if sym == x:
            nst = st[:-1] + ((x, -1 if ln == -1 else grow(ln, M0 if x == 0 else M1)),)
        else:
            nst = (st + ((x, 1),))[-K:]
        if nst not in ids: ids[nst] = len(order); order.append(nst)
        row.append(ids[nst])
    d.append(row)
with open(out, "w") as f:
    f.write(f"{len(order)}\n"); f.writelines(f"{a} {b}\n" for a, b in d)
print(f"{out}: {len(order)} states")
