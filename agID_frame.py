# text only: per band of positions, fraction of tokens with W_{a+1}[p-s]==W_a[p] for s=0,1 (real words)
import sys; sys.path.insert(0,'/home/bear/busybeaver')
from agHZ_load import real
from agHZ_depth import depth
r=real()
B=int(sys.argv[1]) if len(sys.argv)>1 else 50
for a in sorted(r):
    if a<20 or a+1 not in r: continue
    A=r[a][1]; C=r[a+1][1]; n=len(A); m=len(C); D,_=depth(A,r[a][0])
    row=[]
    for lo in range(0,min(n,m)-2,B):
        f=[]
        for s in (0,1):
            ps=[p for p in range(max(lo,s),min(lo+B,n)) if p-s<m]
            f.append(sum(1 for p in ps if C[m-1-(p-s)]==A[n-1-p])/max(1,len(ps)))
        tag='1' if f[1]>0.97 else ('0' if f[0]>0.97 else ('m' if f[1]>f[0] else 's'))
        row.append(tag)
    print('a=%d D=%4d n=%4d  %s'%(a,D,n,''.join(row)))
