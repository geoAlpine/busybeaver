#!/usr/bin/env python3
"""agEZ_sum.py (agent EZ, 2026-12-31): parse agEZ_route output files (CEN lines and EZSUM/EWSUM lines) and
print the tables of AGEZ.  No machine loop: it only adds up counters printed by the C program.
usage: python3 agEZ_sum.py file1.txt [file2.txt ...]"""
import re, sys
from collections import defaultdict

tot = defaultdict(int)
sums = []
for fn in sys.argv[1:]:
    for line in open(fn, errors='replace'):
        m = re.match(r'CEN n=(\d+) (.*)$', line.rstrip('\n'))
        if m:
            tot[m.group(2)] += int(m.group(1))
        elif line.startswith(('EZSUM', 'EWSUM', 'EZXPRE')):
            sums.append((fn, line.strip()))

for fn, s in sums:
    print(fn.split('/')[-1], s)

def table(prefix, keyre, title):
    rows = defaultdict(int)
    for k, n in tot.items():
        if k.startswith(prefix):
            m = re.search(keyre, k)
            rows[m.groups() if m else ('?',)] += n
    print('\n## ' + title)
    for r, n in sorted(rows.items(), key=lambda x: (str(x[0]))):
        print('  ', ' '.join(map(str, r)), n)

table('ZEP ', r'f=(\S+) route=(\S) anom=(\d) epRA=(-?\d+)', 'reads by face class, route, anomalous ancestors, window RAs in the episode before the read (-1 = outside an episode)')
table('ZRX ', r'f%3=(\d) route=(\S) rule=(\S+) allRAbefore=(\d) windowRAbefore=(\d)', 'reads: non-EXT RAs during the read run\'s own life (all / inside windows)')
table('ZTRIAL ', r'f%3=(\d) trialWindowRA=(\S+)', 'anomalous reads by the number of window RAs in the whole trial so far')
table('ZD ', r'c%3=(\d) frame (\S+)->', 'chain stops on the frame of a run != 0 (mod 3): run residue, frame before')
table('XPRE ', r'XPRE (\S+) b=(\S+)', 'X2 precondition of Lemma Z-X (R = 1 0 1 0^b ..., b >= 3) at II-events')
table('RFRONT ', r'RFRONT (\S+) a=(\S+) b=([3-9]|B\d|\$)', 'II-events with R = 1^a 0^b ..., b >= 3 (only these rows)')
table('RFACT ', r'RFACT (\S+) a=\S+ c=(\d) b=', 'factors 0^a 1^c 0^b (b >= 3 finite) in R: scan kind, c')
table('ZF4 ', r'below=(\S+) kind=(\d)', 'face-4 reads: run below the frame (length class) and its kind (1 = birth)')
