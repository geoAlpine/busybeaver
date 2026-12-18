#!/usr/bin/env python3
"""screen_classify.py (2026-12-18, bear, agent 3): coarse growth law of slow-growing holdouts from the
width-record times written by screen_rec.c (aggregation only; no stepping here).

For a machine whose width grows ~ log t, the time of the w-th record grows like lam^w.  From the last
records we fit, per side (L / R separately, since a counter usually grows on one side):
    lam = (T_last / T_first) ** (1 / (w_last - w_first))       over the last records of that side
and the spread of the one-record ratios.  Coarse classes:
    pow2   : lam within 2% of 2 and the record ratios cluster at a power of 2 (binary counter / x2 type)
    pow4   : lam near 4 (or near 2 with ratios near 4 every other record)
    rat32  : lam near 3/2 (Mahler type; hard)
    other  : anything else (printed with lam)
    python3 screen_classify.py screen_rec_out.txt
[OBSERVED] measurement only.  No machine decided.
"""
import math, sys
from collections import Counter


def fit(recs):
    if len(recs) < 6:
        return None
    (w0, t0), (w1, t1) = recs[0], recs[-1]
    if w1 == w0 or t0 <= 0:
        return None
    lam = (t1 / t0) ** (1 / (w1 - w0))
    rs = [recs[i + 1][1] / recs[i][1] for i in range(len(recs) - 1)]
    return lam, rs


def cls(lam):
    for name, x in (("pow2", 2.0), ("pow4", 4.0), ("rat32", 1.5), ("rat43", 4 / 3), ("sqrt2", 2 ** 0.5),
                    ("rat54", 1.25), ("rat3", 3.0), ("rat52", 2.5)):
        if abs(lam / x - 1) < 0.02:
            return name
    return "other"


def events(recs, tol=1.02):
    """merge records that follow within a factor tol in time into one event: [(width, time)]"""
    ev = []
    for w, t in recs:
        if ev and t <= ev[-1][1] * tol:
            ev[-1] = (w, ev[-1][1])
        else:
            ev.append((w, t))
    return ev


def judge(ev):
    """class from the last event-time ratios"""
    rs = [ev[i + 1][1] / ev[i][1] for i in range(len(ev) - 1)][-8:]
    if len(rs) < 4:
        return "few-events", rs, None
    gm = math.exp(sum(math.log(x) for x in rs[-4:]) / 4)
    if all(abs(x / 2 - 1) < 0.02 for x in rs[-4:]):
        return "pow2", rs, gm
    if all(rs[i] <= rs[i + 1] + 1e-9 for i in range(len(rs) - 1)) and 1.8 < rs[-1] < 2.0:
        return "pow2-slow", rs, gm               # ratios rising toward 2 (binary counter + sweep overhead)
    if abs(gm / 2 - 1) < 0.03:
        return "pow2-mix", rs, gm
    for name, x in (("rat32", 1.5), ("rat43", 4 / 3), ("rat3", 3.0), ("rat4", 4.0), ("rat52", 2.5), ("rat54", 1.25)):
        if abs(gm / x - 1) < 0.02:
            return name, rs, gm
    return "other", rs, gm


if __name__ == "__main__":
    from collections import Counter
    C = Counter()
    for line in open(sys.argv[1]):
        p = line.split()
        spec, status, recs = p[0], p[1], [x.split(":") for x in p[2:]]
        best = None
        for side in "LR":
            ev = events([(int(w), int(t)) for w, t, s in recs if s == side])
            if best is None or len(ev) > len(best[1]):
                best = (side, ev)
        side, ev = best
        c, rs, gm = judge(ev)
        C[c] += 1
        dw = [ev[i + 1][0] - ev[i][0] for i in range(len(ev) - 1)][-6:]
        print(f"{c:10} {status:4} {side} gm={gm and round(gm, 3)}  {spec}  ratios: {' '.join(f'{x:.2f}' for x in rs[-6:])}  dw: {dw}")
    print(C)
    print("No machine decided.")
