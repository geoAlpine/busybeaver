# agCF_delta.py (agent CF, 2026-12-20): read agZ_hyb PROG lines (env PROG=1), list the ladder block counts (6-cell words,
# count >= 3) from the head outward and delta_j = n_j - 4 n_{j+1}.  Reads C output only; no machine steps here.
#   python3 agCF_delta.py PROGFILE [EVERY] [L|R]
import sys
every = int(sys.argv[2]) if len(sys.argv) > 2 else 4
rows = []
side = sys.argv[3] if len(sys.argv) > 3 else 'L'   # L: ladder left of the head (s), R: right of the head (t)
for line in open(sys.argv[1]):
    if not line.startswith('PROG'): continue
    T = int(line.split()[1][2:]); toks = line.split('|', 1)[1].split()
    head = [i for i, t in enumerate(toks) if t.startswith('[')][0]
    seq = toks[:head][::-1] if side == 'L' else toks[head + 1:]
    bl = []
    for tk in seq:
        w, c = (tk.split('^') + ['1'])[:2]
        if len(w) == 6 and int(c) >= 3: bl.append(int(c))
    rows.append((T, bl))
for T, bl in rows[::every]:
    cs = []          # the big block next to the head is skipped if it is the in-transit 011111/111110 run: keep all,
    for c in bl:     # and stop at the first block that does not shrink by a factor >= 2 (end of the ladder)
        if cs and c * 2 > cs[-1]: break
        cs.append(c)
    d = [cs[j] - 4 * cs[j + 1] for j in range(len(cs) - 1)]
    print("%.2e" % T, cs[:10], "delta", d[:9])
