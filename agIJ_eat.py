#!/usr/bin/env python3
"""agIJ_eat.py (agent IJ, 2027-01-02): text only. The height form of (Wv) (Corollary IJ-B) on real epochs, from agHR_seg
output (HRS lines: per bottom call m, h, n = created tokens, Lc1 = L of the created word's left end, D = dV / 2^{Lc1 prev};
HRG m=0: log2 G_C, the phase-3 deposit; FVW: the words).
For W' = W_{a+1}: F' = first local defect >= 22, y = cut at the left end of the token at F'-1, T_y = the first bottom call
whose created word has n >= F' + 38 tokens (the front >= 38 tokens past y) for which the
created word's left part is printed (HRL: 48 leftmost tokens; HRW: the whole created word at a snapshot).
  eat   = log2 sum_{s > T_y} max(D_s, 0) 2^{Lc1_{s-1}}      (value the later eats deposit)
  ph3   = log2 G_C                                           (value phase 3 deposits)
  Vl    = log2 V_{T_y}[o, y), exact from the HRL tokens at T_y  (the value stored between o and y)
  tgt   = L_y + j - log2 21, j = register digits on [79, F')  (Corollary IJ-B: all three below tgt => (Wv) at depth 78)
  maxLo = max_{s >= T_y} Lc1_s, and L^{W_a} max above the front position at T_y, for the (Low) form.
Also checks the geometry identity Lc1 = L^{W_a}(suffix of length n_a - m) + (7 - |h|)/2 - 3E, E = n - (n_a - m).
Usage: python3 agIJ_eat.py file ...   (files with FVW, HRS, HRG lines; a resumed run's HRS a=0 lines are attributed to the
       epoch whose start word is the FVW line before them)
"""
import sys, math
sys.path.insert(0, '/home/bear/busybeaver')
from agID_defect import defects


def L2(xs):
    xs = [x for x in xs if x > -1e8]
    if not xs:
        return -1e9
    m = max(xs)
    return m + math.log2(sum(2.0 ** (x - m) for x in xs))


def lp(t):
    n = len(t); L = []; s = 0
    for p in range(n):
        s += int(t[n - 1 - p][:-1]) // 2 - 3; L.append(s)
    return L


def epochs(files):
    """yield (a, W_a, W_{a+1}, hrs list, log2 G_C)"""
    for f in files:
        cur = None; hrs = []; words = {}; g0 = {}
        order = []
        for l in open(f, errors='replace'):
            if l.startswith('FVW a='):
                p = l.split(); a = int(p[1][2:]); t = [x for x in p[4:] if x != ':']
                if cur is not None:
                    order.append((cur, hrs))
                words[a] = t; cur = a; hrs = []
            elif l.startswith('HRS ') and cur is not None:
                d = dict(x.split('=', 1) for x in l.split()[1:] if '=' in x)
                hrs.append((int(d['m']), int(d['h']), int(d['n']), int(d['Lc1']), int(d['sg']), float(d['D']), None))
            elif (l.startswith('HRL ') or l.startswith('HRW ')) and cur is not None and hrs:
                hrs[-1] = hrs[-1][:6] + (l.split(' : ', 1)[1].split(),)
            elif l.startswith('HRG ') and ' m=0 ' in l:
                d = dict(x.split('=', 1) for x in l.split()[1:] if '=' in x)
                g0[int(d['a'])] = float(d['log2G'])
        for a, h in order:
            if a + 1 in words and h:
                yield a, words[a], words[a + 1], h, g0.get(a + 1)


def main(files, extra):
    print(" a  n_a  F'  L'(F'-1) tgt=L_y+j-log2 21 | T_y(n) eat   ph3    Vl   | margins eat ph3 Vl | maxLo(s>=T_y) max L^Wa above front | geom ok/bad")
    seen = set()
    src = list(epochs(files))
    for w in extra:   # a:wordfile_a:wordfile_a+1:hrfile  for resumed runs
        a, f0, f1, hf = w.split(':'); a = int(a)
        t0 = open(f0).read().split(); t1 = open(f1).read().split(); hrs = []; g = None
        for l in open(hf, errors='replace'):
            if l.startswith('HRS '):
                d = dict(x.split('=', 1) for x in l.split()[1:] if '=' in x)
                hrs.append((int(d['m']), int(d['h']), int(d['n']), int(d['Lc1']), int(d['sg']), float(d['D']), None))
            elif (l.startswith('HRL ') or l.startswith('HRW ')) and hrs:
                hrs[-1] = hrs[-1][:6] + (l.split(' : ', 1)[1].split(),)
            elif l.startswith('HRG a=%d m=0 ' % (a + 1)):
                g = float(l.split('log2G=')[1].split()[0])
        src.append((a, t0, t1, hrs, g))
    for a, A, B, hrs, gC in sorted(src, key=lambda x: x[0]):
        if a in seen or a < 11:
            continue
        seen.add(a)
        na = len(A); LA = [0] + lp(A); LB = lp(B); nb = len(B)
        dB = sorted(p for p in defects(B) if p >= 22); F = dB[0]
        w = [int(B[nb - 1 - p][:-1]) for p in range(nb)]
        j = sum(1 for p in range(79, F) if w[p + 1] == 4)
        tgt = LB[F - 1] + j - math.log2(21)
        ok = bad = 0
        for (m, h, n, Lc, sg, D, _) in hrs:
            k = na - m; E = n - k; hl = 3 if h in (1, 2) else 5
            if 0 <= k <= na and Lc == LA[k] + (7 - hl) // 2 - 3 * E:
                ok += 1
            else:
                bad += 1
        iy = next((i for i, x in enumerate(hrs) if x[2] >= F + 38 and x[6] is not None and x[2] - F <= len(x[6])), None)
        if iy is None:
            continue
        dep = []
        for i in range(iy + 1, len(hrs)):
            D = hrs[i][5]
            if D > 0:
                dep.append(math.log2(D) + hrs[i - 1][3])
        eat = L2(dep); ph3 = gC if gC is not None else -1e9
        hl = hrs[iy][6]; ny = hrs[iy][2] - F      # tokens of the created word left of y at T_y
        assert hl is not None and ny <= len(hl), (a, ny)
        Lt = hrs[iy][3]; vs = []; rob = False
        for i in range(ny):
            if hl[i][-1] == 'H':
                vs.append(Lt)
            if int(hl[i][:-1]) >= 6:
                rob = True
            Lt -= int(hl[i][:-1]) // 2 - 3
        Vl = L2(vs)
        assert rob, a
        maxLo = max(x[3] for x in hrs[iy:])
        kf = na - hrs[iy][0]
        mxA = max(LA[kf:]) if kf < len(LA) else None
        print('%2d %5d %4d %6d %7d | %5d %7.1f %7.1f %7.1f | %6.1f %6.1f %6.1f | %7d %7s | %d/%d' % (
            a, na, F, LB[F - 1], tgt, hrs[iy][2], eat, ph3, Vl, tgt - eat, tgt - ph3, tgt - Vl, maxLo, mxA, ok, bad))


if __name__ == '__main__':
    fs = [x for x in sys.argv[1:] if x.count(':') != 3]
    ex = [x for x in sys.argv[1:] if x.count(':') == 3]
    main(fs, ex)
