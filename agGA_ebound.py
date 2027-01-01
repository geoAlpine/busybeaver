# agGA_ebound.py (agent GA): reads G lines (no machine loop).  Tests the error decomposition of AGGA §2 in relative
# units, eps = E / 4^nu':
#   eps <= 2^(Lambda + (rho - e_V) + A) + 2^(Lambda - ment + B) + 2^(-2 nu + C)
# rho = top of the exit run in V-ticks (CUT: L; level-0 D'1: b + L; root exits: run top + e_V - (m-1)); ment = smallest
# ent over the climbed tickers (D'1) or over all tickers (CUT).  For each type: the smallest A that covers every birth
# not covered by the two other terms with B = 4, C = 4, and the same with the roles exchanged.
import sys, collections
rows = [l.split() for fn in sys.argv[1:] for l in open(fn) if l.startswith('G ')]
out = collections.defaultdict(lambda: {'n': 0, 'A': -999, 'B': -999, 'C': -999, 'unc': 0, 'Aonly': -999})
BIG = 10**9
for f in rows:
    if int(f[1]) < 1000: continue
    br, rootx, lvl, H = int(f[2]), int(f[3]), int(f[4]), int(f[5])
    lam, nu2, m, eV, eb, dnu = int(f[7]), int(f[8]), int(f[9]), int(f[10]), int(f[15]), int(f[17])
    b2, L2, ment0, mentc = int(f[33]), int(f[34]), int(f[35]), int(f[36])
    if eb < -10**6: continue
    le = eb - (nu2 + 2 * dnu)
    if br < 2: t = 'CUT' + ('-root' if rootx else '-feed'); rho = L2; ment = ment0
    elif lvl == 0 and H > 0: t = 'D1-lvl0'; rho = b2 + L2; ment = BIG
    elif rootx in (1, 2): t = 'D1-root' + ('S0' if rootx == 1 else 'S'); rho = (b2 + L2 if rootx == 1 else L2) + eV - (m - 1); ment = ment0
    else: t = 'D1-mid'; rho = -BIG; ment = ment0
    a = le - (lam + rho - eV); bq = le - (lam - ment); c = le + nu2
    o = out[t]; o['n'] += 1
    # which term explains it best
    if bq <= 4 or c <= 4: o['B'] = max(o['B'], min(bq, c)) 
    else: o['A'] = max(o['A'], a)
    o['Aonly'] = max(o['Aonly'], a)
    o['C'] = max(o['C'], min(a, bq, c))
for t, o in sorted(out.items()):
    print(f"{t:10s} n={o['n']:6d}  A needed (births not covered by the Sigma/merge terms with B=C=4) = {o['A']:6d};  max over all of min(A,B,C) = {o['C']:4d};  A alone = {o['Aonly']}")
