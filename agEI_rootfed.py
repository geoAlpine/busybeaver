# agEI rootfed.py -- summarizer only (no machine loop): root-fed D'1 events: D = G - c and its top bits,
# and the fill level / Phi* at the segment start (previous RA call's end), from agEH_fast/agEE_fast MODE 1 output.
import sys,re
fn=sys.argv[1]; init=int(sys.argv[2])
WT={'|':'0','|b':'0','| a2':'11','|b a1':'11','|b a1 .1 a2':'Eb','|b .2 a2':'AEb','| a1 .2 a2':'AEb','|b a1 .1 a1 .1 a2':'Ea','|b .2 a1 .1 a2':'AEa','| a2 .1 a1 .1 a2':'Ea'}
def parse(toks):
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); d.append((int(p),int(s)))
        else: return None,None
    W=' '.join(toks[len(d):]); W=W[:-2].strip() if W.endswith('$') else W
    return d,WT.get(W,'?')
rets=[];ras={}
for L in open(fn):
    if L.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); rets.append((int(m.group(1)),int(m.group(2)),m.group(3).split()))
    elif L.startswith('RA ') and rets: ras.setdefault(rets[-1][0],[]).append('CUT0' if (L.split()[1]=='CUT' and ' r=0 ' in L) else L.split()[1])
def state(k,n,toks):
    d,w=parse(toks)
    if d is None or n<4: return None
    a=len(d)
    while a>0 and d[a-1][0]=='3': a-=1
    V=d[a:]; nu=len(V); v=sum(s<<(2*q) for q,(_,s) in enumerate(V))
    if w in('Ea','AEa'): v+=(2 if w=='Ea' else 3)<<(2*nu); nu+=1
    x=1<<((n-1)//3-1)
    for (p,s) in d[:a]: x=(s+x)//4 if p=='3' else ((x+1-s)//2)<<((p-1)//3-1)
    import math
    phis=math.log2(x)-2*nu
    return dict(a=a,nu=nu,v=v,G=x,phis=phis,w=w,absorb=1 if w in('11','Eb') else 0)
idx={k:i for i,(k,n,t) in enumerate(rets)}
for i,(k,n,toks) in enumerate(rets):
    if k<init or 'DP1' not in ras.get(k,[]): continue
    st=state(k,n,toks)
    if st is None or st['a']!=0: continue
    # segment start: last previous return after an RA call (not EXT-only)
    j=i-1
    while j>0 and not any(t in('DP1','CUT') for t in ras.get(rets[j][0],[])): j-=1
    s0=state(*rets[j+1]) if j+1<i else st
    aa=1 if st['w'] in ('11','Eb') else 0
    c=((1+aa)<<(2*st['nu']))-st['v']; D=st['G']-c
    top=D/st['G'] if st['G'] else 0
    u0=s0['v']/(1<<(2*s0['nu'])) if s0 else None
    print('root %d nu %d Phi*_s %+.0f a %d  D/G %.4f  seg-start #%d Phi*_0 %+.0f u0 %.4g  u0<2^Phi*_0: %s  W0 %s'%(k,st['nu'],st['phis'],aa,top,rets[j+1][0],s0['phis'],u0,u0<2**s0['phis'],s0['w']))
