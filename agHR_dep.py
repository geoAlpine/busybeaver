#!/usr/bin/env python3
# hr_dep.py (agent HR): text only. Per run output: the phase-3 deposit height h = log2 G at the last snapshot (m = 0),
# the new word's left weight L_1 = Lc1 of HRE, the created word's left end at m = 0, and E = tokens created - tokens eaten.
import sys, gzip
def opn(p): return gzip.open(p,'rt',errors='replace') if p.endswith('.gz') else open(p,errors='replace')
for f in sys.argv[1:]:
    g=None; hre=None; first=None; last=None
    for ln in opn(f):
        if ln.startswith('HRG ') and ' m=0 ' in ln: g=ln.split()
        elif ln.startswith('HRE '): hre=dict(kv.split('=') for kv in ln.split()[1:])
        elif ln.startswith('HRS '):
            d=dict(kv.split('=',1) for kv in ln.split()[1:])
            if first is None: first=d
            last=d
    G=float(g[5].split('=')[1]); L1=int(hre['Lc1']); n=int(hre['n']); m0=int(first['m']); ncr=int(last['n']); Lo=int(last['Lc1'])
    print('%-22s eaten=%d created=%d E=%d  Lo(end of phase 2)=%d  L1(new)=%d  rise(C part)=%d  C-part tokens=%d  h=log2 G_C=%.2f  h-L1=%.2f'%(f,m0,ncr,ncr-m0,Lo,L1,L1-Lo,n-ncr,G,G-L1))
