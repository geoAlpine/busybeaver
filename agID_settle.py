# text only: J-epoch settled depth vs grammar depth D_a
import sys; sys.path.insert(0,'/home/bear/busybeaver')
from agHZ_load import w300,it300,real
from agHZ_depth import depth
from collections import Counter
def shift(A,B):
    best=(0,0)
    for s in (0,1,2,3):
        q=12
        while q<len(B) and q+s<len(A) and B[-1-q]==A[-1-q-s]: q+=1
        if q>best[1]: best=(s,q)
    return best[0]
def reach(A,B,sig,q0=12):
    q=q0
    while q<len(B) and q+sig<len(A) and B[-1-q]==A[-1-q-sig]: q+=1
    return q+sig
def run(seq,nz,J,label):
    keys=sorted(seq); out=[]
    for i,a in enumerate(keys):
        if any(a+j not in seq for j in range(J+1)): continue
        sig=0; S=10**9
        for j in range(1,J+1):
            sig+=shift(seq[a+j-1],seq[a+j]); S=min(S,reach(seq[a],seq[a+j],sig))
        D,_=depth(seq[a],nz[a]); out.append((a,D,S))
    return out
if __name__=="__main__":
    w=w300(); it,E=it300()
    seqI={a:w[a] for a in w if a in it}; nzI={a:it[a][0] for a in seqI}
    r=real(); seqR={a:r[a][1] for a in r if a>=12}; nzR={a:r[a][0] for a in seqR}
    for J in (1,3,6,10):
        for lab,seq,nz in (('K300',seqI,nzI),('real',seqR,nzR)):
            o=run(seq,nz,J,lab)
            ex=Counter(max(-20,min(20,S-D)) for a,D,S in o)
            print(lab,'J=%d'%J,'epochs',len(o),'S-D histogram',sorted(ex.items()))
            if lab=='real': print('   ',[(a,D,S) for a,D,S in o])
    