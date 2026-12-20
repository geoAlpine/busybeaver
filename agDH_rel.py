#!/usr/bin/env python3
"""agDH_rel.py: is F05 or Skelet-1-like #13 a renaming / mirror / start-state variant of any machine
mentioned in AGC*/AGD* docs (and the TSV)? Table comparison only; no machine steps."""
import itertools, re, glob, sys
T = {'F05': '1RB0LC_1RC0RA_1LD1LA_1RE1LD_---1RF_0RD1RA',
     'S13': '1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC'}
S = 'ABCDEF'
pat = re.compile(r'(?:[01-][LR-][A-F-]){2}(?:_(?:[01-][LR-][A-F-]){2}){5}')
def parse(m):
    t = {}
    for i, g in enumerate(m.split('_')):
        for r in (0, 1):
            e = g[3*r:3*r+3]
            t[(S[i], r)] = None if '-' in e else e
    return t
def key(t):
    # canonical over renamings (start state free) and mirror: min string
    best = None
    for mir in (0, 1):
        for perm in itertools.permutations(S):
            p = dict(zip(S, perm)); inv = {v: k for k, v in p.items()}
            s = ''
            for q in S:
                for r in (0, 1):
                    v = t[(inv[q], r)]
                    if v is None: s += '---'
                    else:
                        d = v[1] if not mir else ('L' if v[1] == 'R' else 'R')
                        s += v[0] + d + p[v[2]]
            if best is None or s < best: best = s
    return best
files = sorted(glob.glob('AGC*.md') + glob.glob('AGD*.md') + glob.glob('AG?_*.md') + ['TARGETS_2026-12-19_515.tsv'])
ms = {}
for f in files:
    for m in pat.findall(open(f, encoding='utf-8').read()):
        ms.setdefault(m, set()).add(f)
print(len(ms), 'distinct machine strings in', len(files), 'files')
K = {n: key(parse(m)) for n, m in T.items()}
for m, fs in sorted(ms.items()):
    k = key(parse(m))
    for n in T:
        if k == K[n]:
            print(n, 'MATCH', m, 'identical' if m == T[n] else 'VARIANT', sorted(fs)[:6])
