# agHP_stat.py (agent HP, 2027-01-02): reads S lines (SFILE of agHP_trace) and P2 lines (XFILE); text only.
# usage: python3 agHP_stat.py sA.txt xA.txt [sB.txt xB.txt]
import sys, re, collections
def P(f):
    rows=[]
    for l in open(f):
        if l.startswith('S '):
            d=dict(re.findall(r'(\w+)=(\S+)',l)); d['root']=int(l.split()[1]); rows.append(d)
    return rows
for f,xf in zip(sys.argv[1::2],sys.argv[2::2]):
    rows=[r for r in P(f) if r['root']>=1002]
    print(f, 'births', len(rows))
    C=collections.Counter()
    for r in rows:
        k=int(r['kind']); i=int(r['i']); br0 = (k==0 and i==2)
        lo,hi=map(int,r['p2'][1:-1].split(',')); eVp=int(r['eVp']); nu=int(r['nu'])
        cover = (hi-lo)/(2*nu)
        C[(('br0' if br0 else 'k%d'%k), r['cls'], 'full' if lo<=64 and hi>=2*nu-64 else 'part')]+=1
    for k in sorted(C): print('  ',k,C[k])
    # pure-shift births: 0110 count and max free stretch equal before/after on the interval?
    eq=ne=0; neq=collections.Counter(); grow=collections.Counter()
    for r in rows:
        a=r['after:cnt'] if 'after:cnt' in r else None
    # parse after/before fields
    for l in open(f):
        if not l.startswith('S '): continue
        root=int(l.split()[1]);
        if root<1002: continue
        m=re.search(r'cls=(\d+).*after:cnt=(\d+) free=(\d+)@\S+ before:cnt=(\d+) free=(\d+)@\S+ glob:cnt=(\d+) free=(\d+)',l)
        cls,ca,fa,cb,fb,cg,fg=map(int,m.groups()); k=int(re.search(r'kind=(-?\d+)',l).group(1)); i=int(re.search(r' i=(\d+)',l).group(1))
        lab='br0' if (k==0 and i==2) else 'other'
        key=(lab,cls)
        if ca==cb and fa==fb: neq[(key,'same')]+=1
        else: neq[(key,'diff')]+=1
        grow[(lab,'maxfree_after-before')] = max(grow[(lab,'maxfree_after-before')], fa-fb)
        grow[(lab,'glob_maxfree')] = max(grow[(lab,'glob_maxfree')], fg)
        grow[(lab,'min_density_after')] = min(grow.get((lab,'min_density_after'),9), ca/max(1,int(re.search(r'p2=\[(\d+),(\d+)\]',l).group(2))))
    for k in sorted(neq): print('  ',k,neq[k])
    for k in sorted(grow): print('  ',k,grow[k])
    # P2 lines
    mp=[];
    for l in open(xf):
        if l.startswith('P2 '):
            d=dict(re.findall(r'(\w+)=(\S+)',l)); root=int(l.split()[1])
            if root>=1002: mp.append((int(d['mprime']),int(d['predpp']),int(d['eV']),root))
    print('  root exits after 1002:',len(mp),' min pred (eV-t):',min(p for _,p,_,_ in mp),' min actual mprime:',min(m for m,_,_,_ in mp),' fails:',sum(1 for m,p,_,_ in mp if m<p))
