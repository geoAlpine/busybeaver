"""agAW_fatal.py (agent AW, 2026-12-19): #10, distance of every left visit to the first-order fatal alignment.
Reads agAV_ends MODE 1 output.  For each left visit (L, segments) with carry level lev (first flagged segment after the
first), prints D_j = 2*(Yt_1+...+Yt_j) - 1 - L for j = 1..lev (Yt_i = c_i + f_i).  A clean left-visit start with
D_j = 0 halted in the perturbation scans of AGAW section 5 (agAW_pert.c); the real orbit needs D_j != 0 at every busy visit.
No machine stepping.  Usage: python3 agAW_fatal.py lv.txt"""
import sys
from agAW_law import load
d=load(sys.argv[1]); nb=0; best=[]
for T,t in d:
    if not t or len(t[1])<2: continue
    L,s=t; fl=[x[0] for x in s]
    lev=next((j for j in range(1,len(s)) if fl[j]),len(s)-1)
    acc=0; Ds=[]
    for j in range(lev):
        acc+=2*(s[j][0]+s[j][1]); Ds.append(acc-1-L)
    cost=sum(2*(s[j][0]+s[j][1])+s[j][2] for j in range(lev))
    if cost>L:
        nb+=1; m=min(Ds,key=abs); best.append((abs(m),T,L,lev,Ds))
print('left visits',len(d),'busy (cost>L)',nb)
best.sort()
for b in best[:15]: print('|D|min=%d T=%d L=%d lev=%d D=%s'%(b[0],b[1],b[2],b[3],b[4][:8]))

# segment-1 busy starts: phases (inside the law runs between consecutive left visits) after which segment 1 alone costs
# more than the budget, i.e. 2*Yt_1 + e_1 > L.  By the law this needs a removal of segment 1 (rule 5).  Report D_1 and
# whether the phase ended at a real left visit (a clean start, the case that halted in the perturbation scans).
from agAW_law import step
print('segment-1 busy starts (D_1 = 2*Yt_1 - 1 - L after the phase):')
for (T0,a),(T1,b) in zip(d,d[1:]):
    if not a or not b: continue
    cur=a
    while cur[0]<b[0]:
        r,inf=step(*cur)
        if r is None: break
        cur=r; L,s=cur
        if s and 'F' in inf[3] and 2*(s[0][0]+s[0][1])+s[0][2]>L:
            print('  after T=%d: L=%d seg1=%s D_1=%d ev=%s clean_left_visit=%s'%(T0,L,s[0],2*(s[0][0]+s[0][1])-1-L,inf[3],cur==b))
