# agGC_odo.py (agent GC): text only (exact formula evaluation on C output, no machine steps).
# Check of Lemma GC-1 on the outputs: for test vs reference (same sigma, same nz), let p* = s-1 (cut), Delta N = the integer of
# agGC_dn.py at p*. Apply the token odometer Odo^{|Delta N|} (AGEF 1.2: X calls into an even L-token with bit b (H=G0: b=0,
# L=G1: b=1) pass P*n0 calls on, n0 = ceil(X/2) if b=0 else floor(X/2), new bit b xor (X mod 2)) to the block of the run with
# fewer calls, on the output positions p*-1 down to PZ, and compare the states with the other run. Also compare the number of
# calls passed below PZ with Delta N_{PZ}.
import sys
from fractions import Fraction as F
PZ = int(sys.argv[3]) if len(sys.argv) > 3 else 8
meta = [l.split() for l in open(sys.argv[2])]
outs = []
for l in open(sys.argv[1]):
    h, _, w = l.partition('|'); outs.append((h.split()[2][3:], w.split()))
grp = {}
for (a, s, nm), o in zip(meta, outs): grp.setdefault((int(a), int(s)), []).append((nm, o))
def dn(w, ref, p):
    cur = F(1); vt = vr = F(0)
    for i in range(p):
        P = 2 ** ((int(ref[-1-i][:-1]) - 4) // 2); cur = cur * P / 2 if i else F(P, 2)
        vt += cur * (w[-1-i][-1] == 'H'); vr += cur * (ref[-1-i][-1] == 'H')
    d = (vt - vr) / cur; assert d.denominator == 1; return int(d)
ok = bad = 0
for (a, s), L in sorted(grp.items()):
    ref = [o for nm, o in L if nm == 'real'][0]
    for nm, (nz, w) in L:
        if not w or nm == 'real' or nz != ref[0]: continue
        p = s - 1
        if any(w[-1-i][:-1] != ref[1][-1-i][:-1] for i in range(p)): continue
        D = dn(w, ref[1], p); lo, hi = (ref[1], w) if D >= 0 else (w, ref[1]); X = abs(D)
        st = [lo[-1-i] for i in range(p)]; res = list(st)
        for i in range(p - 1, PZ - 1, -1):          # left to right: position p-1 first
            wd, b = int(st[i][:-1]), (1 if st[i][-1] == 'L' else 0); P = 2 ** ((wd - 4) // 2)
            n0 = (X + 1) // 2 if b == 0 else X // 2
            res[i] = '%d%s' % (wd, 'L' if (b ^ (X & 1)) else 'H'); X = P * n0
        match = all(res[i] == hi[-1-i] for i in range(PZ, p))
        dz = abs(dn(w, ref[1], PZ)) if PZ > 0 else None
        ok += match and (X == dz); bad += not (match and X == dz)
        print('a=%d s=%d %-12s DeltaN=%d  Odo-match[%d..%d]=%s  passed-below-PZ=%d  |DeltaN_PZ|=%s' % (a, s, nm, D, PZ, p - 1, match, X, dz))
print('match', ok, 'mismatch', bad)
