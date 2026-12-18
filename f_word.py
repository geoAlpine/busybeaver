#!/usr/bin/env python3
"""f_word.py (2026-12-18, bear): F = 1RB0LE_1RC0RF_0RD0RB_1RE0RC_1LA0LA_1RA--- as a rewriting of a SHORT word.

At each left epoch (state A, head on the blank, three blanks then the first 1, the last cell a 1) F's
tape is a gap word: the lengths of the 0-runs between consecutive 1s.  It splits as

      W  +  1^m        (W a short word over {1,3,5,...}, then m gaps of length 1 = "1 0 1 0 ...")

and m roughly doubles each epoch.  Measured (f_word.py --grid): for m large enough, the next epoch's
word W' depends on W and on m MOD 2 only, and m' = 2m + c(W).  So the long tail carries one bit, and
F's real content is the short word.  This instrument therefore iterates the WORD:

  * each epoch is a detached run of F from  W + 1^m0  with a small m0 of the right parity;
  * the same epoch is re-run from m0+2 and m0+4 and must give the same W' and m' shifted by 4 / 8
    (the m-independence that makes the shortcut faithful -- checked every epoch, not assumed);
  * the first epochs are also compared with F's real blank-tape orbit.

    python3 f_word.py [steps=200]           iterate and print the words (sweeps and word-only steps)
    python3 f_word.py --check-c              C core (f_epoch.c) vs the Python rule
    python3 f_word.py --grid                 the m-dependence grid

[OBSERVED] acceleration: the m-independence is checked at every epoch for three m, not proved.
No machine decided.  No label upgraded.
"""
import os, re, subprocess, sys

SPEC = "1RB0LE_1RC0RF_0RD0RB_1RE0RC_1LA0LA_1RA---"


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


_HERE = os.path.dirname(os.path.abspath(__file__))
_C = None


def run_c(gaps):
    """the same epoch as run_py, computed by f_epoch (C)"""
    global _C
    if _C is None:
        exe = os.path.join(_HERE, "f_epoch")
        if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(exe + ".c"):
            subprocess.run(["cc", "-O2", "-o", exe, exe + ".c"], check=True)
        _C = subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
    _C.stdin.write(" ".join(map(str, gaps)) + "\n"); _C.stdin.flush()
    r = _C.stdout.readline().split()
    if r[0] == "OK":
        return [int(x) for x in r[2:]], int(r[1])
    return r[0], (int(r[1]) if len(r) > 1 else None)


def run(gaps):
    return run_py(gaps) if os.environ.get("PURE_PY") else run_c(gaps)


def run_py(gaps, cap=10 ** 9):
    """F from (state A, head at 0, blanks at 0..2, a 1 at 3, then the gap word) to the next left epoch:
    the first new left record in state A with three leading blanks and a 1 in the last cell.
    -> (gap word, steps) or ("HALT", steps) / ("CAP", None)"""
    tape = bytearray(16 + 2 * (sum(gaps) + len(gaps)) * 8)
    off = len(tape) // 4
    p = off + 3; tape[p] = 1
    for g in gaps:
        p += g + 1; tape[p] = 1
    lo, hi, pos, st = off, p, off, 0
    for t in range(1, cap):
        e = T[st][tape[pos]]
        if e is None:
            return "HALT", t
        w, d, st = e
        tape[pos] = w; pos += d
        if pos >= len(tape) - 2 or pos < 2:              # grow the tape, keep coordinates
            ext = len(tape)
            tape = bytearray(ext) + tape + bytearray(ext)
            off += ext; lo += ext; hi += ext; pos += ext
        if pos > hi: hi = pos
        if pos < lo:
            lo = pos
            if st == 0 and tape[lo + 1] == 0 and tape[lo + 2] == 0 and tape[lo + 3] == 1 and tape[hi] == 1:
                ones = [i for i in range(lo, hi + 1) if tape[i]]
                return [ones[i + 1] - ones[i] - 1 for i in range(len(ones) - 1)], t
    return "CAP", None


def split(g):
    """gap word -> (P, m, S): m = the LONGEST run of 1-gaps (the leftmost if tied), P before it, S after"""
    best, bi, i = 0, len(g), 0
    while i < len(g):
        if g[i] == 1:
            j = i
            while j < len(g) and g[j] == 1: j += 1
            if j - i > best: best, bi = j - i, i
            i = j
        else:
            i += 1
    return g[:bi], best, g[bi + best:]


def show(W):
    s = "".join(str(x) if x < 10 else f"({x})" for x in W)
    return re.sub(r"1{6,}", lambda mm: f"[{len(mm.group())}]", s)


def epoch(P, S, parity):
    """one epoch of the word dynamics with the long run replaced by m0, m0+2, m0+4 (same parity):
    the outputs must agree outside the long run and the run must shift by 4/8 (a sweep, m' = 2m + c)
    or by 2/4 (a word-only step, m' = m + c).  Anything else is reported, never assumed."""
    m0 = sum(P) + len(P) + sum(S) + len(S) + 24
    if m0 % 2 != parity:
        m0 += 1
    outs = []
    for k in range(3):
        g, t = run(P + [1] * (m0 + 2 * k) + S)
        if isinstance(g, str):
            return g, None, None, None
        outs.append(split(g))
    (P1, m1, S1), (P2, m2, S2), (P3, m3, S3) = outs
    if P1 == P2 == P3 and S1 == S2 == S3:
        if m2 - m1 == 4 and m3 - m2 == 4:
            return P1, S1, "double", m1 - 2 * m0
        if m2 - m1 == 2 and m3 - m2 == 2:
            return P1, S1, "short", m1 - m0
    raise RuntimeError(f"m-dependence beyond parity at {show(P)} [m] {show(S)} parity={parity}: "
                       + "; ".join(f"{show(a)} [{b}] {show(c)}" for a, b, c in outs))


if __name__ == "__main__" and "--check-c" in sys.argv:
    import random
    rnd = random.Random(1); bad = 0
    words = [[1, 3, 1, 3, 1, 1, 5, 1, 1, 1, 3] + [1] * 48]
    words += [[rnd.choice([1, 1, 1, 3, 3, 5]) for _ in range(rnd.randint(3, 40))] + [1] * rnd.randint(5, 60) for _ in range(300)]
    for w in words:
        a, b = run_py(w), run_c(w)
        if a != b: bad += 1; print("mismatch", w, a, b)
    print(f"[check-c] C vs Python on {len(words)} words: mismatches {bad}")
    sys.exit(0)

if __name__ == "__main__" and "--grid" in sys.argv:
    for W in ([1, 3, 1, 1, 3], [1, 3, 1, 3, 1, 1, 3], [1, 3, 1, 1, 3, 3, 1, 1, 3]):
        print("W =", show(W))
        for m in range(8, 24):
            g, t = run(W + [1] * m)
            Wn, mn = split(g)
            print(f"   m={m:3}: W'={show(Wn)}  m'={mn}  (2m{mn - 2 * m:+d})")
    sys.exit(0)

if __name__ == "__main__":
    E = int(sys.argv[1]) if len(sys.argv) > 1 else 200
    # the real orbit's left epoch at t = 100173128:  13131133153311113 [44] 3 [12229]
    g0 = [1, 3, 1, 3, 1, 1, 3, 3, 1, 5, 3, 3, 1, 1, 1, 1, 3] + [1] * 44 + [3] + [1] * 12229
    P, m, S = split(g0)
    parity, nd = m % 2, 0
    gr, _ = run(g0)
    P1, m1, S1 = split(gr)
    print(f"[check] from the real epoch at t=100173128, one full epoch: {show(P1)} [{m1}] {show(S1)}"
          f"   real (t=399543213): 1311331135331113113 [66] 3 [24437]")
    for k in range(1, E + 1):
        r = epoch(P, S, parity)
        if isinstance(r[0], str):
            print(f"step {k}: {r[0]} from {show(P)} [m] {show(S)}")
            break
        P, S, kind, c = r
        parity = c % 2 if kind == "double" else (parity + c) % 2
        nd += kind == "double"
        if kind == "double":
            print(f"step {k:4d} doublings={nd:4d} c={c:+d} |P|={len(P):4d}  {show(P)[-150:]} [m] {show(S)}", flush=True)
    print("No machine decided. No label upgraded.")
