#!/usr/bin/env python3
"""agIJ_set.py (agent IJ, 2027-01-02): text only. (Set) on the real orbit, from the real words (agHZ_load.real()).
Per epoch: F_a, F_{a+1}, shift s, q_a; the check of Lemma IJ-E  F_{a+1} >= min(q_a - 3, F_a) - s;
the type of the defect at the zone top F_{a+1}; the net re-settle F_{a+1} - (F_a - s)."""
import sys
sys.path.insert(0, '/home/bear/busybeaver')
from agHZ_load import real
from agID_defect import defects
from agIJ_an import shift_q


def dtype(t, p):
    n = len(t); i = n - 1 - p; x = t[i]; w = x[:-1]
    if w not in ('4', '6'):
        return 'width%s' % w
    if w == '6':
        if x[-1] == 'L':
            return '6L'
        if i >= 2 and t[i - 2] == '4H' and t[i - 1] == '4L' and i + 1 < n and t[i + 1] == '4H':
            return '6H-spacing'
        return '6H-nbrs(%s %s _ %s)' % (t[i - 2], t[i - 1], t[i + 1])
    return '4H-orphan' if x[-1] == 'H' else '4L?'


R = real()
print(' a  s  q_a  F_a  F_a+1  IJ-E bound  ok  F_a+1-(F_a-s)  top defect type')
for a in sorted(R):
    if a < 12 or a + 1 not in R:
        continue
    A = R[a][1]; B = R[a + 1][1]
    s, q = shift_q(A, B)
    F = min(p for p in defects(A) if p >= 22); F1 = min(p for p in defects(B) if p >= 22)
    bnd = min(q - 3, F) - s
    print('%2d %2d %4d %4d %5d %8d %5s %8d   %s' % (a, s, q, F, F1, bnd, F1 >= bnd, F1 - (F - s), dtype(B, F1)))
