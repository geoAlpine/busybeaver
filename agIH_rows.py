# text only: reads C outputs (seg FVW words) and tabulates the IH checks:
#  s,q (first change >= 12, W_a coords), qw (width rigidity), F_a, F_{a+1}; stop signature at q; register delta (hot-zone runs)
import sys,glob,re; sys.path.insert(0,'/home/bear/busybeaver'); sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver')
from agID_defect import defects
from agIH_ana import sq, first_def
S0='/tmp/claude-1000/s/446330069410/scratchpad/ih/'
from collections import Counter
def tok(t,p): return t[len(t)-1-p]
def free(t,p):   # left neighbour (p+1) has width 4, or p is the top token
    return p+1>=len(t) or tok(t,p+1)[:-1]=='4'
def stopsig(A,B,s,q):
    if q>=len(A) or q-s<0 or q-s>=len(B): return 'end'
    x=tok(A,q); y=tok(B,q-s)
    if x[:-1]!=y[:-1]: return 'width %s->%s'%(x,y)
    return '%s->%s %s'%(x,y,'free' if free(A,q) else 'shielded')
def pairs():
    # hot-zone runs
    for f in sorted(glob.glob(S0+'hot/f_A*.txt')):
        tag=f.split('/f_')[1][:-4]; A=open(S0+'hot/in_%s.txt'%tag).read().split()
        for l in open(f):
            if ' FVW a=15 ' in l: yield 'hot',tag,A,l.split(' : ')[1].split()
    S='/tmp/claude-1000/s/446330069410/scratchpad'
    def wfile(fn):
        R={}
        for l in open(fn):
            p=l.split()
            if p and p[0].startswith('a='): R[int(p[0][2:])]=p[1:]
        return R
    W=wfile(S+'/fz/w_k300.txt')
    for a in sorted(W):
        if a+1 in W: yield 'K300',a,W[a],W[a+1]
    from agHZ_load import real
    r=real()
    for a in sorted(r):
        if a>=12 and a+1 in r: yield 'real',a,r[a][1],r[a+1][1]
    for fn in sorted(glob.glob(S+'/hz/w_*.txt')):
        W=wfile(fn)
        for a in sorted(W):
            if a+1 in W: yield 'hz:'+fn.split('/w_')[1][:-4],a,W[a],W[a+1]
    for fn in sorted(glob.glob(S+'/id/w_*.txt')):
        tag=fn.split('/w_')[1][:-4]; W=wfile(fn)
        if tag in ('ctl','ctl2','ctl3','b24'): continue
        c230=open(S+'/id/c230.txt').read().split() if False else None
        for a in sorted(W):
            if a+1 in W: yield 'id:'+tag,a,W[a],W[a+1]
if __name__=='__main__':
    rows=[]
    for src,a,A,B in pairs():
        if len(A)<30 or len(B)<30: continue
        s,q,qw=sq(A,B); Fa=first_def(A); Fb=first_def(B)
        rows.append((src,a,s,q,qw,Fa,Fb,stopsig(A,B,s,q),len(A)))
    for r in rows: print(*r)
