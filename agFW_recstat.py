# agFW_recstat.py (agent FW, 2027-01-01): summarise the REC lines of agFW_climb (one per D'1 birth).  Reads C output only.
# For each D'1 window it computes the climb exponent
#   PE = sum over pass-through levels l of (j_l - 1) - sum over the levels climbed into of (2 sigma + 1) + (exit-level B exponent)
# (the log2 of B_0 * prod (B_l / m_l) * B_exit, Lemma FW-B), and compares it with bits(N_act) and with 2 nu + 2.
import sys, re
from collections import Counter, defaultdict
fn = sys.argv[1]
C = Counter(); worst = {}; rows = 0
mx = defaultdict(lambda: -10**18); mn = defaultdict(lambda: 10**18); ex = {}
byk = defaultdict(list)
for line in open(fn):
    if not line.startswith('REC'): continue
    rows += 1
    head, lev = line.split('|', 1)
    f = dict(re.findall(r'(\w+)=(-?\d+)', head)); f = {k: int(v) for k, v in f.items()}
    root = int(head.split()[1]); nu = f['nu']; m = f['m']; eV = f['eV']; H = f['H']; lv = f['lv']; nb = f['nb']
    toks = lev.split()
    pe = 0; levels = 0; exitB = None; kind = None; b = None
    for t in toks:
        if t.startswith('P:'):
            j = int(re.match(r'P:j(\d+)', t).group(1)); pe += j - 1; levels += 1
        elif re.match(r's\d+$', t):
            pe -= 2 * int(t[1:]) + 1
        elif t.startswith('S0:'):
            mm = re.match(r'S0:(\d+),(\d+),bD(\d+)/(\d+)', t); b, L = int(mm.group(1)), int(mm.group(2)); exitB = int(mm.group(4)); kind = 'S0'
        elif t.startswith('S:'):
            mm = re.match(r'S:(\d+),bD(\d+)/(\d+)', t); b = int(mm.group(1)); exitB = int(mm.group(3)); kind = 'S'
    # exitB printed as "jl-1" for S0 (= number of bits of the level) and Bu_e = j-1 for S: both = log2 B_exit
    pe += exitB
    atroot = lv >= H
    key = (kind, 'root' if atroot else ('L0' if levels == 0 else 'up'))
    C[key] += 1
    d1 = nb - pe; d2 = (2 * nu + 2) - pe; d3 = eV - pe
    for nm, v in (('nb-PE', d1), ('2nu+2-PE', d2), ('eV-PE', d3), ('2nu+2-eV', 2 * nu + 2 - eV), ('head', f['head']), ('H', H), ('levels', levels),
                  ('nb', nb), ('ir', f['ir']), ('irr', f['irr']), ('dyr', f['dyr'])):
        if nm in ('ir', 'irr', 'dyr') and v < -1: continue
        k2 = (nm,) + key
        if v > mx[k2]: mx[k2] = v; ex[('max',) + k2] = root
        if v < mn[k2]: mn[k2] = v; ex[('min',) + k2] = root
    if atroot and kind == 'S0': byk['b_root'].append((root, b, m))
print('records', rows)
for k, v in sorted(C.items(), key=str): print(' ', v, k)
for k2 in sorted(mx, key=str):
    print('%-28s min %8d (root %7d)  max %8d (root %7d)' % (str(k2), mn[k2], ex[('min',) + k2], mx[k2], ex[('max',) + k2]))
bs = byk['b_root']
if bs:
    print('root S0 exits', len(bs), 'max b', max(x[1] for x in bs), 'max b/m', max(x[1] / x[2] for x in bs))
    hist = Counter(min(x[1], 40) for x in bs); print(' b histogram', sorted(hist.items()))
