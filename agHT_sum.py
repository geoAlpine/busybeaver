#!/usr/bin/env python3
"""agHT_sum.py (agent HT, 2027-01-02): text only. Reads agHT_seg output (HT0, HTG, EPOCH, FVW, HRG m=0 lines) and prints per epoch a:
  n_a, n_Z(a+1), cells(W_{a+1}) vs 6n_a+14, L_1(W_a), d_fin, delta = d_fin+L_1-4, x = N_fin*2^{L_1(W_a)} (exact fraction -> float),
  log2(x - 13) or log2(x - 59/4), G_C/c_1(W_{a+1}) (from HRG m=0), z-b at the last bottom call, b'-(b-2d+1), bb-(b_a+7)."""
import sys, re, math
from fractions import Fraction as F
W, NZ, C, G, B, BP = {}, {}, {}, {}, {}, {}
last = None; lastG = None
for line in open(sys.argv[1], errors='replace'):
    if line.startswith('FVW a='):
        h, t = line.split(':', 1); a = int(re.search(r'a=(\d+)', h).group(1)); W[a] = t.split(); NZ[a] = int(re.search(r'nz=(\d+)', h).group(1))
    elif line.startswith('HT0 '):
        a = int(re.search(r'a=(\d+)', line).group(1)); C[a] = re.search(r'C=([01]*)', line).group(1)
        B[a] = (int(re.search(r' b=(-?\d+)', line).group(1)), int(re.search(r' z=(-?\d+)', line).group(1))); last = a
    elif line.startswith('HTG '):
        lastG = int(re.search(r' b=(-?\d+)', line).group(1))
    elif line.startswith('EPOCH a=') and last is not None:
        if int(re.search(r'a=(\d+)', line).group(1)) == last + 1: BP[last] = lastG
    elif line.startswith('HRG ') and ' m=0 ' in line:
        G[int(re.search(r'a=(\d+)', line).group(1))] = float(re.search(r'log2G=(\S+)', line).group(1))
Lw = lambda ws: sum(int(x[:-1]) // 2 - 3 for x in ws)
cells = lambda ws: sum(int(x[:-1]) for x in ws)
print('a n_a nZ(a+1) cells(W_a+1) 6n+14 L1(W_a) d_fin delta x log2(x-base) G_C/c1 z-b bprime_chk bb_chk')
for a in sorted(C):
    if a not in W or a + 1 not in W: continue
    n = len(W[a]); l1 = Lw(W[a]); d = len(C[a]); x = int(C[a], 2) * F(2) ** l1
    base = F(13) if x < 14 else (F(59, 4) if x < 15 else None)
    e = (math.log2(float(x - base)) if base is not None and x > base else float('nan'))
    g = 2 ** (G[a + 1] - Lw(W[a + 1])) if a + 1 in G else float('nan')
    b, z = B[a]; bp = BP.get(a)
    bpc = (bp - (b - 2 * d + 1)) if bp is not None else 'na'
    bbc = ((bp + cells(W[a + 1])) - (b + cells(W[a]) + 7)) if bp is not None else 'na'
    print(a, n, NZ[a + 1], cells(W[a + 1]), 6 * n + 14, l1, d, d + l1 - 4, round(float(x), 9), round(e, 3), round(g, 6), z - b, bpc, bbc)
