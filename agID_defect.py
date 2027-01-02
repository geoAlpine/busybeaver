# text only: local 𝓛-defects (window test) in a word, positions counted from the right
import sys; sys.path.insert(0,'/home/bear/busybeaver')
def defects(t):
    """t: token list left->right. Returns set of positions p (from right) violating the local U-grammar.
    Local rules (equivalent to U* on words bounded by 4L/units): every width in {4,6}; every 6 is 6H with 4H 4L on its left
    and 4H on its right; every 4H is either the 2nd-left or the 1st-right neighbour of a 6H; consecutive 6s are >= 4 apart."""
    n=len(t); bad=set()
    def P(i): return n-1-i
    six=[i for i in range(n) if t[i][:-1]=='6']
    for i in range(n):
        w=t[i][:-1]; b=t[i][-1]
        if w not in ('4','6'): bad.add(P(i)); continue
        if w=='6':
            if b!='H' or i<2 or t[i-2]!='4H' or t[i-1]!='4L' or i+1>=n or t[i+1]!='4H': bad.add(P(i))
        else:
            if b=='H':
                ok=(i+2<n and t[i+2]=='6H' and t[i+1]=='4L') or (i>=1 and t[i-1]=='6H')
                if not ok: bad.add(P(i))
    for x,y in zip(six,six[1:]):
        if y-x<4: bad.add(P(y))
    return bad
if __name__=='__main__':
    from agHZ_load import real
    from agHZ_depth import depth
    r=real()
    for a in sorted(r):
        if a<12: continue
        A=r[a][1]; D,_=depth(A,r[a][0]); bd=sorted(p for p in defects(A) if p>=D-5)
        near=[p for p in bd if p<D+400]
        print('a=%d D=%d first defects beyond edge: %s  | defect count in [D,D+100): %d  [D+100,D+400): %d'%(a,D,near[:10],sum(1 for p in bd if p<D+100),sum(1 for p in bd if D+100<=p<D+400)))
