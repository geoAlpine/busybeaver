# text only. step 1: decompose the distinct visits of cluster-cut traces as A.B^n.X and write queries for agIC_visit.
import sys,json
BL={'H':('0101','0111')}
vis={}
for f in sys.argv[1:]:
    for l in open(f):
        if not l.startswith('SEG'): continue
        x=l.split(); IN=x[10].ljust(len(x[12]),'0'); OUT=x[12]
        vis[(x[4][3],x[7][-1],IN)]=(x[6][3],OUT,int(x[8][6:]))
fams={}; members=[]
for (s,c,IN),(t,OUT,n) in vis.items():
    best=None
    for b,(B,B2) in BL.items():
        L=len(B)
        for o in range(0,40,2):
            k=0
            while IN[o+L*k:o+L*(k+1)]==B and OUT[o+L*k:o+L*(k+1)]==B2: k+=1
            if k and (best is None or k>best[2]): best=(b,o,k)
    if best and s=='E':
        b,o,k=best; X=IN[o+len(BL[b][0])*k:]; Xo=OUT[o+len(BL[b][0])*k:]
        fams.setdefault((b,X),Xo); members.append(dict(s=s,c=c,IN=IN,t=t,OUT=OUT,n=n,b=b,o=o,k=k,X=X,Xo=Xo,A=IN[:o],Ao=OUT[:o]))
json.dump(dict(fams=[[b,X,Xo] for (b,X),Xo in fams.items()],members=members,nvis=len(vis)),open('famH.json','w'))
q=open('qH.txt','w')
for i,((b,X),Xo) in enumerate(fams.items()):
    B=BL[b][0]; q.write('f%d_0 E 1 %s 0\nf%d_1 E 1 %s %d\n'%(i,X,i,B+X,len(B)))
for j,m in enumerate(members):
    if m['o']: q.write('m%d E 1 %s %d\n'%(j,m['IN'],m['o']))
print('visits',len(vis),'family members',len(members),'families',len(fams))
