#!/usr/bin/env python3
"""agCC_units.py (agent CC): test the counter reading of machine 1RB0LE_1RC0LD_1RD1RA_1RE0RB_0LA0RF_1LE---
on agW_epochs R-record lines (reads C output only, no machine steps here).
Region X = cells left of the first (011111)^30 at a right-end record.  Reading: X = (x 1 1)^k, one bit x per
3 cells.  Prints, for records with the same |X|, the difference of the binary values (MSB left) of the bit
strings with the last two bits dropped."""
import sys, re, collections
recs = []
for line in open(sys.argv[1]):
    if '|' not in line: continue
    a, b = line.split('|', 1); b = re.sub('[A-F]', '', b.strip())
    k = b.find('011111' * 30)
    if k < 0: continue
    recs.append(b[:k])
first = int(sys.argv[2]) if len(sys.argv) > 2 else 0
shape_bad = 0; diffs = collections.Counter(); last = {}
for mid in recs[first:]:
    if len(mid) % 3 or any(mid[i + 1:i + 3] != '11' for i in range(0, len(mid), 3)): shape_bad += 1; continue
    bits = ''.join(mid[i] for i in range(0, len(mid), 3))
    L = len(bits)
    if L in last: diffs[int(bits[:-2], 2) - int(last[L][:-2], 2)] += 1
    last[L] = bits
print("records", len(recs) - first, "shape_bad", shape_bad, "diffs", dict(diffs.most_common(6)), "lengths", sorted(last))
