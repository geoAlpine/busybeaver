#!/usr/bin/env python3
"""agHN_maps.py (agent HN, 2027-01-02): reads the MAP lines of `MAPS=1 agGD_sofic setG40.txt 20 44` (text only) and checks
HN-2: N = number of root calls strictly between a birth and the next = len(event string) - 1 (= s - 1);
br0 (CUT K=0) N in 2..6, br1 (K>=1 or D'1) N in {6,7,9,10}; br1 with N = 6 only on cells W = A(E_a) (code 6), Lambda = 2,
and no br1 N=6 edge ends in a cell that has a br1 N=6 edge.  Also: min mean cycle weight (Karp) and min 2-step weight for
w = N - 6 (br1, the ticker is passed) / N + 1 (br0)."""
import re, sys
E = []; cellinfo = {}; n6 = set(); bad = 0; rows = []
for l in open(sys.argv[1]):
    if not l.startswith('MAP'): continue
    m = re.search(r'src (\d+) \(W(\d) lam(-?\d+) k\d+\) br (\d) s (\d+) a=\S+ dst (\d+)\.\.(\d+) ev (\S+)', l)
    src, W, lam, br, s, lo, hi = map(int, m.groups()[:7]); ev = m.group(8)
    N = len(ev) - 1
    if N != s - 1: bad += 1; print('s mismatch', l.strip())
    if br == 0 and not 2 <= N <= 6: bad += 1
    if br == 1 and N not in (6, 7, 9, 10): bad += 1
    if br == 1 and N == 6:
        n6.add(src)
        if (W, lam) != (6, 2): bad += 1
    rows.append((src, br, N, lo, hi))
    for d in range(lo, hi + 1): E.append((src, d, (N - 6) if br == 1 else (N + 1)))
for (src, br, N, lo, hi) in rows:
    if br == 1 and N == 6 and any(d in n6 for d in range(lo, hi + 1)): bad += 1; print('consecutive N=6 possible from', src)
cells = {r[0] for r in rows}
print('maps', len(rows), 'cells', len(cells), 'br1 N=6 cells', len(n6), 'violations', bad)
n = max(cells) + 1; INF = float('inf')
D = [[INF] * n for _ in range(n + 1)]
for v in range(n): D[0][v] = 0
for k in range(1, n + 1):
    for (u, v, w) in E:
        if D[k - 1][u] + w < D[k][v]: D[k][v] = D[k - 1][u] + w
best = min(max((D[n][v] - D[k][v]) / (n - k) for k in range(n) if D[k][v] < INF) for v in range(n) if D[n][v] < INF)
succ = {}
for (u, v, w) in E: succ.setdefault(u, []).append((v, w))
print('min mean cycle weight', best, ' min 2-step weight', min(w1 + w2 for u in succ for (v, w1) in succ[u] for (x, w2) in succ[v]))
