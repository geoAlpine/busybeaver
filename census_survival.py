#!/usr/bin/env python3
"""SURVIVAL census (2026-12-18, bear): which kinds of 1104-residual machine did the community remove
by the 2026-11-29 list (515), and which kinds are left?

The list went 1104 -> 515 while the project was paused (LANDSCAPE_2026-12-18.md).  This re-runs the
SAME epoch-width-ratio measurement as residual_census.py (its `ratio` and `label`, unchanged) on every
one of the 1104, records the label PER MACHINE, and cross-tabulates it with survival
(canonical form still in the newer list, via bb6_holdouts.canonical = min(TNF, TNF(mirror))).

    python3 census_survival.py [steps=5000000] [newer list=_bbdata/BB6_holdouts_515.txt]

    DEEP_KEPT=30000000 python3 census_survival.py   # second pass: only the newer list, longer runs

Simulation: bbsim.c via bbsim.py (PURE_PY=1 for the original Python loop). SPAN=… widens the tape.

Writes census_survival_rows.tsv (label, ratio, kept?, spec) so later instruments need not re-simulate.
[OBSERVED]: the ratio is a simulation proxy (residual_census.py left 673/1104 UNRESOLVED at 5e6);
survival is a fact about the community's list, not a proof about any machine.

No machine decided. No label upgraded.
"""
import os, sys, collections
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import residual_census as RC          # ratio(), label()  -- the measurement, unchanged
import bb6_holdouts as BH             # canonical()

N = int(sys.argv[1]) if len(sys.argv) > 1 else 5_000_000
NEWER = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "_bbdata", "BB6_holdouts_515.txt")
SPAN = int(os.environ.get("SPAN", 1 << 18))   # tape half-width; OVF when the head leaves it


def load(path):
    return [l.split()[-1] for l in open(path) if l.strip()]


def one(spec):
    st, r, _ = RC.ratio(spec, N, SPAN)
    return spec, (RC.label(r) if st == "OK" else st), (round(r, 4) if r else None)


def measure(specs):
    """[(spec, label, ratio)] -- the C simulator (bbsim, checked equal to ratio() on all 1104 at 5e6)
    unless PURE_PY=1"""
    if os.environ.get("PURE_PY"):
        with Pool(int(os.environ.get("JOBS", os.cpu_count() or 1))) as pool:
            return list(pool.imap(one, specs, chunksize=2))
    import bbsim
    return [(s, (RC.label(r) if st == "OK" else st), (round(r, 4) if r else None))
            for s, (st, r, _b) in zip(specs, bbsim.ratios(specs, N, SPAN))]


def group(lab):
    """coarse kind of an epoch ratio label"""
    if lab in ("UNRESOLVED", "HALT", "OVF"):
        return lab
    if "/" in lab:
        p, q = map(int, lab.split("/"))
        if p % q == 0 and (p // q) & (p // q - 1) == 0:
            return "power of 2 (carry-transparent shape)"
        return "odd-prime ratio (Mahler shape)"
    return "irregular ratio"


def deep_kept(n_deep):
    """second pass: re-measure only the machines still on the newer list, at n_deep steps"""
    global N
    N = n_deep
    kept = load(NEWER)
    res = measure(kept)
    out = os.path.join(HERE, f"census_survival_kept_{n_deep}.tsv")
    with open(out, "w") as fh:
        fh.write(f"# steps={n_deep} list={os.path.basename(NEWER)}\n# label\tratio\tspec\n")
        for spec, lab, r in res:
            fh.write(f"{lab}\t{r if r is not None else ''}\t{spec}\n")
    g = collections.Counter(group(lab) for _, lab, _ in res)
    print(f"=== {os.path.basename(NEWER)} at {n_deep} steps ({len(res)} machines) ===")
    for k, v in g.most_common():
        print(f"  {k:40} {v:5d}")
    print("  labels:", dict(collections.Counter(lab for _, lab, _ in res).most_common(15)))
    print("\nNo machine decided. No label upgraded.")


if __name__ == "__main__" and os.environ.get("DEEP_KEPT"):
    deep_kept(int(os.environ["DEEP_KEPT"]))
elif __name__ == "__main__":
    old = load(os.path.join(HERE, "_bbdata", "bb6_holdouts_1104.txt"))
    newer = {BH.canonical(m) for m in load(NEWER)}
    rows = [(lab, r, BH.canonical(spec) in newer, spec) for spec, lab, r in measure(old)]
    with open(os.path.join(HERE, "census_survival_rows.tsv"), "w") as fh:
        fh.write(f"# steps={N} newer={os.path.basename(NEWER)}\n# label\tratio\tkept\tspec\n")
        for lab, r, kept, spec in rows:
            fh.write(f"{lab}\t{r if r is not None else ''}\t{int(kept)}\t{spec}\n")
    kept_n = sum(k for _, _, k, _ in rows)
    print(f"\n=== SURVIVAL CENSUS: 1104 -> {os.path.basename(NEWER)} ({kept_n} kept, {len(rows) - kept_n} removed), {N} steps ===")
    g = collections.defaultdict(lambda: [0, 0])
    for lab, _, kept, _ in rows:
        g[group(lab)][0 if kept else 1] += 1
    print(f"  {'kind':40} {'kept':>6} {'removed':>8} {'kept %':>7}")
    for k, (a, b) in sorted(g.items(), key=lambda kv: -sum(kv[1])):
        print(f"  {k:40} {a:6d} {b:8d} {100 * a / (a + b):6.1f}%")
    lab_c = collections.defaultdict(lambda: [0, 0])
    for lab, _, kept, _ in rows:
        lab_c[lab][0 if kept else 1] += 1
    print("\n  most common labels (kept / removed):")
    for lab, (a, b) in sorted(lab_c.items(), key=lambda kv: -sum(kv[1]))[:20]:
        print(f"    {lab:>12} : {a:4d} / {b:4d}")
    print("\nNo machine decided. No label upgraded.")
