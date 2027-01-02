#!/usr/bin/env python3
# agHN_stat.py (agent HN, 2027-01-02): reads agHN_trace B lines (text only): HN-2 on the orbit, the recursion Phi_{u+1} <= kappa Phi_u + J, min m' at root exits.
import re,sys,math,collections
def rd(f):
    out=[]
    for l in open(f):
        t=l.split(); d={'root':int(t[1])}
        for x in t[2:]:
            m=re.match(r'([a-zA-Z]+)(-?[\d.]+)$',x); d[m.group(1)]=float(m.group(2))
        out.append(d)
    return out
for f in sys.argv[1:]:
    B=rd(f); u0=next(k for k,d in enumerate(B) if d['root']>=1002)
    bad=collections.Counter(); c=collections.Counter(); worst=-1e9; minmp=1e18; maxnfr=0; con6=0; lsmax=-1e18; lpmax=-1e18
    for k in range(u0,len(B)-1):
        a,b=B[k],B[k+1]; N=int(b['Np']); br0 = a['k']==0 and a['i']==2
        br='br0' if br0 else 'br1'
        c[(br,N)]+=1
        if br0 and not 2<=N<=6: bad['br0N']+=1
        if not br0 and N not in (6,7,9,10): bad['br1N']+=1
        if (not br0 and N==6) != (not br0 and a['W']==6 and a['L']==2): bad['N6cell']+=1
        nfr=int(a['nfr']); maxnfr=max(maxnfr,nfr)
        if nfr<0 or nfr>2: bad['nfr']+=1
        if br0 and nfr>0: bad['front_br0']+=1
        passed = a['h']>0 or (a['rx']==1 and a['H']>0)
        if not br0 and N==6 and k+1<len(B)-1:
            a2,b2=B[k+1],B[k+2]
            if not (a2['k']==0 and a2['i']==2) and int(b2['Np'])==6: con6+=1
        # kappa
        if br0: kap=2.0**-(N+1)
        else:
            kap=max(2.0**-(N+1)+(2.0**(4-N) if nfr>0 else 0), 2.0**-(N-6) if passed else 0)
        lphi=a['lp']; lphi2=b['lp']
        J=0.0
        if a['rx']==1 and nfr>0:
            mp=a['eV']-a['rho']+1; minmp=min(minmp,mp)
            lJ=math.log2(nfr)-(a['fr']+N)
        else: lJ=-1e18
        # check phi_{u+1} <= kap*phi_u + J  in log domain
        mx=max(lphi+math.log2(kap), lJ); rhs=mx+math.log2(2.0**(lphi+math.log2(kap)-mx)+2.0**(lJ-mx))
        if lphi2 > -1e8 and lphi2 > rhs+1e-7: bad['phi_rec']+=1
        if lphi2 > -1e8: worst=max(worst,lphi2-rhs)

        if a['rx']==1: minmp=min(minmp,a['eV']-a['rho']+1)
        lsmax=max(lsmax,a['ls']); lpmax=max(lpmax,a['lp'])
    print(f,'u0 root',B[u0]['root'],'births checked',len(B)-1-u0)
    print(' phi at u0, u0+1 (log2):',B[u0]['lp'],B[u0+1]['lp'],' max log2 phi after u0',lpmax,' max log2 Sigma\' after u0',lsmax)
    print(' bad',dict(bad),' consecutive br1 N=6 pairs',con6,' max nfr',maxnfr,' worst log2(phi_{u+1}/rhs)',round(worst,2))
    print(' min new root m\' over root-level exits after u0:',minmp)
    print(' (br,N):',sorted(c.items()))
