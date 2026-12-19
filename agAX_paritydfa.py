#!/usr/bin/env python3
"""agAX_paritydfa.py (agent AX, 2026-12-19): side DFA for cert_search2 FILE mode (format "n" then n lines "d0 d1",
state 0 = start, loops on 0) that reads cells from the far end toward the head and keeps
  * the last K token GROUPS exactly (a token = maximal "0-run then 1-run", lengths capped at Z and O),
    a group = consecutive equal tokens with a count exact up to CAP, above CAP only its parity,
  * the current (incomplete) token,
  * NODD = number of BODY groups (token (2,1) = "001" or (1,2) = "011" read this way) with an odd count that have
    left the window, capped at OC (OC = 0: not kept).  This is the "how many odd blocks" counter of I'''.
No machine is run here: this only builds an automaton (allowed in Python by CLAUDE.md).
  python3 agAX_paritydfa.py K Z O CAP OC OUT [DESCFILE]"""
import sys
K, Z, O, CAP, OC = map(int, sys.argv[1:6]); out = sys.argv[6]
import os
# env ALLOW="p,q p,q ..." (p = 99 for the first token after the blank): a completed token outside the list sends the
# automaton to the absorbing state JUNK (so the abstraction keeps only these tokens; JUNK stands for "anything")
ALLOW = None
if os.environ.get("ALLOW"):
    ALLOW = {tuple(int(v) for v in w.split(",")) for w in os.environ["ALLOW"].split()}
JUNK = ("JUNK",)
INF = 99
BODY = {(2, 1), (1, 2)}
def capz(n): return n if n <= Z else Z + 1
def capo(n): return n if n <= O else O + 1
def cstep(c):
    if c < CAP: return c + 1
    if c == CAP: return CAP + 1
    return CAP + 2 if c == CAP + 1 else CAP + 1
def odd(c):
    if c <= CAP: return c % 2
    return (CAP + 1) % 2 if c == CAP + 1 else CAP % 2
def step(s, x):
    if s == JUNK: return JUNK
    groups, c0, c1, nodd = s
    if x == 0:
        if c1 == 0: return (groups, c0 if c0 == INF else capz(c0 + 1), 0, nodd)
        tok = (c0, c1); g = list(groups)
        if ALLOW is not None and tok not in ALLOW: return JUNK
        if g and g[-1][0] == tok: g[-1] = (tok, cstep(g[-1][1]))
        else:
            g.append((tok, 1))
            if len(g) > K:
                old = g[0]; g = g[1:]
                if OC and old[0] in BODY and odd(old[1]): nodd = min(OC, nodd + 1)
        return (tuple(g), 1, 0, nodd)
    return (groups, c0, capo(c1 + 1), nodd)
start = ((), INF, 0, 0)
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
if len(sys.argv) > 7:
    with open(sys.argv[7], 'w') as f:
        for q, s in enumerate(st):
            if s == JUNK: f.write("%d JUNK\n" % q); continue
            g, c0, c1, nd = s
            f.write("%d %s cur=(%s,%d) nodd=%d\n" % (q, " ".join("%s^%s" % ("0" * t[0] + "1" * t[1] if t[0] != INF else "$1" * 1, c) for t, c in g), "$" if c0 == INF else c0, c1, nd))
print(len(st))
