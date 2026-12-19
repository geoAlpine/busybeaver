# agCF_perlev.py (agent CF, 2026-12-20): turning points of the excursions per depth class; prints the period of their
# successive differences.   python3 agCF_perlev.py LEFTMINFILE FROM TO
import sys
rows=[list(map(int,l.split())) for l in open(sys.argv[1])]
rows=[r for r in rows if float(sys.argv[2])<=r[0]<float(sys.argv[3])]
levels=[];dep=[]
for r in rows:
    mn=r[2];best=None
    for j,lx in enumerate(levels):
        if abs(mn-lx)<=60: best=j;break
    if best is None:
        levels.append(mn); levels.sort(reverse=True); best=levels.index(mn)
    levels[best]=mn; dep.append((best,mn))
for j in range(4):
    xs=[x for d,x in dep if d==j]
    dx=[xs[i+1]-xs[i] for i in range(len(xs)-1)]
    # find smallest period of dx
    for P in range(1,40):
        if all(dx[i]==dx[i+P] for i in range(len(dx)-P)): break
    else: P=None
    print("level",j,"visits",len(xs),"period of differences",P,"one period",dx[:P] if P else dx[:24],"sum",sum(dx[:P]) if P else None)
