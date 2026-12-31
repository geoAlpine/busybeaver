# agEI ledger.py -- summarizer only (no machine loop): reads omega.py's reconstruction (pickle of parsed C output)
# and evaluates the exact level ledger of an Omega-exit window: an integer model of the level words W_h
# (block value, ticker state normal/Delta), fed with the climb's tick counts (EG-1, EC-1/2/3, DY-0/1/2/3).
import sys,pickle
def runs(D,width):
    o=[];b=0
    while b<width:
        if D>>b&1:
            e=b
            while e<width and D>>e&1: e+=1
            o.append((b,e-b)); b=e
        else: b+=1
    return o
class Lev:
    def __init__(s,sig,bv,tk,j,tstate): s.sig=sig; s.bv=bv; s.tk=tk; s.j=j; s.ts=tstate  # tk: 'N' normal (ts=0/1) or 'D' Delta (ts='0b'/'1b')
def send(W,l,t,acc):
    if t==0: return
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
    if out: send(W,l-1,out,acc)
def C3of(b,L):
    if L<4: return 0
    return (1<<(b+L-4))-(1<<(b-1))
def ledger(x):
    info=x['info']; tick=x['tick']
    W=[None]; acc=[0]; delta=[]
    D0=info[0]['D']; j0=info[0]['j']
    acc[0]+=2*D0
    h=1
    while True:
        jprev=info[h-1]['j']
        if jprev>=2: send(W,h-1,1<<(jprev-2),acc)
        lv=info[h]; Dh=lv['D']; jh=lv['j']
        sig=tick[h-1]['sig']
        W.append(None)
        if Dh%2==1:
            rr=runs(Dh,jh-1); L0=rr[0][1]; K=L0-1
            W[h]=Lev(sig+1,0,'D',jprev,'0b')
            send(W,h,(1<<(K-1)) if K>=1 else 0,acc)
            return acc[0],'S@%d'%h
        if sig>=1: W[h]=Lev(sig,1,'D',jprev,'0b')
        else: W[h]=Lev(0,0,'D',jprev,'1b')
        rr=runs(Dh,jh-1) if jh>=2 else []
        for (b,Ln) in rr:
            if Ln==1: send(W,h,1<<(b+1),acc)
            else:
                send(W,h,1<<(b-1),acc); send(W,h,C3of(b,Ln),acc)
                return acc[0],'S0@%d'%h
        h+=1
        if h>=len(info): return None,'DYR'
for fn in sys.argv[1:]:
    rows=pickle.load(open(fn,'rb')); ok=bad=0
    for x in rows:
        pr,k=ledger(x)
        if pr==x['N']: ok+=1
        else:
            bad+=1; print('MISMATCH root',x['root'],'pred',pr,'meas',x['N'],k,x['kind'],[(i['h'],i['j'],i['D']) for i in x['info']],[t['sig'] for t in x['tick']])
    print(fn,'ledger exact:',ok,'mismatch',bad)
