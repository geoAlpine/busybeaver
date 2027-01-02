# text only: token-exact rigidity of the grammar zone between consecutive words (real W_2..W_28, K300 W_210..W_412)
from agHZ_load import *
from agHZ_depth import depth
r=real(); w=w300(); it,E=it300()
def test(Wa,nza,Wb,label):
    Da,_=depth(Wa,nza)
    na,nb=len(Wa),len(Wb)
    best=None
    for s in (0,1,2,3):
        # match W_b position q with W_a position q+s for q from 12 up to the first mismatch
        q=12
        while q+s<Da and q<nb and Wb[nb-1-q]==Wa[na-1-q-s]: q+=1
        if best is None or q>best[1]: best=(s,q)
    s,q=best
    return Da,s,q
for a in sorted(r):
    if a+1 in r:
        Da,s,q=test(r[a][1],r[a][0],r[a+1][1],'R')
        print('R %d->%d  zone depth %4d  shift %d  exact agreement from pos 12 to %4d  %s'%(a,a+1,Da,s,q,'FULL ZONE' if q>=Da-s else 'stops inside zone'))
cnt=0;full=0;minfrac=1
for a in sorted(w):
    if a+1 in w and a in it and a+1 in it:
        Da,s,q=test(w[a],it[a][0],w[a+1],'I')
        Da=min(Da,290)
        cnt+=1; full+= q>=Da-s
print('K300 consecutive pairs',cnt,'with full zone (<=290) exact:',full)
