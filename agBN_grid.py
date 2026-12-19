"""agBN_grid.py NMAX IMAX JMAX META SIM (agent BN): for every (Pi) birth of F1 / F2 with odd n <= NMAX, i <= IMAX, j <= JMAX,
name the whole-life rule that covers it (the case analysis of AGBN §3, written as code), expand that rule's P and Q with the
parameter values, check P = the birth tape, and write the agBN_sim job (from the birth tape) and the expected Q.
String building only; agBN_sim runs the lives.  Then: python3 agBN_drsum.py META OUT."""
import sys
from agBN_tok import birth, fam
from agBN_drive import load, side
R = {}
for f in ('agBN_rules.rule', 'agBN_rules2.rule', 'agBN_rules3.rule'): R.update(load(f))
def f1(i, j, k):
    if i >= 2:
        a = i - 2
        if k <= a: return 'NLIFEA', dict(n=k, p=a - k, m=j)
        if j >= 2:
            d = j - 2
            if k == a + 1: return 'NLIFET1', dict(n=a, m=j - 1)
            if k <= a + 2 + d: return 'NLIFEB', dict(p=a, n=k - a - 2, m=d - (k - a - 2))
            if k == a + d + 3: return 'NLIFET3', dict(p=a, n=d)
            return 'NLIFEC', dict(p=a, n=d, m=k - a - d - 4)
        if j == 1:
            if k == a + 1: return 'NLIFET1', dict(n=a, m=0)
            if k == a + 2: return 'NLIFET2Z', dict(n=a)
            return 'NLIFEC3', dict(n=a, m=k - a - 3)
        if k == a + 1: return 'NLIFET1Z', dict(n=a)
        return 'NLIFEC2', dict(n=a, m=k - a - 2)
    if i == 1:
        if j >= 1:
            if k == 0: return 'NLIFE2L', dict(m=j - 1)
            if j >= 2:
                d = j - 2
                if k <= d + 1: return 'NLIFE2B', dict(n=k - 1, m=d - (k - 1))
                if k == d + 2: return 'NLIFE2T3', dict(n=d)
                return 'NLIFE2C', dict(n=d, m=k - d - 3)
            if k == 1: return 'NLIFE2T2Z', {}
            return 'NLIFE2C3', dict(m=k - 2)
        if k == 0: return 'NLIFE3L', {}
        return 'NLIFE3C2', dict(m=k - 1)
    if j >= 1:
        if k <= j - 1: return 'NLIFE4B', dict(n=k, m=j - 1 - k)
        if k == j: return 'NLIFE4T3', dict(n=j - 1)
        return 'NLIFE4C', dict(n=j - 1, m=k - j - 1)
    if k == 0: return 'NLIFE5L', {}
    return 'NLIFE5P', dict(m=k - 1)
def f2(i, j, k):
    if i >= 3:
        a = i - 3
        if k <= a: return 'NLIFEGA', dict(n=k, p=a - k, m=j)
        if j >= 3 and k <= a + 3: return 'NLIFEGT%d' % (k - a), dict(n=a, m=j - 3)
        if j >= 5:
            d = j - 5
            if k <= a + 4 + d: return 'NLIFEGB', dict(p=a, n=k - a - 4, m=d - (k - a - 4))
            if k == a + 5 + d: return 'NLIFEGT5', dict(p=a, n=d)
            return 'NLIFEGC', dict(p=a, n=d, m=k - a - 6 - d)
        if j == 4: return ('NLIFEG41', dict(n=a)) if k == a + 4 else ('NLIFEG4C', dict(n=a, m=k - a - 5))
        if j == 3: return 'NLIFEG3C', dict(n=a, m=k - a - 4)
        last = {2: 4, 1: 3, 0: 9}[j]
        if k < a + last: return 'NLIFEG%d%d' % (j, k - a), dict(n=a)
        return 'NLIFEG%dC' % j, dict(n=a, m=k - a - last)
    if i == 2:
        if j >= 3 and k <= 2: return ['NLIFEHL', 'NLIFEHT1', 'NLIFEHT2'][k], dict(m=j - 3)
        if j >= 5:
            d = j - 5
            if k <= 3 + d: return 'NLIFEHB', dict(n=k - 3, m=d - (k - 3))
            if k == 4 + d: return 'NLIFEHT5', dict(n=d)
            return 'NLIFEHC', dict(n=d, m=k - 5 - d)
        if j == 4: return ('NLIFEH41', {}) if k == 3 else ('NLIFEH4C', dict(m=k - 4))
        if j == 3: return 'NLIFEH3C', dict(m=k - 3)
        last = {2: 3, 1: 2, 0: 8}[j]
        if k == 0: return 'NLIFEH%dL' % j, {}
        if k < last: return 'NLIFEH%d%d' % (j, k), {}
        return 'NLIFEH%dC' % j, dict(m=k - last)
    if i == 1:
        if j == 0: return ('NLIFEK0L', {}) if k == 0 else ('NLIFEK0C', dict(m=k - 1))
        if k <= j - 1: return 'NLIFEKB', dict(n=k, m=j - 1 - k)
        if k == j: return 'NLIFEKT5', dict(n=j - 1)
        return 'NLIFEKC', dict(n=j - 1, m=k - j - 1)
    raise ValueError
if __name__ == '__main__':
    NM, IM, JM = map(int, sys.argv[1:4]); meta = open(sys.argv[4], 'w'); sim = open(sys.argv[5], 'w'); bad = 0; cnt = 0
    for kind, fn, i0 in (('H', f1, 0), ('C', f2, 1)):
        for n in range(1, NM + 1, 2):
            k = (n - 1) // 2
            for i in range(i0, IM + 1):
                for j in range(0, JM + 1):
                    nm, v = fn(i, j, k)
                    for x in 'nmp': v.setdefault(x, 0)
                    assert min(v.values()) >= 0, (kind, n, i, j, nm, v)
                    P, Q = R[nm]['P'], R[nm]['Q']
                    pl, pr = P[1:].split('|'); ql, qr = Q[1:].split('|')
                    tape = side(pl.split(), v) + side(pr.split(), v)
                    b = birth(n, fam(kind, i, j))
                    if tape != b: bad += 1; print('P mismatch', kind, n, i, j, nm, v); continue
                    sim.write('A %s 1 1 0\n' % b); cnt += 1
                    meta.write('%s %s,%s,n=%d,i=%d,j=%d %s %s\n' % (nm, kind, nm, n, i, j, Q[0], (side(ql.split(), v) + side(qr.split(), v)).rstrip('0')))
    print('births', cnt, 'P mismatches', bad)
