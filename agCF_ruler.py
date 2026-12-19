# agCF_ruler.py (agent CF, 2026-12-20): read agCF_leftmin output, classify each excursion by depth (cluster of turning
# points, level 0 = shallowest, depths >= CAP merged) and test depth(e) == min(v_4(e + c), CAP) for the best offset c.
#   python3 agCF_ruler.py LEFTMINFILE FROM_STEP CAP
import sys
rows=[list(map(int,l.split())) for l in open(sys.argv[1])]
rows=[r for r in rows if r[0]>=float(sys.argv[2])]
CAP=int(sys.argv[3])
# depth via clustering of the shallow levels only: level0 positions largest. Build by sorting thresholds dynamically:
levels=[]
dep=[]
for r in rows:
    t,w,mn,d=r[:4]
    best=None
    for j,lx in enumerate(levels):
        if abs(mn-lx)<=60: best=j;break
    if best is None:
        levels.append(mn); levels.sort(reverse=True); best=levels.index(mn)
    levels[best]=mn
    dep.append(min(best,CAP))
def v4(x):
    k=0
    while x%4==0: x//=4;k+=1
    return k
res=[]
for c in range(1,4**CAP+1):
    bad=[e for e,d in enumerate(dep) if min(v4(e+c),CAP)!=d]
    res.append((len(bad),c,bad[:5]))
res.sort()
print(sys.argv[1],"n=",len(dep),"CAP",CAP,"best",res[0][:2],"first bad",res[0][2],"2nd",res[1][:2])
