# agEH_trans.py (agent EH) -- summarizer only: parses agEE_fast / agEH_fast MODE 1 output; no machine loop
# summarizer only: reads agEE_fast MODE 1 output; per root call: Phi before/after, events, n change, word change
import sys,re
fn=sys.argv[1]; init=int(sys.argv[2])
def parse(toks):
    digs=[];i=0
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): digs.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); digs.append((int(p),int(s)))
        else: return None,None
    rest=' '.join(toks[len(digs):])
    return digs,rest
def kap(d): return sum(2 if p=='3' else 2-(p-1)//3 for p,s in d)
prev=None; ev=[]
for L in open(fn):
    if L.startswith('RA ') or L.startswith('RB '):
        w=L.split(); s=w[0]+':'+w[1]
        for k in ('r','f','face','below0','base','j','e','exit','sigma','top1'):
            m=re.search(r' %s=(\w+)'%k,L)
            if m: s+=' %s=%s'%(k,m.group(1))
        ev.append(s)
    if not L.startswith('RET #'): continue
    m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n,toks=int(m.group(1)),int(m.group(2)),m.group(3).split()
    d,rest=parse(toks)
    cur=(k,n,d,rest)
    if prev and prev[2] is not None and d is not None and k>init and prev[1]>=4:
        j0=(prev[1]-1)//3; j1=(n-1)//3
        ph0=j0-1-kap(prev[2]); ph1=j1-1-kap(d)
        a=len(prev[2]);
        while a>0 and prev[2][a-1][0]=='3': a-=1
        b=len(d)
        while b>0 and d[b-1][0]=='3': b-=1
        print('CALL %d n %d->%d dn=%d Phi %d->%d dPhi=%d |V| %d->%d pre %d->%d W [%s]->[%s] EV %s'%(k-1,prev[1],n,n-prev[1],ph0,ph1,ph1-ph0,len(prev[2])-a,len(d)-b,a,b,prev[3],rest,' ; '.join(ev) if ev else '-'))
    prev=cur; ev=[]
