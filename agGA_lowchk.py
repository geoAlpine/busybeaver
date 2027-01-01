# agGA_lowchk.py (agent GA): reads G lines of agGA_trace (no machine loop) and tests the low-part transfer rules of
# AGGA §1.3 on consecutive births: the next birth's D_0 predicted from this birth's D_0 alone.
import sys, collections
rows = []
for fn in sys.argv[1:]:
    for line in open(fn):
        if line.startswith('G '): rows.append(line.split())
res = collections.Counter(); ex = {}
PAT = 0xAAAAAAAAAAAAAAAB
for a, b in zip(rows, rows[1:]):
    br, rootx, lvl, H = int(a[2]), int(a[3]), int(a[4]), int(a[5])
    j = int(a[18]); K = int(a[13]); mu = int(a[14]); D0 = int(a[37], 16)
    j2 = int(b[18]); D02 = int(b[37], 16); forg2 = int(b[19]); ftyp2 = int(b[20]); forg = int(a[19]); root = int(a[1])
    if br == 0 and rootx == 0 and mu == 0:
        if forg2 == forg and j2 == j - 2 and j - 3 <= 62:
            w = j - 3; pred = (((D0 >> 2) + PAT) & ((1 << w) - 1)) if w > 0 else 0
            key = 'TR-K0: feeder-fed K=0, next birth on the same (shrunk) ticker'
        else: continue
    elif br == 1 and K == 1 and rootx == 0 and forg2 == forg and j2 == j - 3 and j - 4 <= 62:
        w = j - 4; pred = ((4 + (D0 >> 3)) & ((1 << w) - 1)) if w > 0 else 0
        key = 'TR-K1: feeder-fed K=1, next birth on the same (shrunk) ticker'
    elif br == 1 and K >= 2 and forg2 == root and ftyp2 in (1, 2) and j2 == K - 1:
        pred = 0; key = 'TR-K2: CUT K>=2, next birth on newdig(K): D0\' = 0'
    elif br == 2 and lvl == 0 and H > 0 and int(a[13]) == 0 and forg2 == root and ftyp2 == 3 and j2 == int(a[33]):
        bb = int(a[33]); w = bb - 1; pred = ((1 + 2 * (D0 % (1 << bb))) & ((1 << w) - 1)) if w > 0 else 0
        key = "TR-S0: level-0 S0 with K'=0, next birth on D_(3mu-2).0 (j = b)"
    else:
        continue
    ok = pred == (D02 & ((1 << max(j2 - 1, 0)) - 1)) if j2 - 1 <= 62 else None
    res[(key, ok)] += 1
    if not ok and key not in ex: ex[key] = (a[1], hex(D0), j, hex(D02), j2, hex(pred))
for k in sorted(res): print(res[k], k)
for k, v in ex.items(): print('first mismatch', k, v)
# how often is the next birth fed by which ticker origin?
c = collections.Counter()
for a, b in zip(rows, rows[1:]):
    c[('next feeder created at this birth' if int(b[19]) == int(a[1]) else 'next feeder older' if int(b[19]) >= 0 else 'root-fed' if int(b[19]) == -2 else 'start')] += 1
print(dict(c))
