#!/usr/bin/env python3
"""agCW_rank.py (agent CW, 2026-12-20): read agCW_back `close` outputs (one file per machine) and rank machines
by the simplest closing forbidden event K. No machine steps here.
Usage: agCW_rank.py OUT1 OUT2 ...
K is "trivial" if it equals a node of the exact halting tree (tree EQj): then 'K never occurs' only restates
'the halting pattern at depth j never occurs'. GENj = K is strictly more general than a depth-j halting node.
"""
import re, sys

rows = []
for fn in sys.argv[1:]:
    m = None; ks = []
    for line in open(fn):
        if line.startswith('M '):
            m = line.split()[1]; hs = line.split()[3]
        elif line.startswith('K ') and 'CLOSED' in line:
            g = re.match(r'K (.*?)\s+cells (\d+)\s+event (\w\d) count (\d+) : CLOSED size (\d+) blocks (\d+)\s+tree (EQ|GEN)(-?\d+)\s+near (\d+)', line)
            pat, cells, evn, cnt, size, blocks, rel, dep, near = g.groups()
            ks.append(dict(pat=pat.strip(), cells=int(cells), ev=evn, cnt=int(cnt), size=int(size), rel=rel, dep=int(dep), near=int(near)))
    nontriv = [k for k in ks if k['rel'] == 'GEN']
    best = sorted(nontriv, key=lambda k: (k['cells'], -k['dep'], -k['cnt']))
    rows.append((m, hs, len(ks), len(nontriv), best[:4]))

rows.sort(key=lambda r: (0 if r[4] else 1, r[4][0]['cells'] if r[4] else 99, -(r[4][0]['dep'] if r[4] else 0)))
for m, hs, nk, nn, best in rows:
    print(f"{m}\thalt {hs}\tclosing K: {nk} (nontrivial {nn})")
    for k in best:
        print(f"    {k['pat']:<28} cells {k['cells']}  event {k['ev']} x{k['cnt']}  GEN{k['dep']}  closure {k['size']}  nearest-miss {k['near']}")
