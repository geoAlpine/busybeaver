# agFZ_an.py (agent FZ): text summary of agFZ_iter.sh output (no machine loop). usage: agFZ_an.py it.txt w.txt
import re,sys
L=open(sys.argv[1]).read().split('\n'); W={}
for l in open(sys.argv[2]):
    p=l.split(); W[int(p[0][2:])]=p[1:]
W[206]=open('W206_300.txt').read().split()
sig='4L 4L 4H 4L 6H 4H 4H 4L 6H 4H 6L 4H'.split()
ep={}
for l in L:
    m=re.match(r'a=(\d+) blk=(\d)/(\d) end:\[(.*?)\] curk=\[(.*?)\] first:\[(.*?)\] ngbad=(\d+) hv=(\d+) esbad=(\d+) misaligned=(\d+)',l)
    if m: ep[int(m.group(1))]=m.groups()[1:]
nz={206:7}
for a,g in ep.items():
    k=re.search(r'k=(\d+)',g[2]); nz[a+1]=int(k.group(1)) if k else None
fails=[a for a,g in ep.items() if g[0]=='1' and g[1]!='1']
print('epochs',min(ep),'..',max(ep),'n=',len(ep),' failure blocks start at',fails)
for a in fails:
    print(' block',a,[ (a+i, ep[a+i][3].strip(), ep[a+i][4], 'ngbad=%s'%ep[a+i][5], ep[a+i][2].strip()) for i in range(int(ep[a][1])) if a+i in ep])
trig=[a for a in sorted(W) if a in nz and W[a][-12:]==sig and nz[a]==7]
print('epochs whose W_a ends with sigma12 and nz=7:',trig)
print('any hv/esbad/misaligned != 0:',[a for a,g in ep.items() if g[6]!='0' or g[7]!='0' or g[8]!='0'])
norm=[a for a,g in ep.items() if g[1]=='1']
Vs=[(float(re.search(r'V=([0-9.]+)',ep[a][2]).group(1)),a) for a in norm]
print('single-epoch blocks:',len(norm),' max V_end',max(Vs),' nz at ends:',{k:sum(1 for a in norm if nz[a+1]==k) for k in range(3,10)})
print('starts k/hf (all epochs):',{s:sum(1 for g in ep.values() if g[4]==s) for s in set(g[4] for g in ep.values())})
print('nz sequence:',' '.join('%d:%s'%(a,nz[a]) for a in sorted(nz)))
