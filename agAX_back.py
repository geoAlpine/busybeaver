#!/usr/bin/env python3
"""agAX_back.py (agent AX, 2026-12-19): backward closure of the halting set for machine #1 as regular languages.
No machine is run here (no stepping loop): only automata over the 14 configuration letters are built.

Configuration words: letters 0, 1 and h(f,b) = 2+2f+b (exactly one head letter); every language here is closed under
adding/removing blank cells at both ends.  B0 = words whose head letter is a halting (f,b).  pre(B) = words c with
step(c) in B (one machine step, written as a small rewrite around the head; a missing neighbour cell is a blank).
B_{n+1} = B_n | pre(B_n).  If B_{n+1} == B_n (a fixpoint) and the blank start word h(A,0) is not in it, then
K = (well-formed words) \\ B_n is a forward-closed language without halting words: a cert_check certificate.
The script writes the certificate in cert_check format when a fixpoint is reached (it is only checked by cert_check).
Per round it prints the size of the minimal DFA of B_n, so non-convergence (growth) is visible.
  python3 agAX_back.py SPEC ROUNDS [CERTOUT]
env SIDES=prefix: after rounds n in SIDESAT (comma list), write the side automata of B_n for cert_search2 FILE mode:
  prefix_L<n>.txt = the {0,1}-part of B_n's DFA read left to right (states reachable from the start by 0/1),
  prefix_R<n>.txt = a DFA reading the right part from its far end: state = set of B_n-states from which the rest is
  accepted (subset construction of the reverse), start = accepting set.  (Interpolation-style abstraction: the side
  automata separate exactly what B_n's DFA separates.)"""
import sys, os

NL = 14
spec = sys.argv[1]; ROUNDS = int(sys.argv[2]); OUT = sys.argv[3] if len(sys.argv) > 3 else None
RULE = {}
for f in range(6):
    for b in range(2):
        t = spec[7 * f + 3 * b: 7 * f + 3 * b + 3]
        RULE[(f, b)] = None if t[0] == '-' else (int(t[0]), 1 if t[1] == 'R' else -1, ord(t[2]) - 65)
H = lambda f, b: 2 + 2 * f + b


def minimize(n, acc, d):
    """Moore refinement; returns (n, acc, d) minimal, start 0, only states reachable from 0."""
    # reachable
    seen = [False] * n; order = [0]; seen[0] = True
    for q in order:
        for x in range(NL):
            r = d[q][x]
            if not seen[r]: seen[r] = True; order.append(r)
    idx = {q: i for i, q in enumerate(order)}
    m = len(order)
    dd = [[idx[d[q][x]] for x in range(NL)] for q in order]
    aa = [acc[q] for q in order]
    cls = [1 if a else 0 for a in aa]
    while True:
        sig = {}
        new = [sig.setdefault((cls[q],) + tuple(cls[dd[q][x]] for x in range(NL)), len(sig)) for q in range(m)]
        if len(sig) == len(set(cls)):
            cls = new; break
        cls = new
    ren = {cls[0]: 0}
    for q in range(m): ren.setdefault(cls[q], len(ren))
    k = len(ren); D = [[0] * NL for _ in range(k)]; A = [False] * k
    for q in range(m):
        c = ren[cls[q]]; D[c] = [ren[cls[dd[q][x]]] for x in range(NL)]; A[c] = aa[q]
    return k, A, D


def base():
    # states: 0 = before head, 1 = after head on a halting letter (accept), 2 = dead (non-halting head or 2nd head)
    d = [[0] * NL for _ in range(3)]; acc = [False, True, False]
    for x in range(NL):
        if x < 2: d[0][x] = 0; d[1][x] = 1; d[2][x] = 2
        else:
            f, b = (x - 2) // 2, (x - 2) % 2
            d[0][x] = 1 if RULE[(f, b)] is None else 2
            d[1][x] = 2; d[2][x] = 2
    return minimize(3, acc, d)


def pre(B):
    """NFA for {c : step(c) in B} (c has the needed neighbour cell inside the word), determinised;
    then padded: result = {c : 0 c 0 in that set}."""
    n, acc, d = B
    # NFA states: ('p', q) before head; ('b', q, a) holding cell a before a left-moving head; ('r', q, g) after a
    # right-moving head, waiting for the next cell; ('o', q) after the rewrite.
    def moves(s, x):
        k = s[0]; out = []
        if k == 'p':
            q = s[1]
            if x < 2:
                out.append(('p', d[q][x])); out.append(('b', q, x))
            else:
                f, b = (x - 2) // 2, (x - 2) % 2; r = RULE[(f, b)]
                if r is not None and r[1] == 1: out.append(('r', d[q][r[0]], r[2]))
        elif k == 'b':
            q, a = s[1], s[2]
            if x >= 2:
                f, b = (x - 2) // 2, (x - 2) % 2; r = RULE[(f, b)]
                if r is not None and r[1] == -1: out.append(('o', d[d[q][H(r[2], a)]][r[0]]))
        elif k == 'r':
            q, g = s[1], s[2]
            if x < 2: out.append(('o', d[q][H(g, x)]))
        else:
            if x < 2: out.append(('o', d[s[1]][x]))
        return out
    def isacc(S): return any(s[0] == 'o' and acc[s[1]] for s in S)
    start = frozenset([('p', 0)])
    # padded start: after reading one 0
    st0 = frozenset(t for s in start for t in moves(s, 0))
    idx = {st0: 0}; lst = [st0]; D = []
    i = 0
    while i < len(lst):
        S = lst[i]; row = []
        for x in range(NL):
            T = frozenset(t for s in S for t in moves(s, x))
            if T not in idx: idx[T] = len(lst); lst.append(T)
            row.append(idx[T])
        D.append(row); i += 1
        if len(lst) > 400000: sys.exit("pre: too many subsets")
    # accept c iff reading c then one more 0 reaches acceptance
    A = [isacc(frozenset(t for s in S for t in moves(s, 0))) for S in lst]
    return minimize(len(lst), A, D)


def union(X, Y):
    n1, a1, d1 = X; n2, a2, d2 = Y
    idx = {(0, 0): 0}; lst = [(0, 0)]; D = []; A = []
    i = 0
    while i < len(lst):
        p, q = lst[i]; row = []
        for x in range(NL):
            t = (d1[p][x], d2[q][x])
            if t not in idx: idx[t] = len(lst); lst.append(t)
            row.append(idx[t])
        D.append(row); A.append(a1[p] or a2[q]); i += 1
    return minimize(len(lst), A, D)


def same(X, Y):
    n1, a1, d1 = X; n2, a2, d2 = Y
    seen = {(0, 0)}; st = [(0, 0)]
    while st:
        p, q = st.pop()
        if a1[p] != a2[q]: return False
        for x in range(NL):
            t = (d1[p][x], d2[q][x])
            if t not in seen: seen.add(t); st.append(t)
    return True


def accepts(X, word):
    n, a, d = X; q = 0
    for x in word: q = d[q][x]
    return a[q]


def sides(X, lout, rout):
    n, a, d = X
    # left: states reachable by 0/1 from 0
    seen = {0: 0}; order = [0]
    for q in order:
        for x in (0, 1):
            if d[q][x] not in seen: seen[d[q][x]] = len(order); order.append(d[q][x])
    with open(lout, 'w') as f:
        f.write("%d\n" % len(order))
        for q in order: f.write("%d %d\n" % (seen[d[q][0]], seen[d[q][1]]))
    # right: subsets
    S0 = frozenset(q for q in range(n) if a[q]); idx = {S0: 0}; lst = [S0]; rows = []
    i = 0
    while i < len(lst):
        S = lst[i]; row = []
        for x in (0, 1):
            T = frozenset(p for p in range(n) if d[p][x] in S)
            if T not in idx: idx[T] = len(lst); lst.append(T)
            row.append(idx[T])
        rows.append(row); i += 1
    if rows[0][0] != 0: print("warning: right start does not loop on 0")
    with open(rout, 'w') as f:
        f.write("%d\n" % len(lst))
        for row in rows: f.write("%d %d\n" % tuple(row))
    print("  sides:", lout, len(order), rout, len(lst), flush=True)


B = base()
print("round 0: |B| =", B[0], flush=True)
for r in range(1, ROUNDS + 1):
    P = pre(B)
    B2 = union(B, P)
    print("round %d: |pre| = %d  |B| = %d  start-in-B = %s" % (r, P[0], B2[0], accepts(B2, [H(0, 0)])), flush=True)
    if os.environ.get("SIDES") and str(r) in os.environ.get("SIDESAT", "").split(","):
        sides(B2, os.environ["SIDES"] + "_L%d.txt" % r, os.environ["SIDES"] + "_R%d.txt" % r)
    if same(B, B2):
        print("FIXPOINT at round", r, flush=True)
        if OUT and not accepts(B2, [H(0, 0)]):
            # certificate: well-formed (exactly one head) and not in B.  Product with a 3-state head counter.
            n, a, d = B2
            idx = {(0, 0): 0}; lst = [(0, 0)]; D = []; A = []
            i = 0
            while i < len(lst):
                q, c = lst[i]; row = []
                for x in range(NL):
                    t = (d[q][x], min(2, c + (1 if x >= 2 else 0)))
                    if t not in idx: idx[t] = len(lst); lst.append(t)
                    row.append(idx[t])
                D.append(row); A.append(c == 1 and not a[q]); i += 1
            k, AA, DD = minimize(len(lst), A, D)
            with open(OUT, 'w') as f:
                f.write("%s\n%d\n" % (spec, k))
                for q in range(k): f.write("%d %s\n" % (1 if AA[q] else 0, " ".join(map(str, DD[q]))))
            print("certificate written:", OUT, k, "states")
        break
    B = B2
