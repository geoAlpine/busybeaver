# text only: hot-zone runs: the post-front wave read off as an odometer increment on the register of the L-word
# (digits = tokens whose left neighbour has width 4, LSB at the top of the word; H = 1, L = 0; a 6's right 4 is shielded)
import glob,sys,math; sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver'); sys.path.insert(0,'/home/bear/busybeaver')
from agIH_ana import sq, first_def
def tok(t,p): return t[len(t)-1-p]
for f in sorted(glob.glob('hot/f_A*.txt'), key=lambda x:(x[:10],int(x.split('_')[-1][:-4]))):
    tag=f[6:-4]; A=open('hot/in_%s.txt'%tag).read().split()
    for l in open(f):
        if ' FVW a=15 ' not in l: continue
        B=l.split(' : ')[1].split(); s,q,qw=sq(A,B); L=len(A)
        if q<22 or q>=L-3: continue
        dig=[]; sh=0
        for p in range(L-1,q-3,-1):          # from the top down to just below q
            if p+1<L and tok(A,p+1)[0]=='6':
                sh+= tok(A,p)!=tok(B,p-s); continue   # shielded: must be unchanged
            dig.append((tok(A,p)[-1]=='H', tok(B,p-s)[-1]=='H', p))
        vi=sum(b<<j for j,(b,_,_) in enumerate(dig)); vo=sum(b<<j for j,(_,b,_) in enumerate(dig))
        top=max(j for j,(x,y,_) in enumerate(dig) if x!=y)
        D=len(dig); cap=2**(top)-sum(x<<j for j,(x,_,_) in enumerate(dig[:top]))
        print('%s L=%d q=%d digits(top..q-2)=%d shielded_changed=%d highest_changed_digit=%d (p=%d) %s delta=%d log2=%.1f  2^j/3<=cap_j: %s'%(
            tag,L,q,D,sh,top,dig[top][2],'0->1' if not dig[top][0] else '1->0',vo-vi,math.log2(abs(vo-vi)) if vo!=vi else -1, 2**top/3<=cap))
