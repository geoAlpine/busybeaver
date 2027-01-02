#!/usr/bin/env python3
# agHW_fin.py (agent HW): stream filter on agHQ_shape output (parsing only): keeps the EXIT lines whose head is at least
# MIN cells right of the first written cell (the inner pivot's stretches), drops RET lines, passes all other lines.
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import expand
MIN=int(sys.argv[1])
for ln in sys.stdin:
    if ln.startswith('RET'): continue
    if ln.startswith('EXIT'):
        f=ln.split(); c,h=expand(f[3:]); lead=len(c)-len(c.lstrip('0'))
        if h-lead<MIN: continue
    sys.stdout.write(ln)
