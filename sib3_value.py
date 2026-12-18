#!/usr/bin/env python3
"""sib3_value.py (2026-12-18, bear): S3 = 1RB0LA_1RC---_0LD1RD_0RB0RE_0RF0LD_1LF0LA, its low window read as a number
(copied from tcounter_value.py for M1).  The stepping is done by sib3_inc (C); this script only builds words and compares.
S3 words are written WITHOUT the closing "1" gap; the word has a single leading marker digit m before the pairs.

Window word w = (pairs) b 2 :  pairs read from the right, each a base-4 digit
        23 -> 0, 22 -> 1, 33 -> 2, 32 -> 3, 43 -> 4 (a carry not yet passed on)
    b = '3' -> 0, '2' -> -1,     V(w) = c(b) + sum_i 2 * 4^i * f(pair_i)

    python3 tcounter_value.py orbit [N]     follow the real window N increments, V must rise by exactly 1 each
    python3 tcounter_value.py all [P] [TOP]     every word with 1..P pairs (pairs from the 5 above, at most two 43),
                                            TOP = allowed top pairs (default all), b in {3,2}: one increment must give V+1 (INC) or end in CARRY
[OBSERVED] finite checks only.  No machine decided.  No label upgraded.
"""
import itertools, os, subprocess, sys

MARK = "3"
F = {"23": 0, "22": 1, "33": 2, "32": 3, "43": 4}
HERE = os.path.dirname(os.path.abspath(__file__))
P = subprocess.Popen([os.path.join(HERE, "_build", "sib3_inc")], stdin=subprocess.PIPE,
                     stdout=subprocess.PIPE, text=True, bufsize=1)


def val(w):
    if len(w) < 3 or w[-1] != "2" or (len(w) - 3) % 2 or w[0] != MARK:
        return None
    w = w[1:]
    v, mul, body = {"3": 0, "2": -1}.get(w[-2]), 2, w[:-2]
    if v is None:
        return None
    for i in range(len(body), 0, -2):
        x = F.get(body[i - 2:i])
        if x is None:
            return None
        v += x * mul; mul *= 4
    return v


def inc(w):
    P.stdin.write(w + "\n"); P.stdin.flush()
    r = P.stdout.readline().split()
    if r[1] != "INC":
        return r[1], None
    o = r[3]
    return "INC", (o[1:-1] if o[0] == "0" and o[-1] == "1" and "0" not in o[1:-1] else "?" + o)


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "orbit"
    if mode == "orbit":
        N = int(sys.argv[2]) if len(sys.argv) > 2 else 20000
        w = "3222323323333232333222333322332"    # S3's real window at t = 30000166
        v, bad = val(w), 0
        for i in range(N):
            st, w2 = inc(w)
            v2 = val(w2) if st == "INC" else None
            if v2 is None or v2 != v + 1:
                bad += 1; print("break", i, w, st, w2); break
            w, v = w2, v2
        print(f"[orbit] {N} increments from the real window: V rose by exactly 1 each time: {bad == 0}")
    else:
        Pmax = int(sys.argv[2]) if len(sys.argv) > 2 else 5
        TOP = sys.argv[3].split(",") if len(sys.argv) > 3 else list(F)
        n = ok = carry = other = 0
        for k in range(1, Pmax + 1):
            for ps in itertools.product(F, repeat=k):
                if sum(p == "43" for p in ps) > 2 or ps[0] not in TOP:
                    continue
                for b in "32":
                    w = MARK + "".join(ps) + b + "2"; n += 1
                    st, w2 = inc(w)
                    if st == "INC" and val(w2) == val(w) + 1: ok += 1
                    elif st == "CARRY": carry += 1
                    else:
                        other += 1
                        if other <= 12: print("  other:", w, st, w2, val(w))
        print(f"[all] words {n}: INC with V+1 {ok}, CARRY {carry}, other {other}")
    print("No machine decided. No label upgraded.")
