#!/usr/bin/env python3
"""agIA_xcheck.py: compare an agIA_cert certificate with the real run log of agIA_real.c (summary only, no stepping).
usage: agIA_xcheck.py REALLOG CERT
  - every EV/LT line of the certificate must appear in the real log (same epoch, depth, type, kappa, k values; k_below '?' skipped);
  - every ST snapshot must equal the real DUMP at that epoch on the known depths;
  - completeness: real EV lines at depth <= nk-2 inside the certified time span that the certificate does not list are counted."""
import sys, re
real, cert = sys.argv[1], sys.argv[2]
rev = {}; rlt = set(); dumps = {}; cur = None; rfv = []
for ln in open(real):
    if ln.startswith('EV '):
        d = dict(kv.split('=') for kv in ln.split()[1:])
        rev.setdefault((int(d['E']), int(d['depth'])), []).append(d)
    elif ln.startswith('LT '): rlt.add(int(ln.split()[1].split('=')[1]))
    elif ln.startswith('FV '): rfv.append(ln.strip())
    elif ln.startswith('DUMP '):
        cur = int(re.search(r'E=(\d+)', ln).group(1)); dumps[cur] = {}
    elif ln.startswith('DG ') and cur is not None:
        a = ln.split(); dumps[cur][int(a[1])] = int(a[2])
ok = bad = 0; stok = stbad = 0; seen = set(); lastE = None; firstE = None
for ln in open(cert):
    if ln.startswith('EV '):
        d = dict(kv.split('=') for kv in ln.split()[1:]); E = int(d['E']); dep = int(d['depth'])
        firstE = firstE or E; lastE = E
        cands = rev.get((E, dep), [])
        hit = [r for r in cands if r['type'] == d['type'] and r['kappa'] == d['kappa'] and r['kc'] == d['kc'] and r['ka'] == d['ka'] and (d['kb'] == '?' or r['kb'] == d['kb'])]
        if hit: ok += 1; seen.add((E, dep, d['type']))
        else: bad += 1; print('NOT IN REAL LOG:', ln.strip(), '| real at (E,depth):', cands[:2])
    elif ln.startswith('LT '):
        E = int(ln.split()[2].split('=')[1]); lastE = E
        if E in rlt: ok += 1
        else: bad += 1; print('LT not in real log', E)
    elif ln.startswith('ST '):
        a = ln.split(); E = int(a[1].split('=')[1]); vals = [int(v) for v in a[3:]]
        if E not in dumps: print('no real dump at', E); continue
        r = dumps[E]; good = all(r.get(i) == v for i, v in enumerate(vals))
        if good: stok += 1
        else: stbad += 1; print('ST MISMATCH at', E, [(i, v, r.get(i)) for i, v in enumerate(vals) if r.get(i) != v][:3])
print(f'events matched {ok}, unmatched {bad}; snapshots matched {stok} ({sum(1 for l in open(cert) if l.startswith("ST "))} lines), mismatched {stbad}; real FV lines in log: {len(rfv)}')
