# agIE_fit.py (agent IE, 2027-01-02): text only.  Usage: python3 agIE_fit.py TROWFILE [v]   (TROW lines of agIE_sig tiles)
# text only: group TROW lines (bit, mode_in, n -> mode_out, n') by parity of n for n >= 5, check that mode_out is constant and
# n' affine (n' = a n + b, a rational); list the exceptional small n separately
import sys,collections
from fractions import Fraction as F
R=collections.defaultdict(list)
for l in open(sys.argv[1]):
    _,b,mi,n,mo,no=[x.strip() for x in l.split('|')[0:1][0].split()[:2]]+[x.strip() for x in l.split('|')[1:]] if False else [None]+[x.strip() for x in l[5:].split('|')]
    R[(b,mi)].append((int(n),mo,int(no)))
fam=0; bad=0; small=0; outm=set()
for (b,mi),rows in sorted(R.items()):
    if '^' not in mi: small+=1; outm.add(rows[0][1]); continue
    for par in (0,1):
        rr=[r for r in rows if r[0]>=5 and r[0]%2==par]
        mos={r[1] for r in rr}
        if len(mos)!=1: bad+=1; print('NONCONST',b,mi,par,mos); continue
        (n1,_,y1),(n2,_,y2)=rr[0],rr[1]; a=F(y2-y1,n2-n1); c=y1-a*n1
        if any(F(y)!=a*n+c for n,_,y in rr): bad+=1; print('NONAFFINE',b,mi,par); continue
        fam+=1; outm|=mos
        if len(sys.argv)>2: print(f'{b} | {mi:20s} | n odd' if par else f'{b} | {mi:20s} | n even',f'-> {list(mos)[0]:20s} n\' = {a}n + {c}')
print('families',fam,'nonconst/nonaffine',bad,'fixed-word rows',small,'output modes',len(outm))
