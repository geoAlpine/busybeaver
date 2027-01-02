# text only: the edge cluster as a stationary "printer": position, shape, determinism of shape -> next shape
import sys; sys.path.insert(0,'/home/bear/busybeaver')
from agID_defect import defects
from agHZ_load import w300,it300,real
from agHZ_depth import depth
from collections import defaultdict,Counter
w=w300(); it,E=it300(); r=real()
seqs=[('K300',{a:(it[a][0],w[a]) for a in w if a in it}),('real',{a:r[a] for a in r if a>=12})]
h=int(sys.argv[1]) if len(sys.argv)>1 else 8
for lab,S in seqs:
    keys=sorted(S); trans=defaultdict(Counter); dD=Counter(); stat=Counter()
    for a in keys:
        if a+1 not in S: continue
        nz,A=S[a]; nz1,B=S[a+1]; D,_=depth(A,nz); D1,_=depth(B,nz1)
        n=len(A); m=len(B)
        win=tuple(A[n-1-p] for p in range(D+h-1,D-1,-1))
        win1=tuple(B[m-1-p] for p in range(D1+h-1,D1-1,-1))
        trans[win][(win1,D1-D)]+=1; dD[max(-30,min(30,D1-D))]+=1
    det=sum(1 for k in trans if len(trans[k])==1); tot=len(trans)
    rep=[k for k in trans if sum(trans[k].values())>1]
    detrep=sum(1 for k in rep if len(trans[k])==1)
    print(lab,'h=%d'%h,'distinct edge windows',tot,'seen>1 times',len(rep),'of which deterministic',detrep)
    print('   D_{a+1}-D_a histogram',sorted(dD.items()))
