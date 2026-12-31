# agFW_r0stat.py (agent FW, 2027-01-01): reads agFW_climb REC lines (C output) and tabulates, per D'1 window:
# the clock phase c/2^eV, f_max = max over climbed levels of (y+2)/2^ent, the FW-IR bound sum, and which of FW-R0's
# sufficient conditions excludes DY-R at windows that reach the root level.  No machine loop.
import sys, re
from collections import Counter
for fn in sys.argv[1:]:
    C = Counter(); cmax = 0; fmax = 0; ncl = Counter()
    for l in open(fn):
        h, lev = l.split('|', 1)
        f = dict(re.findall(r'(\w+)=(\S+)', h))
        H = int(f['H']); lv = int(f['lv']); cf = int(f['cf']) / 2 ** 48; fm = int(f['fmax']) / 2 ** 48
        cmax = max(cmax, cf); fmax = max(fmax, fm)
        ncl[(round(cf, 2), f['W'], int(f['eV']) - 2 * int(f['nu']))] += 1
        if lv < H: continue
        even = 'S0:' in lev                       # D_root even with a long run (the DY-R-relevant branch)
        if H == 0:
            C[('rootfed', 'S0' if even else 'S', 'c<1/4' if cf < 0.25 else 'c>=1/4')] += 1; continue
        why = 'top: y+2<2^(M-2)' if f['top4'] == '1' else ('w_H dense' if f['wsp'] == '0' else 'neither')
        C[('climb', 'S0' if even else 'S', why)] += 1
    print(fn); print('  max c/2^eV = %.4f   max f = %.4f   (c/2^eV, W, eV-2nu) classes: %d' % (cmax, fmax, len(ncl)))
    for k, v in sorted(C.items()): print('  ', v, k)
