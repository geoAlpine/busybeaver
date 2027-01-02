#!/usr/bin/env python3
# hr_prof.py (agent HR): text only. L-profile of real words (FVW lines / word files): L_p = sum over the tokens at positions
# 0..p (from the right) of (w/2-3). Prints n, L_1, the valley (argmin, min), the rise of the left part, and for cuts p the
# excess X(p) = max_{q>=p} L_q - L_p and lambda_delta(p) = max_{q>=p} (L_q - L_p + delta (q-p)).
import sys
def prof(W):
    L=0; out=[]
    for t in reversed(W): L+=int(t[:-1])//2-3; out.append(L)
    return out
for f in sys.argv[1:]:
    W=open(f).read().split(); W=[t for t in W if t[0].isdigit()]; Lp=prof(W); n=len(W)
    pm=min(range(n),key=lambda p:Lp[p])
    # suffix max from the left end
    sm=[0]*n; cur=-10**9
    for p in range(n-1,-1,-1): cur=max(cur,Lp[p]); sm[p]=cur
    # first p where the deeper part rises above L_p
    bad=[p for p in range(n) if sm[p]>Lp[p]]
    p0=bad[0] if bad else None
    print('%s n=%d L1=%d min=%d at p=%d rise(left)=%d leftpart=%d tokens; X(p)<=0 for all p<%s (L there %s); mean slope on [0,%d] = %.3f'%(f,n,Lp[-1],Lp[pm],pm,Lp[-1]-Lp[pm],n-1-pm,p0,Lp[p0] if p0 is not None else None,pm,Lp[pm]/pm))
    for d in (0.25,0.5):
        lam=[]
        for p in range(0,pm,1):
            best=max(Lp[q]-Lp[p]+d*(q-p) for q in range(p,pm+1))
            lam.append(best)
        print('   delta=%.2f: max over p<%d of lambda_delta(p) on the slope = %.2f ; at p=800: %.2f'%(d,pm,max(lam),lam[800] if len(lam)>800 else float('nan')))
