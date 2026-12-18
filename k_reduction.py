#!/usr/bin/env python3
"""k_reduction.py (2026-12-18, bear): K = 1RB0LD_1LC0RA_1RA1LB_1LA1LE_1RF0LC_---0RE reduced to a map on one
integer, every step of the reduction MEASURED (K_REDUCTION_2026-12-18.md).

Configuration family  X(a, b) = state D, head on the blank just left of  0 (1 0)^a 1^b,  blank elsewhere.
Measured here, by running K on detached tapes (first return to the family as a new left record in D):

  [micro]  b >= 3 :  X(a, b) -> X(a+2, b-2)                      (a + b invariant)
  [end-1]  H_n < A < H_{n+1}-1 :  X(A, 1) -> X(H_{n+1}-1-A, 4(A-H_n)-3);   A = H_{n+1}-1 : +2 / -2
  [end-2]  X(A, 2) behaves as X(A+1, 1)
  [halt]   X(H_n, 1) and X(H_n - 1, 2) halt,        H_n = 10*2^n - n - 9   (1, 10, 29, 68, 147, ...)

Hence with A = a + b - 1 (the value the micro steps carry to the end rule):

      A  ->  H_n + 3(A - H_n) + n + 3      for H_n < A < H_{n+1};   HALT iff some A = H_n.

[OBSERVED] reduction: each rule is checked on finite ranges (below), and the map reproduces K's real
blank-tape left epochs (a, b) = (4,613), (8,1237), (19,2473), (51,4905), (146,9645), (430,18749).
It is not a proof of any rule for all parameters.  No machine decided.  No label upgraded.

    python3 k_reduction.py [macro steps to iterate = 3000]
"""
import sys

SPEC = "1RB0LD_1LC0RA_1RA1LB_1LA1LE_1RF0LC_---0RE"
D = 3


def parse(spec):
    T = []
    for blk in spec.split("_"):
        row = []
        for k in (0, 3):
            f = blk[k:k + 3]
            row.append(None if f[0] == "-" else (int(f[0]), 1 if f[1] == "R" else -1, ord(f[2]) - 65))
        T.append(row)
    return T


T = parse(SPEC)


def H(n):
    return 10 * 2 ** n - n - 9


def form(tape, lo, hi):
    """tape[lo..hi] == 0 0 (1 0)^a 1^b (lo = head cell) -> (a, b) or None"""
    s = [tape.get(i, 0) for i in range(lo, hi + 1)]
    if len(s) < 3 or s[0] or s[1]:
        return None
    i, a = 2, 0
    while i + 1 < len(s) and s[i] == 1 and s[i + 1] == 0:
        a += 1; i += 2
    b = 0
    while i < len(s) and s[i] == 1:
        b += 1; i += 1
    return (a, b) if i == len(s) and b else None


def run(a, b, cap=10 ** 8):
    """K from X(a, b) until the first return to the family (as a new left record in D) or halt"""
    tape, p = {}, 2
    for _ in range(a):
        tape[p] = 1; p += 2
    for _ in range(b):
        tape[p] = 1; p += 1
    lo, hi, pos, st = 0, p - 1, 0, D
    for t in range(1, cap):
        e = T[st][tape.get(pos, 0)]
        if e is None:
            return "HALT"
        w, d, st = e
        if w: tape[pos] = 1
        else: tape.pop(pos, None)
        pos += d
        hi = max(hi, pos)
        if pos < lo:
            lo = pos
            if st == D:
                f = form(tape, lo, hi)
                if f:
                    return f
    return "CAP"


def level(A):
    n = max(0, A.bit_length() - 6)
    while H(n + 1) <= A: n += 1
    while n and H(n) > A: n -= 1
    return n


def end1(A):
    """the [end-1] rule as a formula"""
    n = level(A)
    if A == H(n):
        return "HALT"
    a2 = H(n + 1) - 1 - A
    b2 = 4 * (A - H(n)) - 3
    if A == H(n + 1) - 1:
        a2, b2 = a2 + 2, b2 - 2
    return (a2, b2)


def macro(A):
    n = level(A)
    return None if A == H(n) else H(n) + 3 * (A - H(n)) + n + 3


if __name__ == "__main__":
    steps = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    bad = [(a, b) for a in range(0, 60, 7) for b in range(3, 80, 11) if run(a, b) != (a + 2, b - 2)]
    print(f"[micro]  X(a,b) -> X(a+2,b-2) on a in 0..56 step 7, b in 3..80 step 11: failures {len(bad)}")
    bad1 = [A for A in range(1, 301) if run(A, 1) != end1(A)]
    print(f"[end-1]  formula vs K, A = 1..300: failures {len(bad1)}")
    bad2 = [A for A in range(0, 301) if run(A, 2) != end1(A + 1)]
    print(f"[end-2]  X(A,2) == X(A+1,1), A = 0..300: failures {len(bad2)}")
    real = [(4, 613), (8, 1237), (19, 2473), (51, 4905), (146, 9645), (430, 18749)]
    A = sum(real[0]) - 1
    rep = []
    for a, b in real[1:]:
        A = macro(A)
        rep.append(A + 1 == a + b)
    print(f"[orbit]  map reproduces K's real left epochs: {sum(rep)}/{len(rep)}")
    A = sum(real[0]) - 1
    for m in range(1, steps + 1):
        A = macro(A)
        if A is None:
            print(f"[iterate] HALT at macro step {m}")
            break
    else:
        print(f"[iterate] no halt in {steps} macro steps (A has {len(str(A))} digits)")
    print("No machine decided. No label upgraded.")
