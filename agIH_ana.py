# text only: compare W_a (input) with W_{a+1} (seg FVW output): shift s, q (first change >= 12, W_a coords, as AGID),
# width-rigidity qw, first local L-defects F_a (input) and F_{a+1} (output) at p >= 22
import sys; sys.path.insert(0,'/home/bear/busybeaver')
from agID_defect import defects
def first_def(t,p0=22):
    d=[p for p in defects(t) if p>=p0]; return min(d) if d else len(t)
def sq(A,B):
    best=(0,0,0)
    for s in (0,1,2,3):
        q=12
        while q<len(B) and q+s<len(A) and B[-1-q]==A[-1-q-s]: q+=1
        if q>best[1]: best=(s,q)
    s,q=best[0],best[1]
    w=12
    while w<len(B) and w+s<len(A) and B[-1-w][:-1]==A[-1-w-s][:-1]: w+=1
    return s,q+s,w+s
if __name__=='__main__':
    # usage: ana.py infile outfile_lines(tag FVW ...)
    A=open(sys.argv[1]).read().split()
    for line in open(sys.argv[2]):
        if ' FVW a=15 ' not in line: continue
        B=line.split(' : ')[1].split()
        s,q,qw=sq(A,B)
        print('L=%d s=%d q=%d qw=%d F_in=%d F_out=%d'%(len(A),s,q,qw,first_def(A),first_def(B)))
