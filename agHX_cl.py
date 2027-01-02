# agHX_cl.py (agent HX, 2027-01-02): text-only join of agHV_trace U lines / agGD_trace E,G lines / agGD_sofic D lines; no machine steps.
# text only. Consumption lemma test: eb vs (val-height of the exit-run top) - sh, at every birth, by kind.
import sys, collections
tf=sys.argv[1]; r0=int(sys.argv[2])
E={};G={}
for l in open(tf):
    if l.startswith('E '):
        f=l.split(); E[int(f[1])]=dict(eb=int(f[3]),n2=int(f[4]),j=int(f[5]),sh=int(f[9]),mine=int(f[12]),eV2=int(f[13]))
    elif l.startswith('G '):
        p=l.split('|'); a=p[0].split(); d=p[3].split()
        G[int(a[1])]=dict(br=int(a[2]),rx=int(a[3]),lv=int(a[4]),H=int(a[5]),lam=int(a[7]),m=int(a[9]),eV=int(a[10]),b=int(a[11]),L=int(a[12]),K=int(a[13]),b2=int(d[0]),L2=int(d[1]),ment0=int(d[2]),mentc=int(d[3]),jf=int(a[18]))
res=collections.defaultdict(list)
for r,g in G.items():
    if r<r0: continue
    e=E[r]; eV=g['eV']; m=g['m']; sh=e['sh']
    if g['br'] in (0,1):  # CUT, top of run of ones = L-1 (bits 0..L-1), consumed i=L+1
        rho=g['L']-1; kind='CUT-root' if g['rx']==1 else 'CUT-feed'
    else:
        if g['rx']==1: rho=g['b2']+g['L2']-1+eV-m+1; kind='D1-rootS0' if g['H']>0 else 'D1-rootS0-rf'
        elif g['rx']==2: rho=g['L2']-1+eV-m+1; kind='D1-rootS'
        elif g['lv']==0: rho=g['b2']+g['L2']-1; kind='D1-lvl0'
        else: rho=eV-g['mentc']; kind='D1-mid(eV-mentc)'
    rho=max(rho,0)
    z=e["eb"]-(rho-sh) if e['eb']>0 else None
    res[kind].append((z,r,e['eb'],rho,sh,g['H']))
for k,v in sorted(res.items()):
    zs=sorted(x[0] for x in v if x[0] is not None)
    if not zs: print(k,len(v),'all E=0'); continue
    print("%-18s n %5d (E=0: %4d)  eb-(rho-sh): min %4d med %4d 99%% %4d max %4d   worst %s"%(k,len(v),len(v)-len(zs),zs[0],zs[len(zs)//2],zs[int(.99*(len(zs)-1))],zs[-1],max((x for x in v if x[0] is not None))))
