#!/usr/bin/env python3
"""agBB_gensides.py (agent BB, 2026-12-19): write side automata for cert_search2 FILE mode (T3 machines #3-#5).

R side (read from the far right end toward the head): a "2-bit chunk parser" anchored at the first 1 from the far
end, over the chunk language (00 | 10 | 01 10)* (observed on the T3 map: the deep right word never has an aligned
11 chunk and 01 is always followed by 10), with at most S greedy re-alignments (skip one bit on a bad chunk), times
the last W bits.
L side (read from the far left end toward the head): the last K runs (length of 0-runs exact up to C0 else OMEGA,
of 1-runs exact up to C1 else OMEGA with parity), optionally times a flag.
This only proposes automata; soundness is checked by cert_search2's product closure and then cert_check.
usage: agBB_gensides.py W S K C0 C1 OUTDIR
"""
import sys
W, S, K, C0, C1 = map(int, sys.argv[1:6]); out = sys.argv[6]

def write(fn, states, delta):
    with open(fn + '.names', 'w') as g:
        for q, st in enumerate(states): g.write(f"{q} {st}\n")
    with open(fn, 'w') as f:
        f.write(f"{len(states)}\n")
        for q in range(len(states)):
            f.write(f"{delta[q][0]} {delta[q][1]}\n")

def build(start, step):
    idx = {start: 0}; states = [start]; delta = []
    i = 0
    while i < len(states):
        s = states[i]; row = []
        for x in (0, 1):
            t = step(s, x)
            if t not in idx:
                idx[t] = len(states); states.append(t)
            row.append(idx[t])
        delta.append(row); i += 1
    assert delta[0][0] == 0, "start must loop on 0"
    return states, delta

# ---- R side ----
VALID = {('A', (0, 0)): 'A', ('A', (1, 0)): 'A', ('A', (0, 1)): 'B', ('B', (1, 0)): 'A'}
def rstep(s, x):
    ph, first, sw, win = s
    win2 = (win + (x,))[-W:] if W else ()
    if ph == 'S':
        if x == 0: return s
        return ('A', 1, 0, win2)          # anchored: first bit of the first chunk is this 1
    if ph == 'X':
        return ('X', None, sw, win2)
    if first is None:                     # at a chunk boundary in state ph
        return (ph, x, sw, win2)
    nxt = VALID.get((ph, (first, x)))
    if nxt is not None:
        return (nxt, None, sw, win2)
    if sw >= S:
        return ('X', None, sw, win2)
    return ('A', x, sw + 1, win2)         # skip the bit `first`, start a new chunk with x
rstart = ('S', None, 0, (0,) * W)
rs, rd = build(rstart, rstep)
write(f"{out}/R.dfa", rs, rd)

# ---- L side: last K runs ----
def cap(sym, n):
    if sym == 0: return n if n <= C0 else 'w'
    return n if n <= C1 else ('w', n % 2)
def inc(sym, l):
    if sym == 0: return l + 1 if l != 'w' and l + 1 <= C0 else 'w'
    if isinstance(l, tuple): return ('w', 1 - l[1])
    return l + 1 if l + 1 <= C1 else ('w', (l + 1) % 2)
LSINK = len(sys.argv) > 7 and sys.argv[7] == 'sink'
def lstep(s, x):
    # sink option: a completed 1-run of even length >= 4, or an inner 0-run of length >= 3, sends L to 'X'
    if s == 'X': return 'X'
    runs = list(s)
    if LSINK and runs[-1][0] != x and len(runs) > 1:
        sym, l = runs[-1]
        if sym == 1:
            ev = (l % 2 == 0) if isinstance(l, int) else (l[1] == 0)
            big = (not isinstance(l, int)) or l >= 4
            if ev and big: return 'X'
        elif l == 'w' or l >= 3:
            return 'X'
    if runs[-1][0] == x:
        runs[-1] = (x, inc(x, runs[-1][1]))
    else:
        runs.append((x, 1 if (x == 0 and C0 >= 1) or (x == 1 and C1 >= 1) else cap(x, 1)))
        runs = runs[-K:]
    return tuple(runs)
lstart = ((0, 'w'),)
ls, ld = build(lstart, lstep)
write(f"{out}/L.dfa", ls, ld)
print(f"R states {len(rs)}  L states {len(ls)}")
