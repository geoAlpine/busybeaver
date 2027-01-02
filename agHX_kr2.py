# agHX_kr2.py (agent HX, 2027-01-02): text-only join of agHV_trace U lines / agGD_trace E,G lines / agGD_sofic D lines; no machine steps.
# text-only join: U lines (root exits) with E and G lines of agGD_trace (same birth, keyed by root)
import sys, collections
U=[list(map(int,l.split()[1:12])) for l in open(sys.argv[1]) if l.startswith('U ')]
E={};G={}
for l in open(sys.argv[2]):
    if l.startswith('E '):
        f=l.split(); E[int(f[1])]=dict(sg=int(f[2]),eb=int(f[3]),n2=int(f[4]),j=int(f[5]),L=int(f[6]),sh=int(f[9]),rx=int(f[10]),mine=int(f[12]),eV2=int(f[13]))
    elif l.startswith('G '):
        p=l.split('|'); a=p[0].split(); d=p[3].split()
        G[int(a[1])]=dict(br=int(a[2]),rx=int(a[3]),lv=int(a[4]),H=int(a[5]),lam=int(a[7]),m=int(a[9]),eV=int(a[10]),b=int(a[11]),L=int(a[12]),K=int(a[13]),mu=int(a[14]),eb=int(a[15]),b2=int(d[0]),L2=int(d[1]),ment0=int(d[2]),mentc=int(d[3]))
r0=1002
rows=[]
for seq,root,nb,eV,nu,A,kap,H,t,g,mp in U:
    if root<r0 or root not in E: continue
    e=E[root]; gg=G[root]
    if e['eb']<=0: continue
    lamp=e['eV2']-e['n2']; K=mp-(e['n2']-e['eb'])
    rows.append((K,root,H,gg['br'],gg['rx'],e['sh'],lamp,gg['lam'],e['eb'],mp,gg['mentc'],gg['ment0'],e['mine'],eV,A,gg['b2'],gg['L2']))
# root-fed
rf=[r for r in rows if r[2]==0]
print("root-fed n",len(rf))
c=collections.Counter((r[3],r[4],r[5],r[6]-r[7]) for r in rf); print("root-fed (br,rx,sh,Lam'-Lam):",sorted(c.items()))
# check formula K = eb + sh + Lam' + 1 - i, with i from type
bad=0
for r in rf:
    K,root,H,br,rx,sh,lamp,lam,eb,mp,*_=r
print("max K root-fed by (br,rx):",{k:max(r[0] for r in rf if (r[3],r[4])==k) for k in set((r[3],r[4]) for r in rf)})
om=[r for r in rows if r[2]>0]
print("omega n",len(om))
for name,idx in (("mentc",10),("ment0",11),("mine",12)):
    v=[r[0]-(r[9]-r[idx]+r[7]+4) for r in om if r[idx]<(1<<39)]
    v2=[r[0]-max(r[6]-2, r[9]-r[idx]+r[7]+4) for r in om if r[idx]<(1<<39)]
    print(name,"K - (m'-ment+Lam+4): max",max(v),"n",len(v),"viol of max-bound",sum(1 for x in v2 if x>0))
big=sorted(om)[-8:]
for r in big: print("K %d root %d H %d br %d rx %d sh %d Lam' %d Lam %d eb %d m' %d mentc %d ment0 %d mine %d eV %d A %d b2 %d L2 %d"%r)
