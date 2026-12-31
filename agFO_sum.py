#!/usr/bin/env python3
"""agFO_sum.py -- summarize the output of agFO_fast (MODE 7 or MODE 2/6).  Parsing only; no machine steps.

Reads R lines (the rule events of one root call) and checks, per event:
  faces  : every D1 / RB3C4S / RB4 face is = 0 (mod 3) and >= 6           (Psi_2 on the orbit -> Psi_W -> Psi_5)
  frames : every CUT / RB3SS frame f is = 0 (mod 3) or f = -1 (blank)
  window : no RA (EXT / CUT / D1) between a D1 and its RB3SS             ((M#) proxy, EJ-3)
  one RA : at most one RA per root call
Also prints the episode counts and the growth of nu (from V lines)."""
import sys, re
from collections import Counter
faces = badface = frames = badframe = dirty = two = 0
cnt = Counter(); openw = False; lastroot = 0; nus = []
for line in open(sys.argv[1]):
    if line.startswith('V '):
        m = re.match(r'V (\d+) n=(\d+) .*nu=(\d+)', line)
        if m: nus.append((int(m.group(1)), int(m.group(2)), int(m.group(3))))
        continue
    if not line.startswith('R '): continue
    root = int(line.split()[1]); lastroot = root
    ra = 0
    for e in line.split('|', 1)[1].strip().split(';'):
        e = e.strip()
        if not e: continue
        w = e.split(); typ = w[1]; cnt[typ] += 1
        kv = dict(x.split('=') for x in w[2:])
        if typ in ('EXT', 'CUT', 'D1'):
            ra += 1
            if openw: dirty += 1
        if typ == 'D1': openw = True
        if typ == 'RB3SS': openw = False
        if 'face' in kv:
            faces += 1; f = int(kv['face'])
            if f % 3 or f < 6: badface += 1
        elif 'f' in kv:
            frames += 1; f = int(kv['f'])
            if f != -1 and f % 3: badframe += 1
    if ra >= 2: two += 1
print('last root call with events: #%d' % lastroot)
print('episodes:', ' '.join('%s=%d' % kv for kv in sorted(cnt.items())))
print('faces=%d badface=%d frames=%d badframe=%d RA-inside-open-window=%d calls-with-2-RA=%d' % (faces, badface, frames, badframe, dirty, two))
if nus:
    for r, n, nu in nus[::max(1, len(nus) // 12)] + [nus[-1]]: print('  V #%d n=%d nu=%d' % (r, n, nu))
