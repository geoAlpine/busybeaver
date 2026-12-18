#!/usr/bin/env python3
"""agD_acc.py: is a configuration word (0/1 with one [Xb] head) accepted by a certificate DFA?  Automata only.
    python3 agD_acc.py CERT 'word' ..."""
import sys, re
toks = open(sys.argv[1]).read().split(); n = int(toks[1]); i = 2
if toks[i] == "START": i += 2
acc, d = [], []
for q in range(n): acc.append(int(toks[i])); d.append([int(x) for x in toks[i + 1:i + 15]]); i += 15
for w in sys.argv[2:]:
    q = 0; j = 0; path = []
    while j < len(w):
        if w[j] == "[": x = 2 + 2 * (ord(w[j + 1]) - 65) + int(w[j + 2]); j += 4
        else: x = int(w[j]); j += 1
        q = d[q][x]; path.append(q)
    dead = next((k for k, p in enumerate(path) if all(d[p][a] == p for a in range(14)) and not acc[p]), None)
    print("ACCEPT" if acc[q] else f"REJECT (dead from symbol {dead})", w[:80])
