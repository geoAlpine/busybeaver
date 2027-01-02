# text only: the reader law (walk law + timing) applied to a word's grammar zone; no TM steps.
# state at epoch a: phase in {'E','O','8','R'} (nz 6,7,8,restart), k, list of unit positions (6H of the conveyor)
from agHZ_load import *
from agHZ_depth import depth
import sys
def units_of(t,nz):
    D,_=depth(t,nz)
    n=len(t); k=0
    P=[n-1-i for i in range(n-D,n) if t[i]=='6H']
    return D,sorted(P)
def cluster_k(t,nz):
    n=len(t); pos={n-1-i:t[i] for i in range(n)}
    t0=0 if nz==6 else 1; k=0
    while pos.get(t0+3*k)=='6H': k+=1
    if nz==7 and pos.get(t0+3*k)=='6L': k+=1
    return k
def run(a,nz,k,U,D,amax):
    ph={6:'E',7:'O',8:'8',5:'R'}[nz]
    top=lambda k,ph:3*(k-1)+(1 if ph=='O' else 0)
    U=[p for p in U if p>top(k,ph)]
    ev=[]; hist=[]
    while a<amax and U:
        if ph=='R' and U[0]==0: k=1; U.pop(0); ph='E'
        if not U: break
        hist.append((a,ph,k,U[0]))
        if ph=='O':
            d=U[0]-top(k,ph)
            if d==3: ev.append((a,'J',k)); U.pop(0); k+=1; ph='E'; U=[p-1 for p in U]; a+=1; continue
            if d==2:
                ev.append((a,'C',k)); U.pop(0); k-=1
                if k>=1: ph='8'; a+=1; U=[p-1 for p in U]; continue        # collapse: a+1 nz=8 (zero shift), a+2 odd
                # failure block: 4 epochs, total shift 3, then restart mode
                ev[-1]=(a,'F',1); U=[p-3 for p in U]; a+=4; ph='R'; continue
            if d<2: ev.append((a,'?d=%d'%d,k)); break
            U=[p-1 for p in U]; ph='E'; a+=1; continue
        if ph=='E': U=[p-1 for p in U]; ph='O'; a+=1; continue
        if ph=='8': ph='O'; a+=1; continue   # a+1 -> a+2: shift 1 total over the collapse pair
        if ph=='R':
            U=[p-1 for p in U]; a+=1
            continue
    return ev,hist,a
if __name__=='__main__':
    src=sys.argv[1]
    r=real(); w=w300(); it,E=it300()
    if src=='real':
        a=int(sys.argv[2]); nz,t=r[a]
    else:
        a=int(sys.argv[2]); nz=it[a][0]; t=w[a]
    D,U=units_of(t,nz); k=cluster_k(t,nz)
    ev,hist,aend=run(a,nz,k,U,D,10**6)
    print('start a=%d nz=%d k=%d grammar depth=%d units=%d; horizon ends at epoch %d'%(a,nz,k,D,len(U),aend))
    print(' '.join('%d%s%d'%e for e in ev))
