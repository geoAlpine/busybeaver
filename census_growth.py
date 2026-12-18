#!/usr/bin/env python3
"""census_growth.py (2026-12-18, bear): sort the 515 holdouts by HOW the tape grows (bbgrowth.c).

For each machine, from the width w(t) and the 1-count n(t) at t = N/4^k:
  aw = log4( w(N) / w(N/4) )      width exponent over the last factor 4 of time
  aw2 = the same one factor earlier  (stability of the exponent)
  an = the same for the number of 1s
Classes (coarse, by aw; thresholds stated, not tuned per machine):
  linear      aw > 0.85                         (translated / growing at constant speed)
  power       0.35 < aw <= 0.85                 (w ~ t^a; a = 1/2 is bouncer / counter-sweep growth)
  slow        0.05 < aw <= 0.35                 (sub-power, e.g. log-like counters, t^(1/3) ...)
  flat        aw <= 0.05                        (width stopped growing at this scale)
plus OVF (left the tape) and HALT (would be a bug: these are holdouts).

    python3 census_growth.py growth_515.txt [N]

[OBSERVED] measurement only.  No machine decided.  No label upgraded.
"""
import math, sys
from collections import Counter


def load(path):
    rows = []
    for line in open(path):
        p = line.split()
        spec, status, pts = p[0], p[1], [tuple(map(int, x.split(":"))) for x in p[2:]]
        rows.append((spec, status, pts))
    return rows


def exps(pts):
    def e(a, b, i):
        return math.log(b[i] / a[i], 4) if a[i] > 0 and b[i] > 0 else float("nan")
    if len(pts) < 3:
        return None
    return e(pts[-2], pts[-1], 1), e(pts[-3], pts[-2], 1), e(pts[-2], pts[-1], 2)


def cls(aw):
    return "linear" if aw > 0.85 else "power" if aw > 0.35 else "slow" if aw > 0.05 else "flat"


if __name__ == "__main__":
    rows = load(sys.argv[1])
    out, C = [], Counter()
    for spec, status, pts in rows:
        if status != "RUN":
            C[status] += 1; out.append((status, spec, None)); continue
        aw, aw2, an = exps(pts)
        c = cls(aw); C[c] += 1
        out.append((c, spec, (aw, aw2, an, pts[-1][1], pts[-1][2])))
    print(f"{len(rows)} machines, N = {rows[0][2][-1][0] if rows[0][2] else '?'} steps")
    for k, v in sorted(C.items(), key=lambda x: -x[1]):
        print(f"  {k:8} {v:4}")
    order = {"flat": 0, "slow": 1, "power": 2, "linear": 3}
    with open("census_growth_rows.tsv", "w") as f:
        f.write("# class\taw\taw_prev\tan\twidth\tones\tspec\n")
        for c, spec, d in sorted(out, key=lambda r: (order.get(r[0], 9), r[2][0] if r[2] else 0)):
            if d:
                f.write(f"{c}\t{d[0]:.3f}\t{d[1]:.3f}\t{d[2]:.3f}\t{d[3]}\t{d[4]}\t{spec}\n")
            else:
                f.write(f"{c}\t\t\t\t\t\t{spec}\n")
    print("rows -> census_growth_rows.tsv")
    print("No machine decided. No label upgraded.")
