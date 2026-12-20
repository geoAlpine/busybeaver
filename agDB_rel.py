#!/usr/bin/env python3
"""agDB_rel.py: compare transition tables of F12, F13, F14, F15 under all state renamings
(start state free) and mirror. Prints exact matches and, for each pair, the renaming with the
fewest differing entries. Table comparison only; no machine steps."""
import itertools
M = {'F12': '1RB0LE_0LC0RB_1RD1LD_1RA1LF_0LB1LE_---1LB',
     'F13': '1RB1LB_1RC1LE_1RD0LF_0LA0RD_---1LD_0LD1LF',
     'F14': '1RB1LC_1RC0LF_0LD0RC_1RA1LE_---1LA_0LC1LF',
     'F15': '1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF'}
S = 'ABCDEF'
def parse(m):
    t = {}
    for i, g in enumerate(m.split('_')):
        for r in (0, 1):
            e = g[3*r:3*r+3]
            t[(S[i], r)] = None if e == '---' else (e[0], e[1], e[2])
    return t
def mirror(t):
    return {k: (None if v is None else (v[0], 'L' if v[1] == 'R' else 'R', v[2])) for k, v in t.items()}
def rename(t, p):  # p: dict old->new
    return {(p[q], r): (None if v is None else (v[0], v[1], p[v[2]])) for (q, r), v in t.items()}
def diff(a, b):
    return [k for k in a if a[k] != b[k]]
names = list(M)
for x, y in itertools.combinations(names, 2):
    ta, tb = parse(M[x]), parse(M[y])
    for mir in (False, True):
        best = None
        tt = mirror(ta) if mir else ta
        for perm in itertools.permutations(S):
            p = dict(zip(S, perm))
            d = diff(rename(tt, p), tb)
            if best is None or len(d) < len(best[0]):
                best = (d, p)
        d, p = best
        print(f"{x}->{y} mirror={mir}: min diff {len(d)} entries; renaming {''.join(p[s] for s in S)} (A..F of {x} -> ); start {x}:A -> {p['A']}; differing {y} entries {sorted(d)}")
