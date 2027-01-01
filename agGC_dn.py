# agGC_dn.py (agent GC): text only. For each test output vs the reference output (same sigma): for cut positions p
# (p tokens to the right of the cut, all with equal widths), Delta N_p = (V_test(<p) - V_ref(<p)) / c_{p-1}, where
# V(<p) = sum over H-tokens at positions < p of c_i, c_0 = P_0/2, c_i = c_{i-1} * P_i / 2 (P = 2^((w-4)/2)), exact fractions.
# If the right block only receives calls at its left edge (Lemma GC-1), Delta N_p is an integer (the difference of the
# numbers of calls that crossed the cut).  Prints Delta N_p for p = 1..R.
import sys
from fractions import Fraction as F
meta = [l.split() for l in open(sys.argv[2])]
outs = []
for l in open(sys.argv[1]):
    h, _, w = l.partition('|'); outs.append((h.split()[2][3:], w.split()))
grp = {}
for (a, s, nm), o in zip(meta, outs): grp.setdefault((int(a), int(s)), []).append((nm, o))
def prof(w, R):
    c = []; cur = F(1)
    for p in range(R):
        t = w[-1-p]; P = 2 ** ((int(t[:-1]) - 4) // 2); cur = cur * P / 2 if p else F(P, 2); c.append(cur)
    return c
nonint = 0; tot = 0
for (a, s), L in sorted(grp.items()):
    ref = [o for nm, o in L if nm == 'real'][0]
    for nm, (nz, w) in L:
        if not w or nm == 'real' or nz != ref[0]: continue
        R = s - 1; c = prof(ref[1], R); vt = vr = F(0); row = []
        for p in range(R):
            if w[-1-p][:-1] != ref[1][-1-p][:-1]: break
            if w[-1-p][-1] == 'H': vt += c[p]
            if ref[1][-1-p][-1] == 'H': vr += c[p]
            d = (vt - vr) / c[p]; tot += 1
            if d.denominator != 1: nonint += 1
            row.append(str(d) if d.denominator == 1 else '*' + str(d))
        print('a=%d s=%d %-12s dN(p=1..): %s' % (a, s, nm, ' '.join(row)))
print('non-integer dN:', nonint, 'of', tot)
