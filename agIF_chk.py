# agIF_chk.py (agent IF, 2027-01-02) -- text only: composes the rc3-checked rules of agIF_sched.rule into the schedule lemma S(k).
# No machine step is simulated here: every move is one rule of the file (found by matching its P window against the current
# content); an out-call of a prefix transducer is the oracle "the suffix returns D" (the induction hypothesis).
# Checks, for k = 1..K: the base calls, the prefix cycles, the fronts, the recursions of the call counts, the closed forms of the
# final contents, and the E1 exit shapes at the U cut; and compares with the C runs (agIF_call outputs f_*.txt, uf_*.txt) for k <= 6.
import re,sys,os
PL=os.environ.get('CHK_PLANT','')      # planted errors for the checker itself: WO, S7, RULE
K=int(sys.argv[1]) if len(sys.argv)>1 else 12
T={'4L':'0111','4H':'0101','6H':'010111','6L':'011111','8L':'01111111'}
S={6:'011101101010101',7:'010101101010101',8:'011101001010101'}
def c(ws): return ''.join(T[w] for w in ws.split())
# ---- rules
R=[]; cur=None
for l in open('agIF_sched.rule'):
    f=l.split()
    if not f: continue
    if f[0]=='RULE': cur={'name':f[1]}; R.append(cur)
    elif f[0] in ('P','Q') and cur is not None:
        st=f[1]; i=f.index('|'); cur[f[0]]=(st,f[2:i],f[i+1:])
R=[r for r in R if r['name'].startswith('IF_') and r['name']!='IF_BW2']
def inst(toks,m):
    o=''
    for t in toks:
        if '^' in t: w,e=t.split('^'); o+=w*(m if e=='m' else int(e))
        else: o+=t
    return o
def concrete(r,m=None):
    if r['name']=='IF_UC0_f24S':
        if m is None: return None
    (ps,pl,pr),(qs,ql,qr)=r['P'],r['Q']; return (ps,inst(pl,m),inst(pr,m),qs,inst(ql,m),inst(qr,m))
RC=[concrete(r) for r in R if r['name']!='IF_UC0_f24S']
if PL=='RULE':   # corrupt one cell of one rule's Q (the checker must then fail to compose)
    j=[i for i,x in enumerate(RC) if x[0]=='E' and len(x[5])>20][0]; x=list(RC[j]); x[5]=x[5][:-1]+('0' if x[5][-1]=='1' else '1'); RC[j]=tuple(x)
F24=[r for r in R if r['name']=='IF_UC0_f24S'][0]
used={}
def step(state,head,C,m=None,ends=(0,)):
    """apply the first rule whose P matches (state, head, window content C); returns (state, head, C) or None"""
    cand=RC+([concrete(F24,m)] if m is not None else [])
    for x in cand:
        ps,pl,pr,qs,ql,qr=x
        if ps!=state or len(pl)!=head: continue
        n=len(pl)+len(pr)
        if C[:n]!=pl+pr: continue
        if len(ql) not in ends: continue     # a rule must end on the left cell or on the level's out-cell
        used[x]=1
        return qs,len(ql),ql+qr+C[n:]
    return None
def call(C,m=None,w=None,oracle=False):
    """one input call E onto cell 0 (window index 1; index 0 = the left cell 1). With oracle: a move onto index w+1 in state E
    is an out-call answered D.  Returns (exit state, C, outs, list of A-positions)"""
    st,h=('E',1); outs=0
    while True:
        r=step(st,h,C,m,(0,w+1) if oracle else (0,))
        if r is None: raise SystemExit('NO RULE at state %s head %d : %s'%(st,h,C[:80]))
        st,h,C=r
        if h==0: return st,C,outs
        if oracle and h==w+1 and st=='E': outs+=1; st,h='D',w; continue
        raise SystemExit('rule ended inside the window?')
def iso(X):
    C='1'+X+'0'*40; n=0
    while True:
        st,C,_=call(C); n+=1
        if st!='D': return n,st,C[1:].rstrip('0')
def cycle(P):
    """normal mode of prefix P under the oracle: returns (cycle length, list of (input call, out index))"""
    C='1'+P; w=len(P); outs=[]; i=0
    while True:
        i+=1; st,h=('E',1)
        while True:
            r=step(st,h,C,None,(0,w+1)); assert r, 'no rule in cycle: %s %d %s call %d'%(st,h,C,i)
            st,h,C=r
            if h==w+1 and st=='E': outs.append(i); st,h='D',w; continue
            if h==0: break
        assert st=='D'
        if C=='1'+P: return i,outs
        assert i<10000
def front(P,r,Fpre,m=None):
    """the r-th out-call of the cycle returns A; Y's content starts with Fpre. Returns (input call of the A-return within the
    cycle, number of further input calls, final window (cells of P and Fpre))"""
    C='1'+P; w=len(P); got=0; i=0
    while True:
        i+=1; st,h=('E',1)
        while True:
            x=step(st,h,C,None,(0,w+1)); st,h,C=x
            if h==w+1 and st=='E':
                got+=1
                if got==r: break
                st,h='D',w; continue
            if h==0: break
        if got==r: break
    C=C+Fpre; st,h='A',w; n=0
    while True:
        x=step(st,h,C,m)
        if x is None: raise SystemExit('NO RULE in front (%s head %d)'%(st,h))
        st,h,C=x
        if h==0:
            if st=='A': return i,n,C[1:]
            assert st=='D'; n+=1; st,h='E',1
ok=True
def chk(b,msg):
    global ok
    if not b: ok=False; print('FAIL',msg)
# ---- closed forms
WO='11101110101011111'; BO=c('4L 4H 6H')
if PL=='WO': WO='11101110101011101'
if PL=='S7': S[7]='010101101010111'
def FO(k): return WO+BO*(k-1)+S[6]
def SO(k): return c('6L 4H'+' 4L 6H 4H'*(k-1))+S[7]
def SE(k): return c('4H 4L 6H'+' 4L 4H 6H'*(k-1))+S[6]
U=c('4H 4L 6H 4H')
def Qg(g): return U+'0111'*g
def first(X,rule):   # Sigma after its first call, with the first-call rule
    st,C,_=call('1'+X+'0'*8); assert st=='D'; return C[1:len(X)+1]
PO=c('6L 4H 4L'); PE=c('4H 4L 6H')
# ---- O, cluster level
n1,st,F1=iso(SO(1)); chk(n1==23 and st=='A' and F1==FO(1),'O base')
cyc,outs=cycle(PO); chk((cyc,outs)==(4,[4]),'PO cycle %s'%((cyc,outs),))
iA,nf,Wn=front(PO,1,FO(1)[:14])
print('O: base M(1)=%d; P_O cycle %d, out-calls at %s; front: A-return at input call %d, then %d calls; window %s'%(n1,cyc,outs,iA,nf,Wn))
M={1:n1}
for k in range(2,K+1):
    chk(SO(k)==PO+first(SO(k-1),'FC_O'),'O split k=%d'%k)
    chk(FO(k-1)[:14]==FO(1)[:14],'O prefix k=%d'%k)
    q=M[k-1]-1-1            # Y's entries 1..M(k-1)-1; the last one is the A-return: q full cycles before it (o = 1)
    M[k]=cyc*q+iA+nf
    chk(FO(k)==Wn+FO(k-1)[14:],'O final k=%d'%k)
    chk(M[k]==26*4**(k-1)-3,'O count k=%d'%k)
MO=M
# ---- E, cluster level
n1,st,FE1=iso(SE(1)); chk(n1==56 and st=='A','E base')
cyc,outs=cycle(PE); chk((cyc,outs)==(8,[3,3]),'PE cycle')
iA2,nf2,Wn2=front(PE,1,FE1[:28])
FE={1:FE1}; FE[2]=Wn2+FE1[28:]
AE=FE[2][:28]
iA,nf,Wn=front(PE,1,AE)
print('E: base M(1)=%d; P_E cycle %d, out-calls at %s; front k=2: call %d +%d; front k>=3: call %d +%d; window %s'%(n1,cyc,outs,iA2,nf2,iA,nf,Wn))
DE=Wn[len(PE)+28-14:][:14] if False else None
M={1:n1}
for k in range(2,K+1):
    chk(SE(k)==PE+first(SE(k-1),'FC_E'),'E split k=%d'%k)
    nY=M[k-1]-1; chk(nY%2==1,'E parity k=%d'%k)   # the A-return is the first out-call of a pair (r = 1)
    q=(nY-1)//2
    if k==2: M[k]=cyc*q+iA2+nf2
    else:
        chk(FE[k-1][:28]==AE,'E prefix k=%d'%k); FE[k]=Wn+FE[k-1][28:]; M[k]=cyc*q+iA+nf
    chk(3*M[k]==184*4**(k-1)-16,'E count k=%d'%k)
ME=M
# closed form of F_E: A_E D^(k-2) R_E
D=Wn[28:42]; RE=FE[2][28:]
for k in range(2,K+1): chk(FE[k]==AE+D*(k-2)+RE,'E closed form k=%d'%k)
chk(Wn==AE+D,'E window = A_E D')
# ---- compare with the C runs (isolated suffix, plain TM) for k <= 6
for k in range(1,7):
    for kind,MM,FF in (('O',MO,FO),('E',ME,None)):
        t=open('f_%s%d.txt'%(kind,k)).read(); m=int(re.search(r'SUM calls=(\d+) lastexit=A',t).group(1)); fin=re.search(r'FINAL (\S+)',t).group(1)
        chk(m==MM[k],'C count %s%d'%(kind,k)); chk(fin==(FO(k) if kind=='O' else FE[k]),'C final %s%d'%(kind,k))
# ---- U level: quiet (g = 4) and join (g = 1) over O_k; quiet (g = 4) over E_k; collapse (g = 0) over O_k
res={}
def ulevel(tag,g,Fk,L,ks,nextw,nz,mk=None,Mk=None):
    P=Qg(g); cyc,outs=cycle(P); chk(len(outs)==1,'%s one out per cycle'%tag)
    for k in ks:
        Fpre=Fk(k)[:L] if L else Fk(k)+'00000'
        iA,nf,Wn=front(P,1,Fpre,mk(k) if mk else None)
        fin=(Wn+Fk(k)[L:]) if L else Wn.rstrip('0')
        V=cyc*(Mk[k]-1)+iA+nf       # Sigma_k's calls 1..M(k)-1 return D, call M(k) returns A (it is out-call number M(k))
        e=c(nextw(k))+S[nz]
        chk(e.endswith(fin[14:]),'%s E1 shape k=%d'%(tag,k))
        res[(tag,k)]=(V,fin)
        try:
            t=open('uf_%s.txt'%(tag[0]+str(k)+tag[1])).read(); m=int(re.search(r'SUM calls=(\d+)',t).group(1)); f2=re.search(r'FINAL (\S+)',t).group(1)
            chk(m==V and f2==fin,'%s vs C k=%d'%(tag,k))
        except FileNotFoundError: pass
    print('%s: Q_%d cycle %d, out at call %s; k=%s: V = %s'%(tag,g,cyc,outs,ks[0],[res[(tag,k)][0] for k in ks][:6]))
Ek=lambda k:'4H 4L 6H'+' 4L 4H 6H'*(k-1)
Ok=lambda k:'6L 4H'+' 4L 6H 4H'*(k-1)
ks=list(range(1,K+1))
ulevel('Oq',4,FO,14,ks,lambda k:'4H 4L 6H 4H 4L 4L '+Ek(k),6,Mk=MO)
ulevel('Oj',1,FO,14,ks,lambda k:Ek(k+1),6,Mk=MO)
ulevel('Eq',4,lambda k:FE[k],28,ks,lambda k:'4H 4L 6H 4H 4L 4L 4L 4L '+Ok(k),7,Mk=ME)
ulevel('Oc',0,FO,0,list(range(3,K+1)),lambda k:'4H 4L 4H 4L 8L 4L 4H 6L'+' 4L 4L 6L'*(k-2),8,mk=lambda k:k-3,Mk=MO)
ulevel('Oc',0,FO,0,[2],lambda k:'4H 4L 4H 4L 8L 4L 4H 6L',8,Mk=MO)
# ---- the failure block: isolated E-call epochs from the plain start contents (B1, B3 at u+1; B2 at u)
for nm,X,nn in (('B1','0101110101010101110101011101111111011111101110101010',310),('B2','010101010111010111010101110111011111110101011011101110111101010',786),('B3','01110101110101010101110101110101011101010101010101110101101010',6767)):
    n,st,F=iso(X); chk(n==nn and st=='A','%s calls'%nm); print('%s: %d E-calls, the last returns A; final %s'%(nm,n,F))
print('concrete IF rules used: %d of %d; IF_UC0_f24S used for m = 0..%d'%(len([x for x in used if x in RC]),len(RC),K-3))
print('ALL OK' if ok else 'SOME CHECK FAILED', 'K=%d'%K)
