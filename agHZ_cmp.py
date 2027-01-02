# text only: per-epoch comparison of the reader law's prediction (from a real word) with the iterated C runs
from agHZ_pred import *

r=real(); f=fwd800(); it,E=it300()
a0=int(sys.argv[1]); nz,t=r[a0]
D,U=units_of(t,nz); k=cluster_k(t,nz)
ev,hist,aend=run(a0,nz,k,U,D,10**6)
H={a:(ph,k,u) for a,ph,k,u in hist}
phn={'E':6,'O':7,'8':8,'R':5}
def obs(a):
    if a in f: nz,V,l=f[a]
    elif a in it: nz,l=it[a]
    elif a in r: nz=r[a][0]; l=word_right(r[a][1],80)
    else: return None
    return nz,l
ok=bad=0; badl=[]
AMAX=int(sys.argv[2]) if len(sys.argv)>2 else 10**9
for a in sorted(H):
    if a>AMAX: continue
    o=obs(a)
    if o is None: continue
    nz,l=o; ph,k,u=H[a]
    top=3*(k-1)+(1 if ph=='O' else 0) if ph in 'EO' else None
    # observed first conveyor 6 position: smallest 6H position above cluster (for E/O), else smallest 6H
    if ph in 'EO':
        conv=[p for p,tk in l if p>top]
        kk=cluster_k_from=None
    else: conv=[p for p,tk in l if tk=='6H']
    c1=min(conv) if conv else None
    good=(phn[ph]==nz) and (c1==u)
    if ph in 'EO':
        d=dict(l); t0=0 if ph=='E' else 1
        kk=0
        while d.get(t0+3*kk)=='6H': kk+=1
        if ph=='O' and d.get(t0+3*kk)=='6L': kk+=1
        good=good and kk==k
    if good: ok+=1
    else: bad+=1; badl.append((a,'pred',phn[ph],k,u,'obs',nz,l[:5]))
print('from real W_%d: compared epochs %d, agree %d, disagree %d'%(a0,ok+bad,ok,bad))
for x in badl[:12]: print('  ',x)
