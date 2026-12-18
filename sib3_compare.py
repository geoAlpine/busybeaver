#!/usr/bin/env python3
"""sib3_compare.py (2026-12-18, bear): M1 vs S3 on the same counter words (stepping in C: tcounter_inc, sib3_inc).
M1 word = pairs b 2 ;  S3 word = 3 pairs b 2 (leading marker digit).  For every word with 1..P pairs whose top pair is
33/32/43 (at most two 43), b in {3,2}: compare M1's outcome (INC with V+1 / CARRY) with S3's (INC with V+1 / other),
and for INC compare the new words (S3's must be 3 + M1's).     python3 sib3_compare.py [P=6]
[OBSERVED] finite check.  No machine decided."""
import itertools, os, subprocess, sys
from collections import Counter
H = os.path.dirname(os.path.abspath(__file__))
def proc(name):
    return subprocess.Popen([os.path.join(H, "_build", name)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
A, B = proc("tcounter_inc"), proc("sib3_inc")
def ask(P, w):
    P.stdin.write(w + "\n"); P.stdin.flush(); r = P.stdout.readline().split()
    return r[1], (r[3] if r[1] == "INC" else None), int(r[2])
F = ["23", "22", "33", "32", "43"]
Pm = int(sys.argv[1]) if len(sys.argv) > 1 else 6
C = Counter(); ex = []
for k in range(1, Pm + 1):
    for ps in itertools.product(F, repeat=k):
        if sum(p == "43" for p in ps) > 2 or ps[0] not in ("33", "32", "43"):
            continue
        for b in "32":
            body = "".join(ps) + b + "2"
            sa, oa, ta = ask(A, body); sb, ob, tb = ask(B, "3" + body)
            a_ok = sa == "INC" and oa[0] == "0" and oa[-1] == "0" and "0" not in oa[1:-1]
            b_ok = sb == "INC" and ob[0] == "0" and ob[-1] == "1" and "0" not in ob[1:-1]
            if a_ok and b_ok:
                same = ob[1:-1] == "3" + oa[1:-1]
                C[("INC", "INC", "same word" if same else "DIFFERENT word", "same steps" if ta == tb else "steps differ")] += 1
                if not same and len(ex) < 5: ex.append((body, oa, ob))
            else:
                C[("M1 " + ("INC" if a_ok else sa), "S3 " + ("INC" if b_ok else "other:" + (ob[:6] if ob else sb)))] += 1
for k, v in sorted(C.items(), key=lambda x: -x[1]): print(v, k)
print(ex)
print("No machine decided. No label upgraded.")
