#!/usr/bin/env python3
"""agEW_sum.py (agent EW): summarize agEW_dirty output files (no machine loop; parsing only).
usage: python3 agEW_sum.py out1.txt [out2.txt ...]"""
import sys, re, collections

for fn in sys.argv[1:]:
    txt = open(fn, errors='replace').read().splitlines()
    T = sum(1 for l in txt if l.startswith('T '))
    X = sum(1 for l in txt if l.startswith('T ') and 'RES=X' in l)
    summ = [l for l in txt if l.startswith(('EWSUM', 'EWCLIP', 'EWCHAIN'))]
    flags = collections.Counter(); first = collections.Counter(); nep = 0
    for l in txt:
        if l.startswith('EWK') and ' FIRST[' in l:
            n = int(re.search(r'EWK n=(\d+)', l).group(1)); nep += n
            fl = re.search(r'flags=(\S*)', l).group(1)
            for f in fl.split(','):
                if f and f != '-':
                    flags[f] += n
            if fl == '-':
                flags['(none)'] += n
            ft = re.search(r'FIRST\[(\S+)', l).group(1)
            first[re.sub(r'\d+$', lambda m: m.group(0) if len(m.group(0)) < 3 else 'B', ft)] += n
    aface = collections.Counter(); f2f = collections.Counter(); i1 = collections.Counter()
    for l in txt:
        m = re.match(r'CEN n=(\d+) (.*)', l)
        if not m:
            continue
        n, k = int(m.group(1)), m.group(2)
        if k.startswith('AFACE'):
            lj = int(re.search(r'lastj=(-?\d+)', k).group(1))
            route = 'j=0 (F3-type)' if lj == 0 else ('j=1 mod 3 (F2-type)' if lj % 3 == 1 else ('j=0 mod 3, j>=3' if lj > 0 and lj % 3 == 0 else 'other'))
            f = re.search(r'f=(\S+)', k).group(1); r = re.search(r'rule=(\S+)', k).group(1)
            aface[(route, r, f)] += n
        elif k.startswith('F2F'):
            f2f[re.sub(r' c=\S+', '', k)] += n
        elif k.startswith('I1 '):
            a = re.search(r'a=(\S+)', k).group(1)
            i1[('a=' + a, 'dw=' + re.search(r'dw=(\d)', k).group(1))] += n
    f4 = [l for l in txt if l.startswith('FACE4')]
    print(f'== {fn}: trials {T}, X {X}, dirty episodes {nep}')
    for s in summ:
        print('  ' + s)
    print('  first dirty RA:', dict(first.most_common(12)))
    print('  episode flags :', dict(flags.most_common()))
    if aface:
        print('  anomalous faces by route of the last z=3 merge over a =2 run:')
        for k, v in sorted(aface.items(), key=lambda x: -x[1]):
            print(f'    {v:7d}  {k}')
    if f2f:
        print('  F2-type merges (z=3 over =2 run, j>0, j != 2 mod 3):')
        for k, v in sorted(f2f.items(), key=lambda x: -x[1])[:12]:
            print(f'    {v:7d}  {k}')
    if i1:
        print('  k=1 I-events by the 0-run after the token (a>=3 would be X2-prone):', dict(sorted(i1.items())))
    for l in f4[:10]:
        print('  ' + l)
