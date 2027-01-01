# agGA_stat.py (agent GA): reads the G lines of agGA_trace (no machine loop) and tabulates, per birth type,
# log2 eps = eb - 2nu', the size of the exit run, and the low-part (prefix) quantities.
import sys, collections
def typ(f):
    br, rootx, lvl, H = int(f[2]), int(f[3]), int(f[4]), int(f[5])
    if br < 2: return ('CUT-K0' if br == 0 else 'CUT-K1+') + ('-root' if rootx else '-feed')
    if lvl == 0 and H > 0: return 'D1-lvl0'
    if rootx == 1: return 'D1-rootS0'
    if rootx == 2: return 'D1-rootS'
    return 'D1-mid'
rows = []
for fn in sys.argv[1:]:
    for line in open(fn):
        if not line.startswith('G '): continue
        f = line.split(); rows.append(f)
agg = collections.defaultdict(list)
for f in rows:
    root = int(f[1]);
    if root < int(1000): continue
    t = typ(f); nu2 = int(f[8]); dnu = int(f[17]); eb = int(f[15]); eV = int(f[10]); m = int(f[9]); lam = int(f[7])
    b, L, K, mu = int(f[11]), int(f[12]), int(f[13]), int(f[14])
    tdep, t011 = int(f[30]), int(f[31])
    leps = eb - (nu2 + 2 * dnu)
    # run-top position "top": CUT: L; lvl0: b+L; root exits: m-1-tdep (= b+L or L0)
    if t.startswith('CUT'): top = L; scale = 0
    elif t == 'D1-lvl0': top = b + L
    elif t in ('D1-rootS0', 'D1-rootS'): top = (m - 1) - tdep
    else: top = None
    # excess of log|E| over the run top, normalised by e_V - (range top): for CUT/lvl0 range top is e_V; root: m-1
    if t.startswith('CUT') or t == 'D1-lvl0': ex = eb - top
    elif top is not None: ex = eb - (top + eV - (m - 1))
    else: ex = None
    agg[t].append((leps, top, ex, mu, int(f[22]), int(f[23]), int(f[24]), int(f[28]), tdep, t011, lam, eV, m, nu2))
for t in sorted(agg):
    a = agg[t]; n = len(a)
    exs = [x[2] for x in a if x[2] is not None and x[0] > -10**8]
    print(f"{t:12s} n={n:6d} max log2eps={max(x[0] for x in a):6d}  max top={max((x[1] for x in a if x[1] is not None), default=-1):5d}"
          f"  ex(logE-top[-scale]) in [{min(exs, default=0)},{max(exs, default=0)}]  max mu={max(x[3] for x in a)}"
          f"  max nDp={max(x[4] for x in a)} max nD3={max(x[5] for x in a)} max j={max(x[6] for x in a)} min ent'={min(x[7] for x in a)}"
          f"  min(2nu-maxj)={min(x[13]-x[6] for x in a)}")
    if t.startswith('D1-root') or t.endswith('-root'):
        print(f"      min tdep={min(x[8] for x in a)}  min(tdep - t011)={min(x[8]-x[9] for x in a)}  min t011={min(x[9] for x in a)}")
