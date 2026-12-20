# agCG_rle.py (agent CG, 2026-12-20): prints agCG_snap output as run lengths (no machine steps here).
import sys,re
# usage: rle.py file [state-filter]  ; prints step width and RLE: 1-runs as numbers, single 0 as '.', 0^k (k>1) as 'z<k>'
f=sys.argv[1]; flt=sys.argv[2] if len(sys.argv)>2 else None
lines=open(f).read().split('\n')
for l in lines:
    p=l.split()
    if len(p)<4: continue
    t,q,w,tape=p[:4]
    if flt and q!=flt: continue
    tape=re.sub('[A-F]','|',tape)
    out=[]
    for m in re.finditer(r'1+|0+|\|',tape):
        g=m.group()
        if g=='|': out.append('|')
        elif g[0]=='1': out.append(str(len(g)))
        else: out.append('.' if len(g)==1 else 'z%d'%len(g))
    s=' '.join(out).replace(' . ',' ')
    print(t.rjust(11),w,s)
