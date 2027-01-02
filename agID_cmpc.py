# text only: common suffix of a variant run with the control K300 run, epoch by epoch, against the zone depth
import sys; sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver')
from agID_an import load,analyse
from agHZ_load import w300
C=w300()
for tag in sys.argv[1:]:
    S=load(tag); R={a:(D,F,Sd) for a,nz,D,F,Sd,sd in analyse(S)}
    out=[]
    for a in sorted(S):
        if a not in C: continue
        X=S[a][1]; Y=C[a]; k=0
        while k<min(len(X),len(Y)) and X[-1-k]==Y[-1-k]: k+=1
        out.append('%d:%d/%d'%(a,k,R[a][0]))
    print(tag,' '.join(out[::4]))
