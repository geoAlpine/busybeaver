# agCJ_equiv.py (agent CJ, 2026-12-20): is a machine F09's transition table up to state renaming and mirror (L<->R)?
# Pure table comparison, no machine steps.   python3 agCJ_equiv.py
import itertools
def parse(s):
    t = {}
    for i, blk in enumerate(s.split('_')):
        for b in range(2):
            x = blk[3*b:3*b+3]
            t[(i, b)] = None if x[0] == '-' else (int(x[0]), x[1], ord(x[2]) - 65)
    return t
F09 = parse('1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB---')
oth = {'F02': '1RB---_1RC1RF_1LD1RE_1LB1LD_0RB0RC_1RA0LF', 'F03': '1RB0LA_1RC---_1RD1RA_1LE1RF_1LC1LE_0RC0RD',
       'F11': '1RB1RE_1LC1RD_1LA1LC_0RA0RB_1RF0LE_1RA---'}
for name, s in oth.items():
    T = parse(s)
    for mir in (0, 1):
        for perm in itertools.permutations(range(6)):          # F09 state i  ->  state perm[i] of the other machine
            ok = True
            for (i, b), v in F09.items():
                w = T[(perm[i], b)]
                if v is None or w is None:
                    if (v is None) != (w is None): ok = False; break
                    continue
                d = v[1] if not mir else ('L' if v[1] == 'R' else 'R')
                if w != (v[0], d, perm[v[2]]): ok = False; break
            if ok:
                print(name, 'mirror' if mir else 'same', '; its start state A is F09 state', 'ABCDEF'[perm.index(0)])
