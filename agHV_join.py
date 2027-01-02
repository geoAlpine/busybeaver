# agHV_join.py (agent HV, 2027-01-02): joins agHV_trace's U lines (RFILE) with agGD_sofic VALIDATE's D lines, in order.
# Text only, no machine steps.  Per root-level exit: Delta = accepted deficit (lowest accepted height), t = RUN2 run top
# (agHP (W2'')), fossil-zone exit iff t >= Delta (or no RUN2), delta = eV - max(Delta, A + kappa), HP-4 needs delta >= 102.
# usage: python3 agHV_join.py RFILE VALFILE [FROMROOT] [LAMSTAR]
import sys, math
rf, vf = sys.argv[1], sys.argv[2]; r0 = int(sys.argv[3]) if len(sys.argv) > 3 else 0; lam = int(sys.argv[4]) if len(sys.argv) > 4 else 64
U = [l.split() for l in open(rf) if l.startswith('U ')]
V = [l.split() for l in open(vf) if l.startswith('D ') or l.startswith('orbit state not in set')]
assert len(U) == len(V), (len(U), len(V))
sep = math.ceil(lam / 3); maxD = maxtd = -1; tds = []; run = maxrun = 0; maxC = None; prevt = None; minmp = None; n = nf = nmiss = 0; last = None; gaps = []; mind = None; hp4f = 0; bzbad = 0; firstd = None; rows = []
for u, v in zip(U, V):
    seq, root, nb, eV, nu, A, kap, H, t, g, mp = map(int, u[1:12])
    if root < r0: continue
    if v[0] != 'D': nmiss += 1; continue
    D = int(v[5]); n += 1; maxD = max(maxD, D)
    if prevt is not None and (maxC is None or D - prevt[0] > maxC[0]): maxC = (D - prevt[0], root, prevt[1])
    prevt = (t, root); lo = max(D, A + kap); d = eV - lo
    if firstd is None: firstd = (root, d)
    if minmp is None or mp < minmp[0]: minmp = (mp, root, t, D, eV)
    if mind is None or d < mind[0]: mind = (d, root, D, eV, mp)
    if d < 102: hp4f += 1
    fos = t < 0 or t >= D
    if not fos and mp < eV - D: bzbad += 1
    if not fos: run = 0
    if fos:
        run += 1; maxrun = max(maxrun, run)
        if t >= 0: tds.append(t - D); maxtd = max(maxtd, t - D)
        nf += 1
        if last is not None: gaps.append((nb - last[0], root, last[1]))
        last = (nb, root); rows.append((root, nb, eV, D, t, mp, d))
print(f"exits {n} (from root {r0}; cell not in set {nmiss}); fossil-zone exits {nf}; HP-4 hyp fails (delta<102) {hp4f}; bottom-zone exits with m' < eV-Delta {bzbad}")
print(f"(start): first delta {firstd}; min delta {mind} (delta, root, Delta, eV, m'); min m' {minmp} (m', root, t, Delta, eV)")
if gaps:
    gs = sorted(gaps); print(f"(Sep) with Lambda*={lam}: need >= {sep} births; min gap {gs[0]}; gaps < {sep}: {sum(1 for x in gaps if x[0] < sep)} of {len(gaps)}")
print(f"max Delta {maxD}; fossil exits: max (t - Delta) {maxtd}, mean {sum(tds)/max(1,len(tds)):.1f}; longest run of consecutive fossil-zone root exits {maxrun}; max (Delta_next - t_prev) {maxC}")
for r in rows[:int(sys.argv[5]) if len(sys.argv) > 5 else 0]: print("F root %d birth %d eV %d Delta %d t %d mprime %d delta %d" % r)
