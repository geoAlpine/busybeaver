#!/usr/bin/env python3
"""cert_explain.py (2026-12-18, bear): when cert_check fails, show a concrete counterexample as tape words.
Only automata are searched here (breadth-first over the certificate DFA); no machine is simulated.

For every reachable prefix state p (shortest u in {0,1}* reaching it) and every rule, it looks for a v with
the configuration word in K but its successor not in K (C4), or a halting head letter in K (C5), and prints
    u [f b] v   ->   successor word
The first few failures are printed, shortest first.     python3 cert_explain.py CERTFILE [MAX=5]
"""
import sys
from collections import deque

NL = 14


def load(path):
    with open(path) as f:
        toks = f.read().split()
    spec, n, i = toks[0], int(toks[1]), 2
    start_t = 0
    if toks[i] == "START": start_t = int(toks[i + 1]); i += 2
    acc, d = [], []
    for q in range(n):
        acc.append(int(toks[i])); d.append([int(x) for x in toks[i + 1:i + 1 + NL]]); i += 1 + NL
    return spec, acc, d, start_t


def H(f, b): return 2 + 2 * f + b


def word(u, h, v):
    return "".join(map(str, u)) + f"[{'ABCDEF'[(h - 2) // 2]}{(h - 2) % 2}]" + "".join(map(str, v))


def run(d, q, w):
    for x in w: q = d[q][x]
    return q


def main():
    spec, acc, d, _ = load(sys.argv[1]); MAX = int(sys.argv[2]) if len(sys.argv) > 2 else 5
    rules = {}
    for f in range(6):
        for b in range(2):
            t = spec[7 * f + 3 * b: 7 * f + 3 * b + 3]
            rules[(f, b)] = None if t[0] == "-" else (int(t[0]), 1 if t[1] == "R" else -1, ord(t[2]) - 65)
    # shortest u for each prefix state
    pre = {0: []}; dq = deque([0])
    while dq:
        q = dq.popleft()
        for x in (0, 1):
            r = d[q][x]
            if r not in pre: pre[r] = pre[q] + [x]; dq.append(r)

    def diff(X, Y):
        """shortest v in {0,1}* with X->accept and Y->reject"""
        seen = {(X, Y): []}; dq = deque([(X, Y)])
        while dq:
            a, b = dq.popleft(); v = seen[(a, b)]
            if acc[a] and not acc[b]: return v
            for x in (0, 1):
                nxt = (d[a][x], d[b][x])
                if nxt not in seen: seen[nxt] = v + [x]; dq.append(nxt)
        return None

    found = 0
    for p, u in sorted(pre.items(), key=lambda kv: len(kv[1])):
        for (f, b), r in rules.items():
            h = H(f, b)
            if r is None:
                # C5: is anything accepted after p.h ?
                seen = {d[p][h]: []}; dq = deque([d[p][h]]); hit = None
                while dq:
                    q = dq.popleft()
                    if acc[q]: hit = seen[q]; break
                    for x in (0, 1):
                        if d[q][x] not in seen: seen[d[q][x]] = seen[q] + [x]; dq.append(d[q][x])
                if hit is not None:
                    print(f"C5 halting configuration accepted: {word(u, h, hit)}"); found += 1
                continue
            c, mv, g = r
            for x in (0, 1):
                if mv > 0:
                    X = d[d[p][h]][x]; Y = d[d[p][c]][H(g, x)]
                    v = diff(X, Y)
                    if v is not None:
                        print(f"C4 {'ABCDEF'[f]}{b} -> {c}R{'ABCDEF'[g]}:  {word(u, h, [x] + v)}  ->  {word(u + [c], H(g, x), v)}  (not accepted)"); found += 1
                else:
                    X = d[d[p][x]][h]; Y = d[d[p][H(g, x)]][c]
                    v = diff(X, Y)
                    if v is not None:
                        print(f"C4 {'ABCDEF'[f]}{b} -> {c}L{'ABCDEF'[g]}:  {word(u + [x], h, v)}  ->  {word(u, H(g, x), [c] + v)}  (not accepted)"); found += 1
                if found >= MAX: return
            if found >= MAX: return
    if not found: print("no C4/C5 counterexample found")


if __name__ == "__main__":
    main()
