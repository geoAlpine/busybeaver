#!/usr/bin/env python3
"""agAA_tokdfa.py (agent AA, 2026-12-19): build a side DFA (format "n" then n lines "d0 d1", state 0 = start,
loops on 0) that reads cells AWAY from the far end toward the head and remembers the last K token GROUPS.
A token is a maximal "0-run then 1-run" pair (lengths capped at Z and O; a capped length is 'many').  Consecutive
equal tokens form a group with a count: exact up to CAP, above CAP only its parity.  The current (incomplete)
token is kept too.  No machine is run here: this only builds an automaton.
  python3 agAA_tokdfa.py K Z O CAP OUT"""
import sys
K, Z, O, CAP = map(int, sys.argv[1:5]); out = sys.argv[5]
INF = 99
def capz(n): return n if n <= Z else Z + 1
def capo(n): return n if n <= O else O + 1
def bump(c): return c + 1 if c < CAP + 2 else CAP + 1   # CAP+1, CAP+2 = 'more than CAP, odd/even offset'
def cstep(c):
    if c < CAP: return c + 1
    if c == CAP: return CAP + 1
    return CAP + 2 if c == CAP + 1 else CAP + 1
# state: (groups tuple of (tok, count)), cur0, cur1)   start: no groups, cur0 = INF, cur1 = 0
def step(s, x):
    groups, c0, c1 = s
    if x == 0:
        if c1 == 0: return (groups, c0 if c0 == INF else capz(c0 + 1), 0)
        tok = (c0, c1); g = list(groups)
        if g and g[-1][0] == tok: g[-1] = (tok, cstep(g[-1][1]))
        else:
            g.append((tok, 1))
            if len(g) > K: g = g[1:]
        return (tuple(g), 1, 0)
    return (groups, c0, capo(c1 + 1))
start = ((), INF, 0)
idx = {start: 0}; st = [start]; tr = []
i = 0
while i < len(st):
    s = st[i]; row = []
    for x in (0, 1):
        t = step(s, x)
        if t not in idx: idx[t] = len(st); st.append(t)
        row.append(idx[t])
    tr.append(row); i += 1
    if len(st) > 2000000: sys.exit("too big")
with open(out, 'w') as f:
    f.write("%d\n" % len(st))
    for r in tr: f.write("%d %d\n" % (r[0], r[1]))
print(len(st))
