#!/usr/bin/env python3
"""agIJ_an.py (agent IJ, 2027-01-02): text only. Reads the IJN lines of agIJ_seg output files (the word W_a at each
epoch boundary with, per token, the calls onto its left end after it joined the created word, variants A and B).
No machine steps: it only parses words and counts.
Usage: python3 agIJ_an.py tab f1 f2 ...     per-epoch table (zone top, stop of the post-creation wave, batch check)
       python3 agIJ_an.py prof a f1 ...     the profile near the zone top of W_a
"""
import sys, math
sys.path.insert(0, '/home/bear/busybeaver')
from agID_defect import defects


def load(files):
    W = {}
    for f in files:
        for l in open(f, errors='replace'):
            if not l.startswith('IJN a=') or 'parse-fail' in l:
                continue
            head, body = l.split(' : ', 1) if ' : ' in l else l.split(':', 1)
            a = int(head.split()[1][2:])
            toks = []
            for part in body.split('|'):
                x = part.split()
                if len(x) == 3:
                    toks.append((x[0], float(x[1]), float(x[2]), -1.0, -1, 0, 0))
                elif len(x) == 7:
                    toks.append((x[0], float(x[1]), float(x[2]), float(x[3]), int(x[4]), int(x[5]), int(x[6])))
            W[a] = toks
    return W


def lprof(t):
    """L_p for p = 0 .. n-1 (p from the right), L_p = sum_{q<=p}(w_q/2 - 3)."""
    n = len(t); L = [0] * n; s = 0
    for p in range(n):
        s += int(t[n - 1 - p][:-1]) // 2 - 3
        L[p] = s
    return L


def shift_q(A, B):
    """A = W_a, B = W_{a+1} (token strings). Shift s in 0..3 with the longest match from p = 12; q = end."""
    best = (-1, 0)
    na, nb = len(A), len(B)
    for s in range(4):
        p = 12
        while p < na and p - s < nb and A[na - 1 - p] == B[nb - 1 - (p - s)]:
            p += 1
        if p > best[0]:
            best = (p, s)
    return best[1], best[0]


def lg(x):
    return '-' if x < 0 else ('0' if x == 0 else '%.2f' % math.log2(x))


def batch_check(t, col):
    """For consecutive flagged tokens i (left), i+1 (right): calls into i+1 must be P_i * n0_i, where the B-state of i is
    final XOR (X_i mod 2) and n0 = ceil(X/2) for H (G0), floor(X/2) for L. Only exact (X < 2^53) cases are tested."""
    ok = bad = 0; badl = []
    for i in range(len(t) - 1):
        X, Y = t[i][col], t[i + 1][col]
        if X < 0 or Y < 0 or X >= 2 ** 53 or Y >= 2 ** 53:
            continue
        w = int(t[i][0][:-1]); fin = t[i][0][-1]
        if w % 2:
            continue
        P = 2 ** ((w - 4) // 2); X = int(X)
        Bst = fin if X % 2 == 0 else ('L' if fin == 'H' else 'H')
        n0 = (X + 1) // 2 if Bst == 'H' else X // 2
        if P * n0 == int(Y):
            ok += 1
        else:
            bad += 1
            if len(badl) < 3:
                badl.append((len(t) - 1 - i, t[i][0], X, t[i + 1][0], int(Y)))
    return ok, bad, badl


def tab(files):
    W = load(files)
    print('a->a+1  n\'   s  q_a  F\'  | stopA stopB (rightmost p with calls>0) | L\'(stopB) | log2 cB at F\'-1,F\',F\'+5,F\'+20 | '
          'first p with cB>=2^j/7-type count | batch ok/bad')
    for a in sorted(W):
        if a + 1 not in W:
            continue
        A = [x[0] for x in W[a]]; Bt = W[a + 1]; B = [x[0] for x in Bt]
        n = len(B); s, q = shift_q(A, B)
        dB = sorted(p for p in defects(B) if p >= 22); F = dB[0] if dB else n
        def c(p, col):
            return Bt[n - 1 - p][col] if 0 <= p < n else -1
        stopA = min([p for p in range(n) if c(p, 1) > 0], default=-1)
        stopB = min([p for p in range(n) if c(p, 2) > 0], default=-1)
        L = lprof(B)
        okb, badb, bl = batch_check(Bt, 2)
        oka, bada, _ = batch_check(Bt, 1)
        print('%2d->%2d %5d %2d %4d %4d | %5d %5d | %7s | %s %s %s %s | A %d/%d B %d/%d %s' % (
            a, a + 1, n, s, q, F, stopA, stopB, L[stopB] if stopB >= 0 else '-',
            lg(c(F - 1, 2)), lg(c(F, 2)), lg(c(F + 5, 2)), lg(c(F + 20, 2)), oka, bada, okb, badb, bl[:2]))


def prof(a, files, lo=None, hi=None):
    W = load(files); Bt = W[a]; n = len(Bt); B = [x[0] for x in Bt]; L = lprof(B)
    dB = sorted(p for p in defects(B) if p >= 22); F = dB[0] if dB else n
    lo = F - 15 if lo is None else lo; hi = F + 40 if hi is None else hi
    print('W_%d n=%d F=%d  (p, token, L_p, log2 cA, log2 cB, defect)' % (a, n, F))
    for p in range(max(0, lo), min(n, hi)):
        t = Bt[n - 1 - p]
        print('%5d %4s %6d %8s %8s %8s  flag=%d first=%d last=%d %s' % (p, t[0], L[p], lg(t[1]), lg(t[2]), lg(t[3]), t[4], t[5], t[6], 'D' if p in dB else ''))


if __name__ == '__main__':
    if sys.argv[1] == 'tab':
        tab(sys.argv[2:])
    elif sys.argv[1] == 'prof':
        a = int(sys.argv[2]); fs = sys.argv[3:]
        lo = hi = None
        if fs and fs[0].startswith('lo='):
            lo = int(fs[0][3:]); hi = int(fs[1][3:]); fs = fs[2:]
        prof(a, fs, lo, hi)


def tabc(files):
    """Variant C (the front >= 50 tokens left of the cell): where the post-front wave stops in W_{a+1}."""
    W = load(files)
    print("a->a+1   n'  s  q_a   F' |  p*  p*-F'  log2cC(p*)  L'(p*) | log2cC at F'-1, F', F'+3 | wave value height "
          "h_w=log2(cC)+L at p*, p*+1, F'+10 | bot idx of calls at p* (first,last) / NBOT")
    for a in sorted(W):
        if a + 1 not in W:
            continue
        A = [x[0] for x in W[a]]; Bt = W[a + 1]; B = [x[0] for x in Bt]
        n = len(B); s, q = shift_q(A, B)
        dB = sorted(p for p in defects(B) if p >= 22); F = dB[0] if dB else n
        L = lprof(B)
        def c(p):
            return Bt[n - 1 - p][3] if 0 <= p < n else -1
        ps = min([p for p in range(n) if c(p) > 0], default=-1)
        def hw(p):
            return '%.1f' % (math.log2(c(p)) + L[p]) if 0 <= p < n and c(p) > 0 else '-'
        t = Bt[n - 1 - ps] if ps >= 0 else None
        print('%2d->%2d %5d %2d %4d %4d | %4d %4d %8s %6s | %s %s %s | %s %s %s | %s,%s / %s' % (
            a, a + 1, n, s, q, F, ps, ps - F, lg(c(ps)), L[ps] if ps >= 0 else '-', lg(c(F - 1)), lg(c(F)), lg(c(F + 3)),
            hw(ps), hw(ps + 1), hw(F + 10), t[5] if t else '-', t[6] if t else '-', NB.get(a + 1, '-')))


NB = {}
if __name__ == '__main__' and sys.argv[1] == 'tabc':
    for f in sys.argv[2:]:
        for l in open(f, errors='replace'):
            if l.startswith('IJN a=') and 'NBOT=' in l:
                NB[int(l.split()[1][2:])] = int(l.rsplit('NBOT=', 1)[1])
    tabc(sys.argv[2:])


def e50(files):
    """(E50): calls onto cells flagged in variant C (front >= 50 tokens to the left) that come BEFORE the last bottom call,
    i.e. from an eat rather than from phase 3; and whether every token between p* and the left end of the flagged part got
    its calls only after the last bottom call."""
    W = load(files)
    for a in sorted(W):
        Bt = W[a]; n = len(Bt); nb = NB.get(a, None)
        fl = [i for i in range(n) if Bt[i][3] >= 0]
        early = [(n - 1 - i, Bt[i][0], Bt[i][5], Bt[i][3]) for i in fl if Bt[i][3] > 0 and Bt[i][5] < nb]
        called = [i for i in fl if Bt[i][3] > 0]
        top = (n - 1 - min(fl)) if fl else -1
        print('a=%d n=%d NBOT=%s flagged p in [0,%d]  tokens called=%d  called before the last bottom call=%d %s' % (
            a, n, nb, top, len(called), len(early), early[:4]))


if __name__ == '__main__' and sys.argv[1] == 'e50':
    for f in sys.argv[2:]:
        for l in open(f, errors='replace'):
            if l.startswith('IJN a=') and 'NBOT=' in l:
                NB[int(l.split()[1][2:])] = int(l.rsplit('NBOT=', 1)[1])
    e50(sys.argv[2:])
