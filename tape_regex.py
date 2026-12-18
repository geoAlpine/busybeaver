#!/usr/bin/env python3
"""tape_regex.py (2026-12-18, bear): a regular expression for the TAPE CONTENTS -> minimal DFA file for
cert_search2's TAPE mode.  No Turing machine is simulated here (that is all C); this only builds automata.

Syntax over the alphabet {0,1}:  0 1  ( )  |  *  +  ?  {n}  {m,n}, spaces ignored.
The language used is  { w : 0^i w 0^j in 0*(REGEX)0* for some i, j, after removing or adding blanks }, so
    w accepted  <=>  0w accepted  <=>  w0 accepted.
Output file: "n" / "accepting ids" line / n lines "d0 d1"; state 0 = start.

    python3 tape_regex.py 'REGEX' OUTFILE
    python3 tape_regex.py --cert SPEC 'REGEX with head tokens' OUTFILE    (certificate DFA directly; tokens
        <A0>..<F1> one head letter, <A.> state A on either symbol, <.1> any state on 1, <*> any head letter)
"""
import sys


class P:
    def __init__(self, s):
        self.s = s.replace(" ", ""); self.i = 0

    def peek(self):
        return self.s[self.i] if self.i < len(self.s) else None

    def alt(self):
        a = self.seq()
        while self.peek() == "|":
            self.i += 1; a = ("alt", a, self.seq())
        return a

    def seq(self):
        parts = []
        while self.peek() not in (None, "|", ")"):
            parts.append(self.rep())
        r = ("eps",)
        for p in parts:
            r = ("cat", r, p)
        return r

    def rep(self):
        a = self.atom()
        while self.peek() in ("*", "+", "?", "{"):
            c = self.peek(); self.i += 1
            if c == "*": a = ("star", a)
            elif c == "+": a = ("cat", a, ("star", a))
            elif c == "?": a = ("alt", a, ("eps",))
            else:
                j = self.s.index("}", self.i); spec = self.s[self.i:j]; self.i = j + 1
                lo_, hi_ = (spec.split(",") + [None])[:2] if "," in spec else (spec, spec)
                lo_, hi_ = int(lo_), int(hi_)
                r = ("eps",)
                for _ in range(lo_): r = ("cat", r, a)
                for _ in range(hi_ - lo_): r = ("cat", r, ("alt", a, ("eps",)))
                a = r
        return a

    def atom(self):
        c = self.peek()
        if c == "(":
            self.i += 1; a = self.alt()
            assert self.peek() == ")", "missing )"; self.i += 1
            return a
        if c == "<":
            j = self.s.index(">", self.i); tok = self.s[self.i + 1:j]; self.i = j + 1
            if tok == "*":
                lets = list(range(2, 14))
            else:
                f, b = tok[0], tok[1]
                lets = [2 + 2 * (ord(ff) - 65) + int(bb) for ff in ("ABCDEF" if f == "." else f) for bb in ("01" if b == "." else b)]
            a = ("sym", lets[0])
            for x in lets[1:]: a = ("alt", a, ("sym", x))
            return a
        assert c in ("0", "1"), f"unexpected {c!r} at {self.i}"
        self.i += 1
        return ("sym", int(c))


def nfa(ast):
    """Thompson construction: returns (start, accept, eps edges, sym edges)"""
    eps, sym = {}, {}
    cnt = [0]

    def new():
        cnt[0] += 1; return cnt[0] - 1

    def add(d, a, b):
        d.setdefault(a, []).append(b)

    def build(t):
        k = t[0]
        if k == "eps":
            s = new(); e = new(); add(eps, s, e); return s, e
        if k == "sym":
            s = new(); e = new(); add(sym, (s, t[1]), e); return s, e
        if k == "cat":
            s1, e1 = build(t[1]); s2, e2 = build(t[2]); add(eps, e1, s2); return s1, e2
        if k == "alt":
            s = new(); e = new(); s1, e1 = build(t[1]); s2, e2 = build(t[2])
            add(eps, s, s1); add(eps, s, s2); add(eps, e1, e); add(eps, e2, e); return s, e
        if k == "star":
            s = new(); e = new(); s1, e1 = build(t[1])
            add(eps, s, s1); add(eps, s, e); add(eps, e1, s1); add(eps, e1, e); return s, e
        raise ValueError(k)

    s, e = build(ast)
    return s, e, eps, sym


def dfa(regex, NA=2):
    ast = ("cat", ("cat", ("star", ("sym", 0)), P(regex).alt()), ("star", ("sym", 0)))
    s, e, eps, sym = nfa(ast)

    def close(S):
        st = list(S); S = set(S)
        while st:
            x = st.pop()
            for y in eps.get(x, []):
                if y not in S: S.add(y); st.append(y)
        return frozenset(S)

    # quotients by 0* on both sides, so that adding OR removing blank cells at either end does not change
    # membership: start = everything reachable from s by 0s; accept = states that reach e by 0s
    def zero_closure(S):
        S = set(close(S)); st = list(S)
        while st:
            x = st.pop()
            for y in sym.get((x, 0), []):
                for z in close({y}):
                    if z not in S: S.add(z); st.append(z)
        return S
    acc_states = {q for q in range(max(list(eps.keys()) + [k[0] for k in sym] + [e]) + 1) if e in zero_closure({q})}
    start = frozenset(zero_closure({s})); ids = {start: 0}; order = [start]; trans = []
    i = 0
    while i < len(order):
        S = order[i]; row = []
        for x in range(NA):
            T = close({y for a in S for y in sym.get((a, x), [])})
            if T not in ids: ids[T] = len(order); order.append(T)
            row.append(ids[T])
        trans.append(row); i += 1
    acc = [bool(acc_states & S) for S in order]
    # minimise (Moore)
    cls = [int(a) for a in acc]
    while True:
        sig = {}
        new = []
        for q in range(len(order)):
            key = (cls[q],) + tuple(cls[trans[q][x]] for x in range(NA))
            new.append(sig.setdefault(key, len(sig)))
        if len(sig) == len(set(cls)):
            cls = new; break
        cls = new
    # renumber with the start class first
    ren = {cls[0]: 0}
    for q in range(len(order)):
        ren.setdefault(cls[q], len(ren))
    n = len(ren); d = [[0] * NA for _ in range(n)]; A = [0] * n
    for q in range(len(order)):
        c = ren[cls[q]]; d[c] = [ren[cls[trans[q][x]]] for x in range(NA)]; A[c] = int(acc[q])
    return n, A, d


if __name__ == "__main__" and len(sys.argv) > 3 and sys.argv[1] == "--cert":
    # python3 tape_regex.py --cert SPEC 'REGEX over 0 1 and head tokens <A0>..<F1>, <A.>, <.1>, <*>' OUTFILE
    # -> a certificate DFA (cert_check format) for exactly that language (blank-invariant at both ends)
    spec, rx, out = sys.argv[2], sys.argv[3], sys.argv[4]
    n, A, d = dfa(rx, NA=14)
    with open(out, "w") as f:
        f.write(f"{spec}\n{n}\n")
        for q in range(n): f.write(f"{A[q]} " + " ".join(map(str, d[q])) + "\n")
    print(f"{out}: certificate DFA with {n} states")
    sys.exit(0)

if __name__ == "__main__":
    n, A, d = dfa(sys.argv[1])
    assert d[0][0] == 0, "start must loop on 0"
    with open(sys.argv[2], "w") as f:
        f.write(f"{n}\n" + " ".join(str(i) for i in range(n) if A[i]) + "\n")
        for r in d: f.write(f"{r[0]} {r[1]}\n")
    print(f"{sys.argv[2]}: {n} states, {sum(A)} accepting")
