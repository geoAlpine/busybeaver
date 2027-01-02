#!/usr/bin/env python3
# agHR_an.py (agent HR): text only. Reads agHR_seg outputs (HRS/HRL/HRW/HRG lines, FVW words) of one real epoch and of the
# matching truncated epochs; prints the common suffix, G(T0) and the exact margins at the cuts near the left end o.
import sys, gzip, re
from fractions import Fraction as F
def opn(p): return gzip.open(p,'rt',errors='replace') if p.endswith('.gz') else open(p,errors='replace')
def lcs(a,b):
    n=0
    while n<len(a) and n<len(b) and a[-1-n]==b[-1-n]: n+=1
    return n
def load(p):
    R={'HRS':[], 'HRL':{}, 'HRW':{}, 'HRG':{}, 'FVW':{}, 'HRE':None}
    for ln in opn(p):
        if ln.startswith('HRS a='):
            d=dict(kv.split('=',1) for kv in ln.split()[1:] )
            R['HRS'].append(d)
        elif ln.startswith('HRL ') or ln.startswith('HRW '):
            h,t=ln.split(':',1); f=dict(kv.split('=') for kv in h.split()[1:]); m=int(f['m'])
            tag=ln[:3]
            if m not in R[tag]: R[tag][m]=(int(f['n']),t.split())
            if tag=='HRL': R['HRS'][-1]['L']=t.split()
        elif ln.startswith('HRG '):
            f=dict(kv.split('=') for kv in ln.split()[1:]); R['HRG'][int(f['m'])]=(int(f['sg']),float(f['log2G']))
        elif ln.startswith('FVW a='):
            h,t=ln.split(':',1); a=int(h.split()[1][2:]); R['FVW'][a]=(int(re.search(r'nz=(\d+)',h).group(1)),t.split())
        elif ln.startswith('HRE '): R['HRE']=ln.split()
    return R
def wt(tok): return int(tok[:-1])//2-3
def P(tok): return 1<<((int(tok[:-1])-4)//2)
def margin_calls(toks, q):
    """created word toks (left to right, toks[0] at o); cut y = left end of toks[q] (q tokens between o and y).
    Minimal number of calls at o that make one call onto y (batch formula: X calls into a token with bit b (G0: b=1)
    give P*ceil(X/2) (b=1) or P*floor(X/2) (b=0) calls to the right)."""
    need=1
    for i in range(q-1,-1,-1):
        t=toks[i]; p=P(t); b=1 if t[-1]=='H' else 0
        car=-(-need//p); need=2*car-b
    return need
def Gcurve(R):
    """G(s) = V_end - V(s) at every HRS line s (exact at stored HRG snapshots; in between by adding the exact-ish
    increments D*2^Lc1prev back from the next stored one). Returns list of (m, log2 G) per HRS line."""
    S=R['HRS']; import math
    out=[None]*len(S)
    # anchor: G at a stored snapshot m (first HRS line with that m is the stored one)
    first={}
    for i,d in enumerate(S):
        m=int(d['m'])
        if m not in first: first[m]=i
    Gexact={first[m]:v for m,v in R['HRG'].items() if m in first}
    # walk backwards: G(i) = G(i+1) + dV(i+1), dV(i+1) = V(i+1)-V(i) = D_{i+1} 2^{Lc1_i}
    cur=None
    for i in range(len(S)-1,-1,-1):
        if i in Gexact:
            sg,lg=Gexact[i]; cur = F(0) if sg==0 else F(2)**int(math.floor(lg)) * F(2**(lg-math.floor(lg))) * sg
        elif cur is not None and i+1<len(S):
            D=F(S[i+1]['D']); Lp=int(S[i]['Lc1']); cur = cur + D*(F(2)**Lp)
        out[i]=cur
    return out
def eats(R):
    """aggregate HRS lines per eaten token: for each m, from the first line with m to the first line with m-1.
    returns list of dict(m, k, c, w, D (= dV / c_1 at the first line with m), e (= tokens added - 1), Lc1)"""
    S=R['HRS']; first={}
    for i,d in enumerate(S):
        m=int(d['m'])
        if m not in first: first[m]=i
    out=[]
    for m in sorted(first,reverse=True):
        if m-1 not in first: continue
        i0,i1=first[m],first[m-1]
        L0=int(S[i0]['Lc1']); dV=F(0)
        for i in range(i0+1,i1+1):
            dV+=F(S[i]['D'])*F(2)**int(S[i-1]['Lc1'])
        k,c,w=S[i0]['tm'].split('/')
        out.append(dict(m=m,k=int(k),c=int(c),w=int(w),D=dV/F(2)**L0,e=int(S[i1]['n'])-int(S[i0]['n'])-1,Lc1=L0,dL=int(S[i1]['Lc1'])-L0))
    return out
if __name__=='__main__' and sys.argv[1]=='eats':
    R=load(sys.argv[2]); E=eats(R); from collections import Counter
    C=Counter((x['w'],x['c'],float(x['D']),x['e'],x['dL']) for x in E)
    print('eat steps',len(E)); 
    for k,v in sorted(C.items()): print('w=%d c=%d D=%g e=%d dL=%d : %d'%(k+(v,)))
    print('min e',min(x['e'] for x in E),'max D/P',max(float(x['D'])/2**x['k'] for x in E), 'min D', min(float(x['D']) for x in E))
import math
def l2(x):
    if x<=0: return float('-inf')
    n,d=x.numerator,x.denominator; return math.log2(n)-math.log2(d) if n.bit_length()<1000 and d.bit_length()<1000 else (n.bit_length()-d.bit_length()+math.log2((n>>max(0,n.bit_length()-60))/(1<<min(60,n.bit_length())))-math.log2((d>>max(0,d.bit_length()-60))/(1<<min(60,d.bit_length()))))
def safe_cut(R,m0,Gc=None):
    """T0 = first bottom call with m <= m0. Returns (i0, n_created, Lc1, log2 G, q*, list of (q, robust, log2 M))
    q* = least q with a robust boundary (left token width >= 6) and M(q) > G."""
    S=R['HRS']; Gc=Gc or Gcurve(R)
    i0=next(i for i,d in enumerate(S) if int(d['m'])<=m0)
    while Gc[i0] is None and i0<len(S)-1: i0+=1
    while 'L' not in S[i0] and int(S[i0]['m']) not in R['HRW']: i0+=1
    d=S[i0]; toks=d.get('L') or R['HRW'][int(d['m'])][1][:48]; Lc1=int(d['Lc1']); lg=l2(Gc[i0]) if Gc[i0]>0 else float('-inf')
    prof=[]; qs=None
    for q in range(1,len(toks)):
        need=margin_calls(toks,q); lm=math.log2(need)+Lc1; rob=int(toks[q-1][:-1])>=6
        prof.append((q,rob,lm))
        if qs is None and rob and lm>lg: qs=q
    return i0,int(d['n']),Lc1,lg,qs,prof,int(d['m'])
if __name__=='__main__' and sys.argv[1]=='cut':
    R=load(sys.argv[2]); Gc=Gcurve(R)
    for m0 in map(int,sys.argv[3:]):
        i0,n,Lc1,lg,qs,prof,m=safe_cut(R,m0,Gc)
        print('m0=%d line=%d m=%d ncreated=%d Lc1=%d log2G=%.3f log2(G/c_o)=%.3f q*=%s -> guaranteed suffix %s'%(m0,i0,m,n,Lc1,lg,lg-Lc1,qs,(n-qs) if qs else None))
        print('   ', ' '.join('%d%s:%.1f'%(q,'r' if r else '',lm-Lc1) for q,r,lm in prof[:14]), '|', ' '.join(R['HRS'][i0]['L'][:14]))
if __name__=='__main__' and sys.argv[1]=='slope':
    # every snapshot whose HRL is known: log2(G/c_o), q*, gain in tokens = (n_created - q*) - (eaten so far)
    R=load(sys.argv[2]); Gc=Gcurve(R); S=R['HRS']; nW=int(S[0]['m'])
    rows=[]; seen=set()
    for i,d in enumerate(S):
        m=int(d['m'])
        if m in seen or 'L' not in d or Gc[i] is None: continue
        seen.add(m); toks=d['L']; Lc1=int(d['Lc1']); lg=l2(Gc[i]); qs=None
        for q in range(1,len(toks)):
            if int(toks[q-1][:-1])>=6 and math.log2(margin_calls(toks,q))+Lc1>lg: qs=q; break
        rows.append((m,int(d['n']),Lc1,lg-Lc1,qs))
    slope=[r for r in rows if r[3]<20]
    print('snapshots',len(rows),'on the slope (G/c_o<2^20):',len(slope),' m range',min(r[0] for r in slope),max(r[0] for r in slope))
    print('max log2(G/c_o) on slope %.3f; q* hist'%max(r[3] for r in slope), sorted(__import__('collections').Counter(r[4] for r in slope).items(), key=lambda x:(x[0] is None, x[0] or 0)))
    print('guaranteed - eaten (token gain) min/max:',min(r[1]-r[4]-(nW-r[0]) for r in slope if r[4]),max(r[1]-r[4]-(nW-r[0]) for r in slope if r[4]))
    bad=[r for r in rows if r[3]>=20]
    if bad: print('first off-slope snapshot m=%d Lc1=%d log2(G/c_o)=%.1f'%(max(bad)[0],max(bad)[2],max(bad)[3]))
if __name__=='__main__' and sys.argv[1]=='bins':
    R=load(sys.argv[2]); Gc=Gcurve(R); S=R['HRS']; nW=int(S[0]['m']); B=int(sys.argv[3]) if len(sys.argv)>3 else 100
    seen=set(); bins={}
    for i,d in enumerate(S):
        m=int(d['m'])
        if m in seen or 'L' not in d or Gc[i] is None: continue
        seen.add(m); toks=d['L']; Lc1=int(d['Lc1']); lg=l2(Gc[i]); qs=None
        for q in range(1,len(toks)):
            if int(toks[q-1][:-1])>=6 and math.log2(margin_calls(toks,q))+Lc1>lg: qs=q; break
        b=(nW-m)//B; x=bins.setdefault(b,[0,-1e9,0,0,1e9])
        x[0]+=1; x[1]=max(x[1],lg-Lc1); x[2]=max(x[2],qs if qs else 99); x[3]+=(qs if qs else 99); x[4]=min(x[4],(int(d['n'])-(qs or 99))-(nW-m))
    print('eaten-depth bin | snaps | max log2(G/c_o) | max q* | mean q* | min (guaranteed - eaten)')
    for b in sorted(bins): x=bins[b]; print('%5d-%5d %4d %8.2f %3d %6.2f %5d'%(b*B,b*B+B-1,x[0],x[1],x[2],x[3]/x[0],x[4]))
if __name__=='__main__' and sys.argv[1]=='slope2':
    # snapshots with the created left weight at least 10 binary orders above the phase-3 deposit height h (log2 G at m=0)
    import collections
    for f in sys.argv[2:]:
        R=load(f); Gc=Gcurve(R); S=R['HRS']; h=R['HRG'][0][1]; seen=set(); rows=[]
        for i,d in enumerate(S):
            m=int(d['m'])
            if m in seen or 'L' not in d or Gc[i] is None: continue
            seen.add(m); Lc1=int(d['Lc1'])
            if Lc1 < h+10 or len(d['L'])<48: continue
            toks=d['L']; lg=l2(Gc[i]); qs=None
            for q in range(1,len(toks)):
                if int(toks[q-1][:-1])>=6 and math.log2(margin_calls(toks,q))+Lc1>lg: qs=q; break
            rows.append((lg-Lc1,qs if qs else 99))
        qv=[r[1] for r in rows]; qv.sort()
        print('%-20s h=%.2f snapshots=%d  max log2(G/c_o)=%.2f  q*: mean %.2f median %d p90 %d max %d  (none within 48: %d)'%(f,h,len(rows),max(r[0] for r in rows),sum(qv)/len(qv),qv[len(qv)//2],qv[int(.9*len(qv))],qv[-1],qv.count(99)))
