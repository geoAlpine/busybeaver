# text only: width profile (max width, share wider than 6) of the real words by position band
import sys; sys.path.insert(0,'/home/bear/busybeaver')
from agHZ_load import real
r=real()
for a in sorted(r):
    if a<18: continue
    A=r[a][1]; n=len(A)
    # width profile: max width in position bands from the right
    bands=[(0,200),(200,400),(400,600),(600,800),(800,1000),(1000,1500),(1500,2000),(2000,3000),(3000,4000)]
    s=[]
    for lo,hi in bands:
        ws=[int(A[n-1-p][:-1]) for p in range(lo,min(hi,n))]
        if ws: s.append('%d-%d:max%d,%.2f%%>6'%(lo,hi,max(ws),100*sum(1 for w in ws if w>6)/len(ws)))
    print(a,n,' '.join(s))
