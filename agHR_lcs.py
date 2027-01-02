#!/usr/bin/env python3
# hr_lcs.py (agent HR): text only. Longest common suffix (tokens with states, and n_Z) of real words w<a>.txt against the
# words of truncated iterations (w_<tag>.txt lines "a=.. nz=.. tokens").
import sys, re, glob
def lcs(a,b):
    n=0
    while n<len(a) and n<len(b) and a[-1-n]==b[-1-n]: n+=1
    return n
def lcsw(a,b):  # widths only
    n=0
    while n<len(a) and n<len(b) and a[-1-n][:-1]==b[-1-n][:-1]: n+=1
    return n
real={}
for f in glob.glob('r[0-9][0-9].txt'):
    for ln in open(f,errors='replace'):
        if ln.startswith('FVW a='):
            h,t=ln.split(':',1); a=int(h.split()[1][2:]); real[a]=(int(re.search(r'nz=(\d+)',h).group(1)),t.split())
real[24]=(7,open('w24.txt').read().split())
for tag in sys.argv[1:]:
    print('==',tag)
    for ln in open('w_%s.txt'%tag):
        p=ln.split(); a=int(p[0][2:]); nz=int(p[1][3:]); W=p[2:]
        if a in real:
            rn,RW=real[a]; print('a=%d real n=%d nz=%d | trunc n=%d nz=%d | common suffix %d (widths only %d) | real L at that depth'%(a,len(RW),rn,len(W),nz,lcs(RW,W),lcsw(RW,W)))
