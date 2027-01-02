#!/usr/bin/env python3
# agHW_f369.py (agent HW): stream filter on agHQ_shape output (parsing only): keeps EXIT lines whose head index is P (the inner pivot, 369 in a run from E*), drops RET lines, passes all other lines.   usage: ... | python3 -I agHW_f369.py 369
import sys; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import expand
P=int(sys.argv[1])
for ln in sys.stdin:
    if ln.startswith('RET'): continue
    if ln.startswith('EXIT'):
        f=ln.split(); c,h=expand(f[3:])
        if h!=P: continue
    sys.stdout.write(ln)
