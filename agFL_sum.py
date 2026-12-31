#!/usr/bin/env python3
"""agFL_sum.py (agent FL, 2026-12-31): reads RET/EV lines (MODE 1 of agEJ_rules or agFL_fast) and checks
FL-1 (the charge Q = val(V) - 2^e_V is constant between end events), FL-2 (the closing time of the next RA from the
birth state) and FL-3 (D_0 = val(V_birth) mod B_0; event type).  Text parsing and big-integer arithmetic only; no
machine loop.  usage: python3 agFL_sum.py FILE"""
import sys, re
from fractions import Fraction
from collections import Counter

def parse(line):
    m = re.match(r'RET #(\d+) n=(\d+) : (.*)$', line)
    k, n, toks = int(m.group(1)), int(m.group(2)), m.group(3).split()
    bar = [i for i, t in enumerate(toks) if t.startswith('|')][0]
    digs, W = toks[:bar], ' '.join(toks[bar:])
    i = len(digs)
    while i > 0 and not digs[i - 1].startswith('D'): i -= 1
    pre, V = digs[:i], [int(t.split('.')[1]) for t in digs[i:]]
    kap = sum((2 - (int(t[1:].split('.')[0]) - 1) // 3) if t.startswith('D') else 2 for t in pre)
    e = (n - 1) // 3 - 1 - kap
    val = sum(s * 4 ** j for j, s in enumerate(V))
    return dict(k=k, n=n, pre=pre, V=V, W=W, e=e, val=val, nu=len(V), Q=val - 2 ** e, kap=kap)

rows, evs = [], []
for line in open(sys.argv[1]):
    if line.startswith('RET'):
        r = parse(line.strip()); r['ev'] = evs; evs = []; rows.append(r)
    elif line.startswith('EV'):
        evs.append(line.strip())
isRA = lambda b: [x for x in b['ev'] if 'CUT' in x or x.startswith('EV D1 ')]
# FL-1
same = bad = 0
for a, b in zip(rows, rows[1:]):
    if not b['ev'] and a['pre'] == b['pre'] and a['W'] == b['W'] and a['nu'] == b['nu']:
        same += 1; bad += a['Q'] != b['Q']
print('FL-1: pairs of returns with the same prefix, W, nu and no rule event between:', same, ' Q changed:', bad)
def lowrun(D):
    L = 0
    while D & 1: L += 1; D >>= 1
    return L
births = None; n2 = ok2 = n3 = ok3 = okt = 0; gam = Counter(); typ = Counter()
for a, b in zip(rows, rows[1:]):
    ra = isRA(b)
    if not ra: continue
    e, nu = a['e'], a['nu']
    c1 = 4 ** nu - a['val']; c = c1 if 1 <= c1 <= 2 ** e else c1 + 4 ** nu
    j0 = None
    for t in reversed(a['pre']):
        if t.startswith('D'): j0 = (int(t[1:].split('.')[0]) - 1) // 3; break
    B = 2 ** e if j0 is None else 2 ** (j0 - 1)
    D = (-c) % B
    pred = ('CUT f=%d' % (3 * lowrun(D))) if D % 2 else 'D1'
    act = ('CUT f=' + re.search(r'f=(-?\d+)', ra[0]).group(1)) if 'CUT' in ra[0] else 'D1'
    okt += pred == act
    if births is not None and births['pre'] == a['pre']:
        bb = births; Cb = bb['Q'] + 2 ** e + c; g = Fraction(Cb, 4 ** bb['nu'])
        gam[(str(g), bb['W'])] += 1
        G = Cb - bb['Q']; ecl = (G - 1).bit_length() - 1      # = ceil(log2 G) - 1
        n2 += 1; ok2 += (ecl - bb['e']) == (a['k'] - bb['k']) and g in (Fraction(3, 4), 1, 2)
        Bb = B if j0 is not None else 2 ** min(e, bb['e'])
        n3 += 1; ok3 += (D % Bb) == (bb['val'] % Bb) and (j0 is None or bb['e'] >= j0 - 1)
        typ[(act[:3], 'D4-fed' if j0 == 1 else 'B0>=2', 'V_birth bottom digit odd' if bb['V'][0] % 2 else 'even')] += 1
    births = b
print('event type from D_0 = (-c) mod B_0 (DU-4/EG-1):', okt, 'of', len([1 for b in rows if isRA(b)]))
print('FL-2: closing time from the birth state, K - k_birth = ceil(log2(gamma 4^nu - Q_b)) - 1 - e_b:', ok2, 'of', n2)
print('      gamma by W at birth:', dict(gam))
print('FL-3: D_0 = val(V_birth) mod B_0:', ok3, 'of', n3)
print('      types:', dict(typ))
