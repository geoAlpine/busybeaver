# agHX_prof.py (agent HX, 2027-01-02): text-only join of agHV_trace U lines / agGD_trace E,G lines / agGD_sofic D lines; no machine steps.
# text only: per root exit, t-Delta, cumulative shift; tests (i) fill-content time profile, (ii) Delta_next vs t_prev - S
import sys, statistics as st
uf, wf, tf = sys.argv[1:4]; top0 = int(sys.argv[4]) if len(sys.argv)>4 else 0; r0=int(sys.argv[5]) if len(sys.argv)>5 else 0
U=[list(map(int,l.split()[1:12])) for l in open(uf) if l.startswith('U ')]
V=[l.split() for l in open(wf) if l.startswith('D ') or l.startswith('orbit state not in set')]
Es=[l.split() for l in open(tf) if l.startswith('E ')]
roots=[int(f[1]) for f in Es]; sh=[int(f[9]) for f in Es]; eb=[int(f[3]) for f in Es]; eV2=[int(f[13]) for f in Es]
idx={r:i for i,r in enumerate(roots)}
cum=[0]
for s in sh: cum.append(cum[-1]+s)
rows=[]
for u,v in zip(U,V):
    seq,root,nb,eV,nu,A,kap,H,t,g,mp=u
    if v[0]!='D' or root<r0 or root not in idx: continue
    i=idx[root]; D=int(v[5]); rows.append((root,i,eV,D,t,mp,A,kap,H))
# (i) profile
if top0:
    a=[];b=[]
    for root,i,eV,D,t,mp,A,kap,H in rows:
        ftop=top0-cum[i]
        if t>=D: (a if ftop>t+50 else b).append(t-D)
    print("fossil exits reading fill content (fill top > t+50): n %d mean t-D %.1f max %d | later: n %d mean %.1f max %d"%(len(a),st.mean(a) if a else -1,max(a) if a else -1,len(b),st.mean(b) if b else -1,max(b) if b else -1))
# (ii) consecutive exits
X=[];Y=[];Z=[]
for (r1,i1,eV1,D1,t1,mp1,*_),(r2,i2,eV2_,D2,t2,mp2,*_) in zip(rows,rows[1:]):
    S=cum[i2]-cum[i1]
    if t1>=D1: X.append(D2-(t1-S)); 
    else: Y.append(D2-max(D1-S,0))
    Z.append(S)
import collections
def q(a): a=sorted(a); return [a[int(p*(len(a)-1))] for p in (0,.05,.25,.5,.75,.95,1)]
print("after fossil-zone exit: Delta_next - (t_prev - S) quantiles",q(X),"n",len(X))
print("after bottom-zone exit: Delta_next - max(Delta_prev - S,0) quantiles",q(Y),"n",len(Y))
print("S = sum sh between consecutive root exits quantiles",q(Z),"mean %.2f"%st.mean(Z))
