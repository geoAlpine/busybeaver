#!/usr/bin/env python3
"""sib2_countout.py (2026-12-18, bear): S2, every carry-free word with top pair 33/32 (k = 1..K pairs), b in {3,2},
counted (by sib2_inc, C) until CARRY; V must rise by exactly 1 each step.  Prints V at the carry-out minus 2(4^k - 1).
[OBSERVED] finite check.  No machine decided.
    python3 sib2_countout.py [K=5]"""
import itertools, sys
K = int(sys.argv[1]) if len(sys.argv) > 1 else 5
sys.argv = ["x"]
exec(open(__file__.replace("sib2_countout.py", "sib2_value.py")).read().split('if __name__ == "__main__":')[0])
bad, out = 0, {}
for k in range(1, K + 1):
    Vtop, seen = 2 * (4 ** k - 1), set()
    for ps in itertools.product(["23", "22", "33", "32"], repeat=k):
        if ps[0] not in ("33", "32"):
            continue
        for b in "32":
            w = "".join(ps) + b + "2"; v = val(w)
            while True:
                st, w2 = inc(w)
                if st == "CARRY":
                    seen.add(v - Vtop); break
                v2 = val(w2)
                if st != "INC" or v2 != v + 1:
                    bad += 1; print("BAD", k, w, st, w2); break
                w, v = w2, v2
    out[k] = sorted(seen)
print("bad", bad)
for k, s in out.items():
    print(f"pairs {k}: V at the carry-out minus 2(4^k-1): {s}")
print("No machine decided.")
