#!/usr/bin/env python3
"""fk_epochs.py (2026-12-18, bear): look at F and K -- the two x2-shaped machines still open in the
515 (CENSUS_515_2026-12-18.md §2) -- next to x2, at the start of each epoch.

An epoch starts at a width record whose gap from the previous record on that side exceeds 0.25 x its
time (the same rule residual_census.ratio() uses).  At each epoch start this prints the step, the
side, the width, the state and the tape as run-length blocks (head cell marked with [ ]), so the
milestone form can be read by eye before anything is asserted.

    python3 fk_epochs.py [steps=30000000] [name ...]      names: x2 F K

[OBSERVED] only.  No machine decided.  No label upgraded.
"""
import sys

MACHINES = {
    "x2": "1RB0RE_1RC---_0LD1LE_0RE1LD_1RF0LC_0RA1RE",
    "F":  "1RB0LE_1RC0RF_0RD0RB_1RE0RC_1LA0LA_1RA---",
    "K":  "1RB0LD_1LC0RA_1RA1LB_1LA1LE_1RF0LC_---0RE",
}


def parse(spec):
    T = []
    for blk in spec.split("_"):
        row = []
        for k in (0, 3):
            f = blk[k:k + 3]
            row.append(None if f[0] == "-" else (int(f[0]), 1 if f[1] == "R" else -1, ord(f[2]) - 65))
        T.append(row)
    return T


def rle(tape, lo, hi, pos):
    """'1^a 0^b ...' over [lo, hi], head position marked"""
    out, i = [], lo
    while i <= hi:
        b = tape[i]; j = i
        while j + 1 <= hi and tape[j + 1] == b and not (i <= pos <= j + 1 and (j + 1 == pos or i == pos)):
            j += 1
        seg = f"{b}^{j - i + 1}" if j > i else f"{b}"
        if i <= pos <= j:
            seg = f"[{seg}@{pos - i}]"
        out.append(seg)
        i = j + 1
    return " ".join(out)


def epochs(spec, N, span=1 << 20, show=12):
    T = parse(spec)
    tape = bytearray(2 * span); pos = span; st = 0; mx = mn = 0
    last = {"L": None, "R": None}
    rows = []
    for t in range(1, N + 1):
        e = T[st][tape[pos]]
        if e is None:
            rows.append((t, "HALT", 0, st, ""))
            break
        w, d, st = e
        tape[pos] = w; pos += d; r = pos - span
        for side, new in (("R", r > mx), ("L", r < mn)):
            if not new:
                continue
            if side == "R": mx = r
            else: mn = r
            prev = last[side]
            if prev is None or t - prev > 0.25 * prev:
                rows.append((t, side, mx - mn, st, rle(tape, span + mn, span + mx, pos)))
            last[side] = t
    return rows


if __name__ == "__main__":
    N = int(sys.argv[1]) if len(sys.argv) > 1 and sys.argv[1].isdigit() else 30_000_000
    names = [a for a in sys.argv[1:] if a in MACHINES] or list(MACHINES)
    for nm in names:
        rows = epochs(MACHINES[nm], N)
        print(f"=== {nm}  {MACHINES[nm]}  ({len(rows)} epoch starts in {N} steps)")
        prev = None
        for t, side, w, st, tp in rows[-12:]:
            ratio = f"w/prev={w / prev:.4f}" if prev else ""
            print(f"  t={t:>10} {side} width={w:>6} st={'ABCDEF'[st] if side != 'HALT' else '-'} {ratio}")
            print(f"      {tp[:400]}{' …' if len(tp) > 400 else ''}")
            prev = w
    print("\nNo machine decided. No label upgraded.")
