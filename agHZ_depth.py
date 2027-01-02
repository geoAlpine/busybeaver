# text only: maximal depth (tokens from the right) to which W_a parses as Conv-units + cluster form
from agHZ_load import *
import re
r=real(); w=w300(); it,E=it300()
CL={6:r'4H 4L 6H(?: 4L 4H 6H)*',7:r'(?:4H 4H 4L 4L )?6L 4H(?: 4L 6H 4H)*',8:r'4H 4L 4H 4L 8L 4L 4H 6L(?: 4L 4L 6L)*',5:r'4H 4L 6H 4H(?: 4L){0,3}'}
def depth(t,nz,Fmax=2000):
    t=t[-Fmax:]; s=' '.join(t)
    m=re.search(r'(?:^| )('+CL[nz]+r')$',s)
    if not m: return -1,None
    i=len(t)-len(m.group(1).split())   # index of first cluster token
    # parse units right-to-left: each unit (left to right) = 4H 4L 6H 4H 4L^m
    j=i
    while True:
        # skip 4L^m to the left
        q=j
        while q>0 and t[q-1]=='4L': q-=1
        if q>=4 and t[q-4:q]==['4H','4L','6H','4H']: j=q-4; continue
        break
    # the L-run left of the last unit is also grammatical
    q=j
    while q>0 and t[q-1]=='4L': q-=1
    return len(t)-q, t[max(0,q-6):q]
if __name__=='__main__':
    for a in sorted(r):
        d,ctx=depth(r[a][1],r[a][0]); print('R %3d n=%5d nz=%d depth=%5d  left-of-zone: %s'%(a,len(r[a][1]),r[a][0],d,' '.join(ctx or [])))
    for a in sorted(w):
        if a in it:
            d,ctx=depth(w[a],it[a][0]); print('I %3d n=%5d nz=%d depth=%5d  left-of-zone: %s'%(a,len(w[a]),it[a][0],d,' '.join(ctx or [])))
