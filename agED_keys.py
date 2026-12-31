# text grouping of family edges (no machine steps): per edge whose merges contain R0101, key =
# (lineage of the source node, state, head, W2, T, exit) as in agDZ_famx2.py, plus the observed unit counts m.
import sys
nodes={}
for l in open(sys.argv[2]):
    p=l.split(); nodes[p[1]]=p[2]
txt=open(sys.argv[1]).read().split('\n')
fam={}; dbl=0; maxT=0
for i,l in enumerate(txt):
    if not l.startswith('# node'): continue
    mh=l.split('merges:')[1].split()
    if 'R0101' not in mh: continue
    src=l.split()[2]; low = nodes[src][-1] in 'lr'
    P=txt[i+2].split(); st=P[1]; bar=P.index('|'); Lc=P[2:bar]; Rc=P[bar+1:]
    W=''.join(Lc+Rc); h=len(Lc)
    rs=[x[1:] for x in mh if x[0]=='R']
    k=max(j for j,x in enumerate(rs) if x=='0101')
    first=min(j for j,x in enumerate(rs) if x=='0101')
    if any(x!='0101' for x in rs[first:k]): dbl+=1
    T=''.join(rs[k+1:]); maxT=max(maxT,len(rs)-k-1)
    coll='collision' in l
    W2=W[:len(W)-len(T)]; m=0
    while W2.endswith('0101') and len(W2)-4>h: W2=W2[:-4]; m+=1
    ex='C' if coll else ('L' if 'exit left' in l else 'R')
    key=('l' if low else 'U',st,h,W2,T if T else '-',ex)
    fam.setdefault(key,[]).append(m)
for k in sorted(fam): print(*k, ','.join(map(str,sorted(fam[k]))))
print('keys',len(fam),'double-block edges',dbl,'max merges after last 0101',maxT,file=sys.stderr)
