import sys
txt=open(sys.argv[1]).read().split('\n')
fam=set(); nfamrules=0
for i,l in enumerate(txt):
    if l.startswith('# node') and ' R0101' in l.split('merges:')[1]:
        nfamrules+=1
        m=l.split('merges:')[1].split()
        T=[x for x in m if x[0]=='R'][-1][1:]
        P=txt[i+2].split()
        st=P[1]; bar=P.index('|'); Lc=P[2:bar]; Rc=P[bar+1:]
        W=''.join(Lc+Rc); h=len(Lc)
        assert W.endswith(T); W=W[:-len(T)]
        while W.endswith('0101') and len(W)-4>h: W=W[:-4]
        ex='L' if 'exit left' in l else 'R'
        fam.add((st,h,W,T,ex))
for f in sorted(fam): print(*f)
print(nfamrules,len(fam),file=sys.stderr)
