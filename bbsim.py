#!/usr/bin/env python3
"""bbsim.py -- residual_census.ratio() with the simulation done by bbsim.c (2026-12-18, bear).

    import bbsim
    results = bbsim.ratios(specs, N, span)      # [(status, r, best)] in the order of specs,
                                                # the same tuples residual_census.ratio() returns

The C program only simulates and prints the width records ratio() can select; the selection, the
ratio and its spread are computed HERE with the same code as residual_census.ratio().  The C side is
built on first use (gcc -O2) and run in JOBS parallel processes.

Checked against the pure-Python ratio() on all 1104 machines at 5e6 steps: `python3 bbsim.py --check`.
No machine decided. No label upgraded.
"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "bbsim.c")
BIN = os.path.join(HERE, "_build", "bbsim")


def build():
    if not os.path.exists(BIN) or os.path.getmtime(BIN) < os.path.getmtime(SRC):
        os.makedirs(os.path.dirname(BIN), exist_ok=True)
        subprocess.run(["gcc", "-O2", "-o", BIN, SRC], check=True)
    return BIN


def _from_line(line):
    head, lpart, rpart = line.split(" | ")
    spec, status, nL, nR = head.split()
    if status == "HALT":
        return spec, ("HALT", None, None)
    if status == "OVF":
        return spec, ("OVF", None, None)
    if status == "BAD":
        raise ValueError(f"bbsim could not parse {spec}")
    sides = {}
    for part, n in ((lpart, int(nL)), (rpart, int(nR))):
        toks = part.split()[1:]
        sides[part.split()[0]] = ([tuple(map(int, x.split(":"))) for x in toks], n)
    best = None
    for side in ("L", "R"):                       # same order as ratio()
        recs, n = sides[side]
        if n < 4:
            continue
        for f, bit in ((0.25, 1), (1.0, 2)):
            ws = [w for (_i, _t, w, fl) in recs if fl & bit][-5:]
            if len(ws) < 4:
                continue
            rs = [ws[i + 1] / ws[i] for i in range(len(ws) - 1) if ws[i]]
            if len(rs) < 3:
                continue
            m = sum(rs[-3:]) / 3
            spread = max(rs[-3:]) - min(rs[-3:])
            if spread < 0.06 * m and (best is None or spread < best[1]):
                best = (m, spread, side, f, ws)
    if best is None:
        return spec, ("UNRESOLVED", None, None)
    return spec, ("OK", best[0], best)


def _run_chunk(args):
    specs, N, span = args
    p = subprocess.run([build(), str(N), str(span)], input="\n".join(specs) + "\n",
                       capture_output=True, text=True, check=True)
    return [_from_line(l) for l in p.stdout.splitlines() if l.strip()]


def ratios(specs, N, span, jobs=None):
    build()
    jobs = jobs or int(os.environ.get("JOBS", os.cpu_count() or 1))
    k = max(1, (len(specs) + 4 * jobs - 1) // (4 * jobs))
    chunks = [(specs[i:i + k], N, span) for i in range(0, len(specs), k)]
    out = {}
    with ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(_run_chunk, chunks):
            for spec, r in res:
                out[spec] = r
    return [out[s] for s in specs]


if __name__ == "__main__" and "--check" in sys.argv:
    # every machine: C + this analysis == pure-Python residual_census.ratio()
    import time
    sys.path.insert(0, HERE)
    import residual_census as RC
    N = int(os.environ.get("CHECK_N", 5_000_000)); span = 1 << 18
    specs = [l.split()[-1] for l in open(os.path.join(HERE, "_bbdata", "bb6_holdouts_1104.txt")) if l.strip()]
    t0 = time.time(); fast = ratios(specs, N, span); tc = time.time() - t0
    rows = {}
    tsv = os.path.join(HERE, "census_survival_rows.tsv")
    if N == 5_000_000 and os.path.exists(tsv):     # the pure-Python run already on disk
        for l in open(tsv):
            if l.startswith("#"):
                continue
            lab, r, _kept, spec = l.rstrip("\n").split("\t")
            rows[spec] = (lab, r)
    bad = 0
    for spec, (st, r, _b) in zip(specs, fast):
        lab = RC.label(r) if st == "OK" else st
        rr = str(round(r, 4)) if r else ""
        if spec in rows:
            if rows[spec] != (lab, rr):
                bad += 1
                print("MISMATCH", spec, rows[spec], (lab, rr))
        else:
            py = RC.ratio(spec, N, span)
            if (py[0], py[1]) != (st, r):
                bad += 1
                print("MISMATCH", spec, py[:2], (st, r))
    print(f"checked {len(specs)} machines at {N} steps: mismatches {bad}  (C: {tc:.1f}s)")
    sys.exit(1 if bad else 0)
