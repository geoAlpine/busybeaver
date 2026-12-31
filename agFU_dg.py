import sys,re
from fractions import Fraction as F
def pv(s):
    ip,fp=s.split('.'); v=F(int(ip))
    for i,ch in enumerate(fp):
        if ch=='1': v+=F(1,2**(i+1))
    return v
rows=[]
for line in open(sys.argv[1]):
    if line.startswith('FUVS a='):
        d=dict(re.findall(r'(\w+)=(\S+)',line.split(' eat ')[0]))
        e=None
        if ' eat ' in line:
            m=re.search(r'eat k=(\d+) c=(\d+) w=(\S+)',line); e=(int(m.group(1)),int(m.group(2)),m.group(3))
        rows.append((int(d['a']),int(d['h']),int(d['zb']),pv(d['Vb']),int(d['Lc1']),e,int(d['ovf'])))
    if line.startswith('EPOCH'): rows.append(None)
tab={}; bad=0
for i,r in enumerate(rows):
    if r is None or r[1]!=2: continue
    j=i+1
    while j<len(rows) and rows[j] is not None and rows[j][1]!=2: j+=1
    if j>=len(rows) or rows[j] is None: continue
    a,h,zb,V,L1,e,o=r; V2,L2,o2=rows[j][3],rows[j][4],rows[j][6]
    if o or o2: bad+=1; continue
    D=(V2-V)/F(2)**L1; g=F(2)**(L2-L1)
    tab.setdefault(e,{}).setdefault((D,g),0); tab[e][(D,g)]+=1
print("skipped",bad)
for k in sorted(tab): print(k, [(str(D),str(g),n) for (D,g),n in sorted(tab[k].items())])
