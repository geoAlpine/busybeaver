# text only: token substitutions at the zone edge between consecutive words (shift-s frame), window [F-6, F+8)
import sys; sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver')
from agID_an import analyse
from agID_settle import shift
from agHZ_load import w300,it300,real
from collections import Counter
w=w300(); it,E=it300(); r=real()
for lab,S in (('real',{a:r[a] for a in r if a>=12}),('K300',{a:(it[a][0],w[a]) for a in w if a in it})):
    R={x[0]:x for x in analyse(S,J=1)}
    sub=Counter(); wins=Counter(); fixes=Counter()
    for a in sorted(S):
        if a+1 not in S: continue
        A=S[a][1]; B=S[a+1][1]; n=len(A); m=len(B); s=shift(A,B); F=R[a][3]
        for p in range(F-6,F+8):
            if p-s<0 or p-s>=m: continue
            x=A[n-1-p]; y=B[m-1-(p-s)]
            if x!=y: sub[(x,y)]+=1
        wins[' '.join(A[n-1-p] for p in range(F+3,F-4,-1))]+=1
    print(lab,'substitutions in the edge window (old->new):',sub.most_common(14))
    print(lab,'edge windows [F+3..F-3] most common:',wins.most_common(12), 'distinct',len(wins))
