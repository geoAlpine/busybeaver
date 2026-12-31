# agFT_bmap.py (agent FT, 2027-01-01): the birth maps FT-1 (CUT), FT-2 (D1, exit at level 0), FT-3 (D1, Omega climb) as
# big-integer formulas on a parsed root word, and a checker against agEJ_rules MODE 1 output (python3 agFT_bmap.py FILE).
# No machine loop: every quantity is a closed formula (DU-2 odometer arithmetic on the few digits in front of V).
import sys
import re
WCLS={'| $':'blank','|b $':'one','| a2 $':'11','|b a1 $':'11','|b a1 .1 a2 $':'Eb','| a1 .2 a2 $':'AEb','|b .2 a2 $':'AEb',
      '| a2 .1 a1 .1 a2 $':'Ea','|b a1 .1 a1 .1 a2 $':'Ea','|b .2 a1 .1 a2 $':'AEa','| a1 .2 a1 .1 a2 $':'AEa'}
def tok(t):
    m=re.match(r'^D(\d+)\.([01])$',t)
    if m: return ('D',int(m.group(1)),int(m.group(2)))
    m=re.match(r'^3\.([0-3])$',t)
    if m: return ('3',0,int(m.group(1)))
    return None
def parse(line):
    m = re.match(r'RET #(\d+) n=(\d+) : (.*)$', line)
    k, n, toks = int(m.group(1)), int(m.group(2)), m.group(3).split()
    bar = [i for i, t in enumerate(toks) if t.startswith('|')][0]
    digs, W = [tok(t) for t in toks[:bar]], ' '.join(toks[bar:])
    ok = all(d is not None for d in digs) and W in WCLS
    r=dict(k=k,n=n,raw=m.group(3),ok=ok,W=W,Wc=WCLS.get(W),digs=digs,borrow=toks[bar]=='|b')
    if not ok: return r
    i=len(digs)
    while i>0 and digs[i-1][0]=='3': i-=1
    r['pre']=digs[:i]; r['V']=[d[2] for d in digs[i:]]; r['nu']=len(r['V'])
    r['val']=sum(s*4**j for j,s in enumerate(r['V']))
    return r
def load(fn):
    rows=[];evs=[]
    for line in open(fn):
        if line.startswith('RET'):
            r=parse(line.strip()); r['ev']=evs; evs=[]; rows.append(r)
        elif line.startswith('EV'): evs.append(line.strip()[3:])
    return rows
def walk(pre,m):
    """exponent entering each prefix digit; returns list of entering exps and e after (into V). None if a need fails"""
    e=m-1; ent=[]
    for d in pre:
        ent.append(e)
        if d[0]=='3':
            if e<2: return None
            e-=2
        else:
            j=(d[1]-1)//3
            if e<1: return None
            e+=j-2
    return ent,e
def fmt(digs):
    return ' '.join(('D%d.%d'%(d[1],d[2])) if d[0]=='D' else '3.%d'%d[2] for d in digs)

# Birth maps (FT-1 CUT, FT-2 D'1), arithmetic only: big-integer formulas applied to parsed digit lists. No machine loop.
def odo(digs,N):
    """N A-ticks on a digit list (DU-2 arithmetic; Delta pairs ('X',u,st) by DY-3).  Returns (list, carry out)."""
    out=[]
    for d in digs:
        if N==0: out.append(d); continue
        t,p,s=d
        if t=='3':
            s2=(s+N)%4; N=(s+N)//4; out.append((t,p,s2))
        elif t=='D':
            j=(p-1)//3
            s2=(s+N)%2; N=(2**(j-1))*((N+1-s)//2); out.append((t,p,s2))
        else:  # Delta pair: st 0 = 0b, 1 = 1b; absorbs at its (2-st)-th tick into D_(u+3).1, passing T_u
            u=p; need=2-s
            if N<need: out.append(('X',u,s+N)); N=0; continue
            pas = 1 if u==1 else 2**((u-1)//3-1)
            N-=need; q=u+3; j=(q-1)//3
            s2=(1+N)%2; c2=(2**(j-1))*((N+1-1)//2)
            out.append(('D',q,s2)); N=pas+c2
    return out,N
def cap(Wc,nu,val):
    if Wc in('blank','one'): return 4**nu-val,'blank'
    if Wc=='11': return 2*4**nu-val,'blank'
    if Wc=='Eb': return 2*4**nu-val,'11'
    if Wc=='AEb': return 4**nu-val,'11'
    if Wc=='Ea': return 2*4**nu-val,'1011'
    if Wc=='AEa': return 4**nu-val,'1011'
def runs(D,nb):
    r=[];b=0
    while b<nb:
        if (D>>b)&1:
            L=0
            while b+L<nb and (D>>(b+L))&1: L+=1
            r.append((b,L)); b+=L
        else: b+=1
    return r
def lowrun(D):
    L=0
    while (D>>L)&1: L+=1
    return L
def newdig(K):
    return ('3',0,0) if K==1 else ('D',3*K-2,1)
def top_finish(a,ent,k,i,word,Dhi,rootfed):
    """deficit 3i at the top (EH-1); Dhi ticks left in the top call (scaled), then the rest of the root call."""
    word,co=odo(word,Dhi)
    if co: return None,'ovf-dhi'
    if rootfed:
        return (a['n']+3-3*i, word),None
    fd=a['pre'][-1]; ef=ent[-1]; Nf=2**ef; sf=fd[2]
    tk=2*k if sf==1 else 2*k-1
    Rf=Nf-tk
    p2=fd[1]-3*i
    feed=('3',0,0) if p2==1 else ('D',p2,1)
    f2,co=odo([feed],Rf)
    word,co2=odo(word,co)
    if co2: return None,'ovf-feed'
    return (a['n']+3, a['pre'][:-1]+f2+word),None
def setup(a):
    m=(a['n']-1)//3
    w=walk(a['pre'],m)
    if w is None: return None
    ent,eV=w
    c,Wr=cap(a['Wc'],a['nu'],a['val'])
    rootfed=not a['pre']
    j=m if rootfed else (a['pre'][-1][1]-1)//3
    B=2**(j-1); k=-(-c//B); x=c-(k-1)*B; D=B-x
    return dict(m=m,ent=ent,eV=eV,c=c,Wr=Wr,rootfed=rootfed,j=j,B=B,k=k,D=D)
def birth(a):
    S=setup(a)
    if S is None: return None,'walk'
    D,Wr,nu=S['D'],S['Wr'],a['nu']
    if D%2==1:   # ---- FT-1: CUT ----
        L=lowrun(D); i=L+1; K=L-1; Dhi=D>>(L+1); s=nu+1
        if K==0:
            Y=[('3',0,3)]+[('3',0,2)]*s
            W2={'blank':'one','1011':'Eb','11':'blank'}[Wr]
            if Wr=='11': Y=Y+[('3',0,0)]
        else:
            Z=[('3',0,0)]*(s+1); W2={'blank':'blank','1011':'one','11':'11'}[Wr]
            if Wr=='1011': Z=Z+[('3',0,3)]
            Z,co=odo(Z,2**(K-1))
            Y=[newdig(K)]+Z
        r,err=top_finish(a,S['ent'],S['k'],i,Y,Dhi,S['rootfed'])
        if err: return None,err
        return (r[0],r[1],W2,'CUT f=%d'%(3*L)),None
    # ---- FT-2: D'1 ----
    Y=[('3',0,1)]+[('3',0,0)]*nu
    W2={'blank':'blank','1011':'one','11':'11'}[Wr]
    if Wr=='1011': Y=Y+[('3',0,3)]
    rr=runs(D,S['j']-1)
    ex=[(b,L) for (b,L) in rr if L>=2]
    if not ex: return None,'omega'
    b,L=ex[0]
    climb=sum(2**(bb+1) for (bb,LL) in rr if bb<b)      # z=3 steps (EC-1)
    Y,co=odo(Y,climb+2**(b-1))                        # + DY-0 on the exit frame
    if co: return None,'ovf-climb'
    i=L+1+b; Kp=L-2; mu=b+1
    if Kp==0:
        word=[('3',0,3),('D',3*mu-2,0)]+Y
    else:
        inner,co=odo([('X',3*mu-2,0)]+Y,2**(Kp-1))   # DY-1 residue-1 phase: 2^(K'-1) ticks
        if co: return None,'ovf-c3'
        word=[newdig(Kp)]+inner
    r,err=top_finish(a,S['ent'],S['k'],i,word,D>>i,S['rootfed'])
    if err: return None,err
    return (r[0],r[1],W2,'D1 S0 b=%d L=%d'%(b,L)),None
# ---------------- FT-3: D'1 with an Omega climb (levels >= 1) ----------------
def birth_omega(a, variant=0):
    S=setup(a)
    m=S['m']; ent=S['ent']; nu=a['nu']; pre=a['pre']
    tick_idx=[i for i,d in enumerate(pre) if d[0]=='D'][::-1]   # ticker 0 = last D before V
    H=len(tick_idx)
    if H==0: return None,'DY-R'
    Y=[('3',0,1)]+[('3',0,0)]*nu
    W2={'blank':'blank','1011':'one','11':'11'}[S['Wr']]
    if S['Wr']=='1011': Y=Y+[('3',0,3)]
    D=S['D']; k=S['k']
    # level-0 climb: all single runs (else not this branch)
    Wl,co=odo(Y,2*D)
    if co: return None,'ovf-c1'
    lvl=0; info=[]
    while True:
        # ticker lvl -> Omega; go to level lvl+1
        pidx=tick_idx[lvl]; p=pre[pidx][1]; jl=(p-1)//3
        dl=2**(jl-2) if jl>=2 else 0
        sl=pre[pidx][2]
        y=2*k-1+sl
        if y+2>2**ent[pidx]: return None,'IR-level'   # the Omega.0 tick (2nd carry into ticker lvl) must lie in this root call
        up=lvl+1
        lo=tick_idx[up]+1 if up<H else 0
        block=pre[lo:pidx]; sig=len(block)
        assert all(d[0]=='3' for d in block)
        w=sum(d[2]*4**t for t,d in enumerate(block))
        u=y*4**sig-w; x=u+2*4**sig
        if up<H:
            pu=pre[tick_idx[up]][1]; ju=(pu-1)//3; Bu=2**(ju-1)
        else:
            ju=m; Bu=2**(m-1)
            if x>Bu: return None,'IR'
        ku=-(-x//Bu); Du=ku*Bu-x
        # Omega.0 raw read: DY-0 sends d_l ticks into W_l
        Wl,co=odo(Wl,dl)
        if co: return None,'ovf-dy0'
        uq=p-3
        if Du%2==1:      # exit S at x_up (DY-1)
            L0=lowrun(Du); i=L0+1; K=L0-1
            if K==0:
                word=[('3',0,3)]+[('3',0,2)]*(sig+1)+[('D',uq,0) if uq>1 else ('3',0,3)]+Wl
            else:
                R=[('3',0,0)]*(sig+1)+[('X',uq,0)]+Wl
                R,co=odo(R,2**(K-1))
                if co: return None,'ovf-dy1'
                word=[newdig(K)]+R
            info.append('S@%d f=%d'%(up,3*L0))
            return finish(a,S,up,ku,i,word,Du>>i,tick_idx,W2,info)
        # exit C at x_up (DY-2)
        if sig>=1: Wl=[('3',0,1)]+[('3',0,0)]*(sig-1)+[('X',uq,0)]+Wl
        else: Wl=[('X',uq,1)]+Wl
        nb=(ju-1) if up<H else (m-1)
        rr=runs(Du,nb); ex=[(b,L) for (b,L) in rr if L>=2]
        info.append('C@%d'%up)
        if ex:
            b,L=ex[0]
            climb=sum(2**(bb+1) for (bb,LL) in rr if bb<b)
            Wl,co=odo(Wl,climb+2**(b-1))
            if co: return None,'ovf-climb'
            i=L+1+b; Kp=L-2; mu=b+1
            if Kp==0: word=[('3',0,3),('D',3*mu-2,0)]+Wl
            else:
                inner,co=odo([('X',3*mu-2,0)]+Wl,2**(Kp-1))
                if co: return None,'ovf-c3'
                word=[newdig(Kp)]+inner
            info.append('S0@%d b=%d L=%d'%(up,b,L))
            return finish(a,S,up,ku,i,word,Du>>i,tick_idx,W2,info)
        if up>=H: return None,'DY-R'
        Wl,co=odo(Wl,2*Du)
        if co: return None,'ovf-c1u'
        lvl=up; k=ku
def finish(a,S,h,kh,i,word,Dhi,tick_idx,W2,info):
    pre=a['pre']; H=len(tick_idx)
    word,co=odo(word,Dhi)
    if co: return None,'ovf-dhi'
    if h>=H:
        lo=0
        return (a['n']+3-3*i, word, W2, ' '.join(info)),None
    pidx=tick_idx[h]; fd=pre[pidx]; ef=S['ent'][pidx]; Nf=2**ef; sf=fd[2]
    tk=2*kh-1+sf; Rf=Nf-tk
    p2=fd[1]-3*i
    feed=('3',0,0) if p2==1 else ('D',p2,1)
    f2,co=odo([feed],Rf)
    word,co2=odo(word,co)
    if co2: return None,'ovf-feed'
    return (a['n']+3, pre[:pidx]+f2+word, W2, ' '.join(info)),None
def birth_all(a):
    pr,err=birth(a)
    if err=='omega': return birth_omega(a)
    return pr,err

if __name__=='__main__':
    from collections import Counter
    rows=load(sys.argv[1]); C=Counter(); shown=0; maxshow=int(sys.argv[2]) if len(sys.argv)>2 else 4
    for a,b in zip(rows,rows[1:]):
        evs=b['ev']
        if not any(e.startswith('CUT') or e.startswith('D1 ') for e in evs): continue
        typ='CUT' if evs[0].startswith('CUT') else 'D1'
        if not (a['ok'] and b['ok']): C[(typ,'unparsed')]+=1; continue
        pr,err=birth_all(a)
        if err: C[(typ,'err',err)]+=1; continue
        n2,digs,W2,desc=pr
        ok=(n2==b['n'] and fmt(digs)==fmt(b['digs']) and W2==b['Wc'])
        C[(typ,'ok' if ok else 'bad','root' if not a['pre'] else 'feed')]+=1
        if not ok and shown<maxshow:
            shown+=1
            print('#',b['k'],desc,evs); print(' A   ',a['n'],a['raw'][:250]); print(' got ',b['n'],b['raw'][:250]); print(' pred',n2,fmt(digs)[:250],W2)
    for k,v in sorted(C.items(),key=str): print(v,k)

