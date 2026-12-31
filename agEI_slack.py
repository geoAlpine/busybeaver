# agEI slack.py -- summarizer only (no machine loop): per-level slack recursion of the Omega-exit window
# (A_l actual ticks into W_l, R_l normal ticks into W_l over the span to the end of the exit-level call) from omega.py's pickle
import sys,pickle
import os; exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'agEI_ledger.py')).read().split("for fn in sys.argv")[0])
def analyse(x):
    info=x['info']; tick=x['tick']; hs=len(info)
    # find exit level and type by replaying the ledger structure
    # recompute A_l by running the ledger but recording ticks into each W_l
    rec={}
    global send
    W=[None]; acc=[0]
    tot=[0]*(hs+2)
    def snd(W,l,t,acc):
        if t==0: return
        tot[l]+=t
        if l==0: acc[0]+=t; return
        L=W[l]; M=4**L.sig
        c=(L.bv+t)//M; L.bv=(L.bv+t)%M
        full=1<<(L.j-1); half=1<<(L.j-2) if L.j>=2 else 1
        out=0
        while c>0 and L.tk=='D':
            if L.ts=='0b': L.ts='1b'; c-=1
            else: L.tk='N'; L.ts=1; out+=half; c-=1
        if c>0:
            p=(c//2) if L.ts==1 else (c+1)//2
            L.ts=(L.ts+c)%2; out+=p*full
        if out: snd(W,l-1,out,acc)
    D0=info[0]['D']; snd(W,0,2*D0,acc)
    h=1; ex=None
    while True:
        jprev=info[h-1]['j']
        if jprev>=2: snd(W,h-1,1<<(jprev-2),acc)
        lv=info[h]; Dh=lv['D']; jh=lv['j']; sig=tick[h-1]['sig']; W.append(None)
        if Dh%2==1:
            rr=runs(Dh,jh-1); K=rr[0][1]-1
            W[h]=Lev(sig+1,0,'D',jprev,'0b'); snd(W,h,(1<<(K-1)) if K>=1 else 0,acc); ex=('S',h); break
        W[h]=Lev(sig,1,'D',jprev,'0b') if sig>=1 else Lev(0,0,'D',jprev,'1b')
        rr=runs(Dh,jh-1) if jh>=2 else []; done=False
        for (b,Ln) in rr:
            if Ln==1: snd(W,h,1<<(b+1),acc)
            else: snd(W,h,1<<(b-1),acc); snd(W,h,C3of(b,Ln),acc); ex=('S0',h); done=True; break
        if done: break
        h+=1
    hst=ex[1]
    # normal R_l over the span to the end of the exit-level call
    R=[0]*(hst+1); R[hst]=info[hst]['D']
    for l in range(hst-1,-1,-1):
        B=1<<(info[l]['j']-1); m=2*4**tick[l]['sig']
        R[l]=info[l]['D']+B*(1+R[l+1]//m)
    A=tot[:hst+1]
    S=[R[l]-A[l] for l in range(hst+1)]
    flags=[]
    for l in range(hst):
        j=info[l]['j']; D=info[l]['D']
        flags.append(1 if (j>=2 and D>>(j-2)&1) else 0)
    return ex,A,R,S,flags
for fn in sys.argv[1:]:
    rows=pickle.load(open(fn,'rb'))
    neg=0; tot0=0; minS0=None; pos_bitset=0; samecall=0; beyond=0
    for x in rows:
        ex,A,R,S,fl=analyse(x)
        assert x["N"] is None or A[0]==x["N"], (x["root"],A[0],x["N"])
        tot0+=1
        if S[0]<=0: neg+=1
        if any(fl): pos_bitset+=1; print('BITSET root',x['root'],'ex',ex,'flags',fl,'S',S,'m',[2*4**x['tick'][l]['sig'] for l in range(ex[1])],'D',[i['D'] for i in x['info']][:ex[1]+1])
        if min(S)<=0: print('NONPOS root',x['root'],ex,'S',S,'A',A,'R',[r if r<10**12 else 'big' for r in R])
        # is x_{h*} inside the current root call?  Rem_* = R[0];  Rem(x) = x['Rem']
        if R[0]<=x['Rem']: samecall+=1
        else: beyond+=1; print('BEYOND root',x['root'],'R0',R[0],'Rem',x['Rem'],'N',x['N'],'r',x['r'],'G',x['G'])
    print(fn,'events',tot0,'S0<=0:',neg,'events with a pass-through level having bit j-2 of D set:',pos_bitset,'Rem*<=Rem(x):',samecall,'beyond:',beyond)
# ---- span to the end of the root call: R^root_l = I_l - x_l (I_l = normal intake of W_l in the root call)
print('--- root-call span')
for fn in sys.argv[1:]:
    rows=pickle.load(open(fn,'rb')); st={'ev':0,'star_fail':0,'S0>=1':0,'inroot':0}
    for x in rows:
        ex,A,R,S,fl=analyse(x); hst=ex[1]; info=x['info']; tick=x['tick']
        # intakes: I at the top ticker level from the root
        n=x['tick'][-1]['j']; Ilev={}
        # walk from the root down: intake into W_l for l = len(tick)-1 ... 0
        top=len(tick)-1; Iin=1<<(tick[top]['j']-1)   # ticks the root sends to W_top
        Ilev[top]=Iin
        for l in range(top,0,-1):
            T=tick[l-1]; M=4**T['sig']; car=Iin//M if Iin>=M else None
            if car is None: Iin=None; break
            # ticker l-1 state at root start
            s=T['state']; p=(car//2) if s==1 else (car+1)//2
            Iin=p*(1<<(T['j']-1)); Ilev[l-1]=Iin
        if Iin is None: print('inexact',x['root']); continue
        Rr=[Ilev[l]-info[l]['x'] for l in range(hst+1)]
        st['ev']+=1
        if all(r>=0 for r in Rr): st['inroot']+=1
        assert Rr[0]==x['Rem'], (x['root'],Rr[0],x['Rem'])
        Sr=[Rr[l]-A[l] for l in range(hst+1)]
        if Sr[0]>=1: st['S0>=1']+=1
        for l in range(hst):
            j=info[l]['j']; D=info[l]['D']; m=2*4**tick[l]['sig']
            bit=(j>=2 and D>>(j-2)&1)
            if bit and not (Rr[l+1]//m >= (A[l+1]+1)//m+1 or (info[l+1]['D']%2==0 and A[l+1]+1>=m)):
                st['star_fail']+=1; print('STARFAIL root',x['root'],'l',l)
        if min(Sr)<1: print('S^root<1 root',x['root'],'S',Sr,'R',Rr,'A',A)
    print(fn,st)
