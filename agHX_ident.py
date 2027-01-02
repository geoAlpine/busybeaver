# agHX_ident.py (agent HX, 2027-01-02): text-only join of agHV_trace U lines / agGD_trace E,G lines / agGD_sofic D lines; no machine steps.
# text only: check m' = eV - rho_val at root exits, and K_r = Z + Lam' - 1 + max(0,-rho)
import sys
U={}
for l in open(sys.argv[1]):
    if l.startswith('U '): f=list(map(int,l.split()[1:12])); U[f[1]]=f
n=bad=badK=0
for l in open(sys.argv[2]):
    if l.startswith('E '): f=l.split(); E=(int(f[3]),int(f[4]),int(f[9]),int(f[13]))
    if l.startswith('G '):
        p=l.split('|'); a=p[0].split(); d=p[3].split(); r=int(a[1])
        if r<1002 or r not in U: continue
        br,rx,H,m,eV=int(a[2]),int(a[3]),int(a[5]),int(a[9]),int(a[10]); b2,L2=int(d[0]),int(d[1]); L=int(a[12])
        if br in (0,1): rho=L-1
        elif rx==1: rho=b2+L2-1+eV-m+1
        elif rx==2: rho=L2-1+eV-m+1
        else: continue
        mp=U[r][10]; n+=1
        if mp!=eV-rho: bad+=1
        eb,n2,sh,eV2=E
        if eb>0 and mp-(n2-eb)!=(eb-(max(rho,0)-sh))+(eV2-n2)-1+max(0,-rho): badK+=1
print("root exits",n,"m' != eV-rho:",bad,"K_r identity mismatches:",badK)
