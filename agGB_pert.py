#!/usr/bin/env python3
# agGB_pert.py (agent GB, 2027-01-01): input tapes only (no machine steps).
#   agGB_pert.py expand "compressed tape"   -> cell string for agGB_m08r's env TAPE (tokens: run length, zK = K zeros, @ = head, xK = K repeats)
#   agGB_pert.py vary   "compressed tape"   -> every variant with one 1-run length changed by -2, -1, +1, +2
import sys,re
def parse(toks):
    out=[]
    for t in toks:
        m=re.match(r'(@?)(z?)(\d+)(?:x(\d+))?$',t)
        for i in range(int(m.group(4) or 1)):
            out.append((bool(m.group(1)) and i==0, bool(m.group(2)), int(m.group(3))))
    return out
def expand(s):
    parts=parse(s.split()); res=''; prevz=True
    for head,z,L in parts:
        w=('0' if z else '1')*L
        if head: w='['+w[0]+']'+w[1:]
        if not z and not prevz: res+='0'
        res+=w; prevz=z
    return '0000'+res+'0000000000'
def vary(s):
    parts=parse(s.split())
    for i,(head,z,L) in enumerate(parts):
        if head or z: continue
        for d in (-2,-1,1,2):
            if L+d<1: continue
            q=parts[:]; q[i]=(head,z,L+d)
            print(' '.join(('@' if h else '')+('z' if zz else '')+str(l) for h,zz,l in q))
if __name__=='__main__':
    (expand and print(expand(sys.argv[2]))) if sys.argv[1]=='expand' else vary(sys.argv[2])
