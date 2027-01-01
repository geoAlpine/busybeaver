#!/usr/bin/env python3
"""agGD_stat.py (agent GD, 2027-01-01): joins agGD_sofic VALIDATE 'D' lines with agGD_trace 'G' lines by root and
summarises the deficit (non-fossil bottom zone), the lowest 11, the exit run and the FY-1 error height.
Reads text only; no machine loop.  usage: agGD_stat.py DLINES TRACEFILE"""
import sys, collections
D = {}
for ln in open(sys.argv[1]):
    f = ln.split()
    if f and f[0] == 'D':
        D[int(f[1])] = dict(eV=int(f[3]), def_=int(f[5]), low=int(f[7]), mfall=int(f[9]), mfall_h=int(f[11]), mfa=int(f[13]))
G = {}
order = []
for ln in open(sys.argv[2]):
    if ln.startswith('G '):
        a = ln.split('|')[0].split(); b = ln.split('|')[2].split(); c = ln.split('|')[3].split()
        r = int(a[1]); order.append(r)
        G[r] = dict(br=int(a[2]), rootx=int(a[3]), lv=int(a[4]), H=int(a[5]), lam=int(a[7]), eV=int(a[10]), b=int(a[11]), L=int(a[12]), K=int(a[13]), eb=int(a[15]),
                    jfeed=int(a[18]), tdep=int(b[0]), b2=int(c[0]), L2=int(c[1]))
keys = sorted(D)
print("strings", len(keys), "with G line", sum(1 for r in keys if r in G))
h = collections.Counter(); mx = max(D[r]['def_'] for r in keys)
for r in keys: h[min(D[r]['def_'] // 10, 20)] += 1
print("deficit histogram by tens:", dict(sorted(h.items())), "max", mx, "at root", max(keys, key=lambda r: D[r]['def_']))
print("max lowest-11 height", max(D[r]['low'] for r in keys), "; max (low11 - deficit)", max(D[r]['low'] - D[r]['def_'] for r in keys))
print("max 11-free factor overall (below the top 45 bits)", max(D[r]['mfall'] for r in keys), "; inside the accepted part", max(D[r]['mfa'] for r in keys))
big = [r for r in keys if D[r]['mfall'] > 38]
print("strings with an 11-free factor > 38:", len(big), "; of these, factor reaching into the deficit zone:", sum(1 for r in big if D[r]['mfall_h'] < D[r]['def_']))
# consecutive-birth recursion: deficit(t+1) vs deficit(t), error height eb(t), exit run top
pos = {r: i for i, r in enumerate(order)}
rows = []
for r in keys:
    if r not in G or r not in pos: continue
    i = pos[r]
    if i + 1 < len(order) and order[i + 1] in D:
        r2 = order[i + 1]; g = G[r]
        top = (g['b2'] + g['L2']) if g['b2'] >= 0 else g['L2']
        rows.append((r, D[r]['def_'], D[r2]['def_'], g['eb'], g['br'], g['lv'], g['rootx'], D[r]['low'], top))
if rows:
    print("consecutive pairs", len(rows))
    print("max deficit' - deficit", max(x[2] - x[1] for x in rows), "; max deficit' - eb", max(x[2] - x[3] for x in rows),
          "; max deficit' - max(deficit-2, eb)", max(x[2] - max(x[1] - 2, x[3]) for x in rows))
    byb = collections.defaultdict(list)
    for x in rows: byb[(x[4], min(x[5], 2), x[6])].append(x)
    for k in sorted(byb):
        v = byb[k]
        print(" br %d lv %s rootx %d: n %d, max eb %d, max eb-low11 %d, max deficit' %d, max deficit'-deficit %d" % (k[0], k[1] if k[1] < 2 else '>=2', k[2], len(v), max(x[3] for x in v), max(x[3] - x[7] for x in v), max(x[2] for x in v), max(x[2] - x[1] for x in v)))
# GD-4 check: deficit(t) <= max_k (eb_(t-k-1) + 1 - sigma_(t,k) + k) + 12, from the E lines of all births
E = []
for ln in open(sys.argv[2]):
    if ln.startswith('E '):
        f = ln.split(); E.append((int(f[1]), int(f[3]), int(f[9])))
idxE = {r: i for i, (r, _, _) in enumerate(E)}
worst = None; nchk = 0; slack = []
for r in keys:
    if r not in idxE: continue
    t = idxE[r]; best = -10**9; sig = 0
    for k in range(0, min(t, 400)):
        u = t - k - 1
        best = max(best, E[u][1] + 1 - sig + k)
        sig += E[u][2]
    bound = best + 12; d = D[r]['def_']; nchk += 1; slack.append(bound - d)
    if d > bound and (worst is None or d - bound > worst[0]): worst = (d - bound, r, d, bound)
print("GD-4 check on", nchk, "strings: violations", 0 if worst is None else worst, "; min slack", min(slack) if slack else None, "; max bound", max(s + D[r]['def_'] for s, r in zip(slack, [r for r in keys if r in idxE])) if slack else None)
ebh = collections.Counter(min(e[1] // 10, 30) for e in E if e[0] >= 1000)
print("eb (log2|E|) histogram by tens, births after root 1000:", dict(sorted(ebh.items())), "max", max(e[1] for e in E if e[0] >= 1000))
