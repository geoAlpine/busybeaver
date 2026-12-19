#!/usr/bin/env python3
"""agBP_cover.py (2026-12-20, agent BP): for every life rule NLIFE*, the affine map (n,m,p) -> (i,j,k) (k = (n_birth-1)/2)
read off its matches on a small grid (own matcher from agBP_drive.py), checked on every match, and printed with its
inverse as the region of (i,j,k) the rule covers.  Pure word matching, no machine stepping."""
import sys, itertools, collections
sys.argv = ['x', 'none', '1', '1', '1', '/dev/null']
src = open('agBP_drive.py').read().split("files = {")[0]
exec(src)
files = {'F1': ['agBN_rules.rule'], 'F2': ['agBN_rules2.rule', 'agBN_rules3.rule']}
for fam, fns in files.items():
    RS = [(fn, nm, r) for fn in fns for nm, r in lives(fn).items()]
    pts = collections.defaultdict(list)
    for i in range(0 if fam == 'F1' else 1, 13):
        for j in range(0, 14):
            for k in range(0, 14):
                s = '0' + '110' * (2 * k + 1) + '1' + Zword(fam, i, j)
                for fn, nm, r in RS:
                    for b in match(r['PR'], s): pts[nm].append(((b.get(0, 0), b.get(1, 0), b.get(2, 0)), (i, j, k)))
    for fn, nm, r in RS:
        P = pts[nm]
        used = [v for v in range(3) if any(e[v] for w, e in r['PR'])]
        # fit (i,j,k) = A (n,m,p) + c from points
        base = [x for x in P if all(x[0][v] == 0 for v in used)]
        if not base: print(fam, nm, 'no base point'); continue
        c = base[0][1]; A = []
        for v in range(3):
            if v not in used: A.append((0, 0, 0)); continue
            q = [x for x in P if x[0][v] == 1 and all(x[0][u] == 0 for u in used if u != v)]
            A.append(tuple(q[0][1][t] - c[t] for t in range(3)) if q else None)
        ok = all(A[v] is not None for v in used) and all(tuple(c[t] + sum(A[v][t] * x[0][v] for v in used) for t in range(3)) == x[1] for x in P)
        def form(t):
            s = ' + '.join('%d%s' % (A[v][t], VN[v]) if A[v][t] != 1 else VN[v] for v in used if A[v][t])
            return (s + (' + %d' % c[t] if c[t] else '')) if s else str(c[t])
        print('%s %-11s %-18s i = %-12s j = %-12s k = %-14s matches=%d affine-ok=%s' % (fam, nm, fn, form(0), form(1), form(2), len(P), ok))
