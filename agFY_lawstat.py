# agFY_lawstat.py (agent FY): reads T lines of agFY_trace (C output) and tests FY-1 / FY-2 (no machine loop here).
import sys, collections
from fractions import Fraction as Fr
U = 2**62
dl = collections.Counter(); bad = 0; maxerr = 0; n = 0; worst = None; cls = collections.Counter()
for fn in sys.argv[1:]:
    for line in open(fn):
        t = line.split()
        if len(t) < 11 or t[0] != 'T': continue
        root, W0, lam, br, wr, rx = int(t[1]), int(t[2]), int(t[3]), int(t[4]), int(t[5]), int(t[6])
        ph = int(t[7], 16); W2 = int(t[8]); lam2 = int(t[9]); v = int(t[10], 16)
        d = lam2 - lam
        pd = (-5 - 2 * (wr == 2)) if br == 0 else (-8 - 2 * (wr == 1))
        dl[(br, wr, d, pd)] += 1
        if d != pd: bad += 1
        if br == 0: vi = Fr(1, 6) if wr == 2 else Fr(2, 3)
        else: vi = Fr(3, 4) if wr == 1 else Fr(0)
        pred = vi + (1 - Fr(ph, U)) * Fr(2) ** (lam2 - 1)
        err = abs(Fr(v, U) - pred)
        n += 1
        if err > maxerr: maxerr = err; worst = line.strip()
        cls[(br, wr, W0, W2)] += 1
print('births', n, 'delta mismatches', bad)
for k, c in sorted(dl.items()): print('  br,wr,delta,pred', k, c)
import math
print('max |v - pred| = 2^%.2f' % (math.log2(maxerr) if maxerr else -999), worst)
for k, c in sorted(cls.items()): print('  br,wr,W0,W2', k, c)
