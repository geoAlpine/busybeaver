# text only: sanity check of Lemma IH-1 (in a window with no local L-defect at p, p+1, p-2 the state of p is forced by the widths:
# H iff w(p) = 6 or w(p+1) = 6 or w(p-2) = 6) on every word of the AGIH data (agIH_rows.pairs) and on 20000 random 12-token words.
import sys,random; sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver')
from agIH_rows import pairs
from agID_defect import defects
def check(t):
    d=defects(t); n=len(t); bad=tot=0
    w=lambda q:t[n-1-q][:-1]
    for p in range(2,n-1):
        if p in d or p+1 in d or p-2 in d: continue
        forced='H' if (w(p)=='6' or w(p+1)=='6' or w(p-2)=='6') else 'L'
        tot+=1; bad+= t[n-1-p][-1]!=forced or w(p) not in ('4','6')
    return tot,bad
T=B=seen=0
for src,a,A,Bw in pairs():
    for t in (A,Bw): x,y=check(t); T+=x; B+=y; seen+=1
random.seed(1)
for _ in range(20000):
    x,y=check([random.choice(['4H','4L','6H','6L','8L']) for _ in range(12)]); T+=x; B+=y
print('words',seen,'+20000 random; positions tested',T,'forced-state violations',B)
