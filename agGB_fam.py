#!/usr/bin/env python3
# agGB_fam.py (agent GB, 2027-01-01): summaries of agGB_m08r output only (no machine steps).
#   agGB_fam.py words FILE...   WORD lines -> word families (tandem repeats written (u)*), counts, first times
#   agGB_fam.py ep FILE         EP lines   -> consecutive epoch-end tapes grouped into affine families (constant per-item deltas)
import sys,re,collections
def comp(w):
    w=re.sub(r'S{2,}','S*',w)
    changed=True
    while changed:
        changed=False; best=None
        for L in range(2,12):
            for i in range(0,len(w)-2*L+1):
                u=w[i:i+L]
                if '*' in u or '(' in u or ')' in u: continue
                j=i+L; k=1
                while w[j:j+L]==u: j+=L; k+=1
                if k>=2:
                    gain=(k-1)*L
                    if best is None or gain>best[0]: best=(gain,i,L,k,u)
        if best:
            g,i,L,k,u=best; w=w[:i]+'('+u+')*'+w[i+L*k:]; changed=True
    return w
def words(files):
    cnt=collections.Counter(); first={}
    for f in files:
        resumed=False; firstword=True
        for l in open(f):
            if l.startswith('RESUME'): resumed=True
            if not l.startswith('WORD'): continue
            p=l.split(); n=int(p[1]); t=int(p[2][3:]); w=p[3]
            cnt[w]+=n; first[w]=min(first.get(w,t),t)
    fam=collections.Counter(); ff={}; nw=collections.Counter()
    for w,n in cnt.items():
        c=comp(w); fam[c]+=n; nw[c]+=1; ff[c]=min(ff.get(c,first[w]),first[w])
    tot=sum(cnt.values())
    print(f"stretches {tot} words {len(cnt)} families {len(fam)} last-new-word-t {max(first.values())}")
    for c in sorted(fam,key=lambda c:ff[c]):
        print(f"{ff[c]:>20d} words={nw[c]:3d} count={fam[c]:9d} {c}")
def items(toks):
    out=[]
    for t in toks:
        m=re.match(r'(@?)(z?)(\d+)(?:x(\d+))?$',t)
        if not m: out.append((t,0,0)); continue
        out.append((m.group(1)+m.group(2), int(m.group(3)), int(m.group(4) or 1)))
    return out
def ep(fname):
    sys.argv=[sys.argv[0],fname]
    eps=[]
    for line in open(sys.argv[1]):
        if not line.startswith('EP '): continue
        p=line.split(); t=p[1][2:]; toks=p[3:]
        it=items(toks)
        # r = multiplicity of the 3-run right of the head (main-phase R0), else -1
        eps.append((t,it))
    def key(it): return tuple(x[0] for x in it)
    def delta(a,b): return tuple((y[1]-x[1],y[2]-x[2]) for x,y in zip(a,b))
    fams=[]; i=0
    while i<len(eps):
        j=i+1
        if j<len(eps) and key(eps[j][1])==key(eps[i][1]) and len(eps[j][1])==len(eps[i][1]):
            d=delta(eps[i][1],eps[j][1]); j+=1
            while j<len(eps) and key(eps[j][1])==key(eps[i][1]) and len(eps[j][1])==len(eps[i][1]) and delta(eps[j-1][1],eps[j][1])==d: j+=1
        fams.append((i,j)); i=j
    for (i,j) in fams:
        a=eps[i][1]; n=j-i
        if n>1: d=delta(eps[i][1],eps[i+1][1])
        else: d=[(0,0)]*len(a)
        s=[]
        for (pre,L,M),(dl,dm) in zip(a,d):
            Ls = f"{L}" if dl==0 else f"({L}{dl:+d}k)"
            Ms = "" if (M==1 and dm==0) else (f"x{M}" if dm==0 else f"x({M}{dm:+d}k)")
            s.append(pre+Ls+Ms)
        print(f"n={n:3d} t0={eps[i][0]:>22s} t1={eps[j-1][0]:>22s}  "+' '.join(s))
    
if __name__=='__main__':
    if sys.argv[1]=='words': words(sys.argv[2:])
    else: ep(sys.argv[2])
