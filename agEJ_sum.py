#!/usr/bin/env python3
"""agEJ_sum.py (agent EJ, 2026-12-31): summarizer of agEJ_rules MODE 2 output (no machine loop here).

Reads lines
  R <root> n=<n> next=<n'> | EV <rule> <params>;EV ...;
  P <root> n=<n> skips=.. maxbits=..
  END ...   or   X <reason>
and prints: episode counts, D'1 statistics (r = blocks s of the D1EP rule, cascade length = number of RB rules in the
same root call, n drop), the largest values, and whether X occurred.
usage: python3 agEJ_sum.py FILE
"""
import sys, re, collections

def main(fn):
    calls = 0; kinds = collections.Counter(); d1 = []; last = None; xline = None; endline = None
    for line in open(fn):
        if line.startswith('R '):
            m = re.match(r'R (\d+) n=(-?\d+) next=(-?\d+) \| (.*)', line)
            root, n, nn, evs = int(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4)
            evl = [e.strip() for e in evs.split(';') if e.strip()]
            names = [e.split()[1] for e in evl]
            kinds[tuple(sorted(set(x for x in names if x in ('EXT', 'CUT', 'D1'))))] += 1
            for i, e in enumerate(evl):
                if e.startswith('EV D1'):
                    s = int(re.search(r's=(\d+)', e).group(1)); face = int(re.search(r'face=(\d+)', e).group(1))
                    casc = 0
                    for e2 in evl[i + 1:]:
                        if e2.startswith('EV RB'): casc += 1
                        else: break
                    d1.append((root, n, s, face, casc, n + 3 - nn))
            last = (root, n)
        elif line.startswith('P '):
            last = line.split()[1:3]
        elif line.startswith('X'):
            xline = line.strip()
        elif line.startswith('END'):
            endline = line.strip()
    print('call kinds (calls with episodes):', dict(kinds))
    print("D'1 events:", len(d1))
    if d1:
        print('  max r (blocks):', max(x[2] for x in d1), ' max cascade length:', max(x[4] for x in d1),
              ' max n drop:', max(x[5] for x in d1))
        print('  faces:', dict(collections.Counter(x[3] for x in d1)))
        print('  cascade lengths:', dict(sorted(collections.Counter(x[4] for x in d1).items())))
        print('  last 5:', d1[-5:])
        # r against the root index: slope
        if len(d1) > 10:
            a, b = d1[len(d1) // 2], d1[-1]
            print('  r growth per root call (second half): %.4f' % ((b[2] - a[2]) / max(1, b[0] - a[0])))
            print('  root calls per D1 (second half): %.2f' % ((b[0] - a[0]) / max(1, len(d1) - len(d1) // 2 - 1)))
    print('X:', xline if xline else 'none')
    print(endline)

if __name__ == '__main__':
    main(sys.argv[1])
