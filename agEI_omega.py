# (agEI_omega.py) # agEI omega.py -- summarizer only: parses agEH_fast MODE 1 output (no machine loop).
# For each post-INIT D'1: reconstruct the normal-run level structure at the overflow tick from the root word at
# the call start (pure arithmetic on the RET line), predict the RB cascade, compare with the observed RBs.
import sys,re
fn=sys.argv[1]; init=int(sys.argv[2]); verbose=len(sys.argv)>3
def parse(toks):
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); d.append((int(p),int(s)))
        else: return None,None
    return d,' '.join(toks[len(d):])
L=open(fn).read().split('\n'); last=None; ev=None; out=[]
for s in L:
    if s.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',s); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
        if ev is not None: ev['nret']+=1
    elif s.startswith('RA') and ev is not None and ev['own'] is None and ev['nret']==0 and not s.startswith('RA DP1'):
        ev['otherRA']=True
    if s.startswith('RA DP1') and last and last[0]>=init:
        if ev: out.append(ev)
        r=int(re.search(r' r=(\d+)',s).group(1)); ev=dict(root=last[0],n=last[1],toks=last[2],r=r,rbs=[],own=None,nret=0)
    elif s.startswith('RB ') and ev is not None and ev['own'] is None:
        dv=int(re.search(r'dV=(\d+)',s).group(1)); ex=re.search(r'exit=(\w+)',s)
        g=lambda k:(lambda m:int(m.group(1)) if m else None)(re.search(r' %s=(-?\d+)'%k,s))
        ev['rbs'].append((s.split()[1],g('j'),ex.group(1) if ex else '',g('sigma'),g('f'),dv,ev['nret']))
    elif s.startswith('OWNRET') and ev is not None and ev['own'] is None:
        g=dict(re.findall(r'(\w+)=(\d+)',s)); ev['own']={k:int(v) for k,v in g.items()}; ev['ownret_nret']=ev['nret']
if ev: out.append(ev)

def runs(D,width):
    o=[];b=0
    while b<width:
        if D>>b&1:
            e=b
            while e<width and D>>e&1: e+=1
            o.append((b,e-b)); b=e
        else: b+=1
    return o

def levels(d,n):
    """ticker list from the bottom: each entry (j, B, state, sigma_above, w_above) ; top = root"""
    a=len(d)
    while a>0 and d[a-1][0]=='3': a-=1
    V=d[a:]; tick=[]  # tickers from level 0 up
    i=a-1
    while i>=0:
        p,s=d[i]; # D_p ticker
        k=i-1; blk=[]
        while k>=0 and d[k][0]=='3': blk.append(d[k][1]); k-=1
        blk=blk[::-1]  # left to right
        tick.append(dict(j=(p-1)//3,state=s,sig=len(blk),w=sum(x<<(2*q) for q,x in enumerate(blk)),idx=i))
        i=k
    tick.append(dict(j=(n-1)//3,state=None,sig=0,w=0,idx=-1))  # root
    return a,V,tick

def G_of(d,n,a):
    x=1<<((n-1)//3-1)
    for (p,ss) in d[:a]: x=(ss+x)//4 if p=='3' else ((x+1-ss)//2)<<((p-1)//3-1)
    return x

def predict(tick,c):
    """tick[0] = feeder (level 0 ticker).  c = 1-based V-tick index of the overflow in the root call.
    returns predicted RB list and the per-level info"""
    info=[]; pred=[]
    # absolute index at level 0 (V-ticks)
    pos=c; h=0
    while True:
        T=tick[h]; B=1<<(T['j']-1) if T['j']>=1 else 1
        if T['state'] is None:  # root
            Dh=B-pos
            info.append(dict(h=h,j=T['j'],root=True,x=pos,D=Dh)); 
            return pred,info,'rootlevel'
        k=(pos+B-1)//B; Dh=k*B-pos
        lev=dict(h=h,j=T['j'],x=pos,D=Dh,k=k)
        info.append(lev)
        if h>0:
            # the tick x_h is the Omega.0 tick: exit type by parity of D_h
            if Dh%2==1:
                rr=runs(Dh,T['j']-1); L0=rr[0][1] if rr and rr[0][0]==0 else 0
                pred.append(('DY0',None,'S',tick[h-1+1-1]['sig'] if False else None,3*L0)); lev['exit']='S'; lev['L0']=L0
                return pred,info,'S@%d'%h
            pred.append(('DY0','C'))
        rr=runs(Dh,T['j']-1) if T['j']>=2 else []
        ex=None
        for (b,ln) in rr:
            if ln==1: pred.append(('DW3',3*b-1))
            else: ex=(b,ln); break
        if ex:
            pred.append(('DY0',3*ex[0]-1,'S',None,3*ex[1]-3)); lev['exit']='S0'; lev['run']=ex
            return pred,info,'S0@%d'%h
        # Omega at this ticker: next level
        U=tick[h+1]
        y=2*k-1+T['state']
        u=y*(4**T['sig'])-T['w']
        xnext=u+2*(4**T['sig'])
        lev['y']=y; lev['u']=u
        pred.append(('OMEGA',max(3*T['j']-4,0),None))
        pos=xnext; h+=1
        if U['state'] is None:
            BR=1<<(U['j']-1)
            if pos>BR: return pred,info,'beyond-root'
            Dh=BR-pos; info.append(dict(h=h,j=U['j'],root=True,x=pos,D=Dh))
            if Dh%2==1:
                rr=runs(Dh,U['j']-1); L0=rr[0][1]
                pred.append(('DY0',None,'S',None,3*L0)); info[-1]['exit']='S'; return pred,info,'S@root'
            pred.append(('DY0','C'))
            rr=runs(Dh,U['j']-1)
            for (b,ln) in rr:
                if ln==1: pred.append(('DW3',3*b-1))
                else: pred.append(('DY0',3*b-1,'S',None,3*ln-3)); return pred,info,'S0@root'
            return pred,info,'DYR'

def obs_norm(rbs):
    o=[]
    for (typ,j,ex,sg,f,dv,nr) in rbs:
        o.append((typ,j,ex,sg,f))
    return o

def compare(pred,obs):
    # flatten pred into comparable tuples
    P=[];i=0
    while i<len(pred):
        p=pred[i]
        if p[0]=='DW3': P.append(('DW3',p[1],'',None,None))
        elif p[0]=='OMEGA':
            nxt=pred[i+1] if i+1<len(pred) else None
            if nxt and nxt[0]=='DY0' and len(nxt)==2: P.append(('DY0',p[1],'C',p[2],None)); i+=1
            elif nxt and nxt[0]=='DY0': P.append(('DY0',p[1],'S',p[2],nxt[4])); i+=1
            else: P.append(('DY0',p[1],'?',p[2],None))
        elif p[0]=='DY0' and len(p)==5: P.append(('DY0',p[1],'S',None,p[4]))
        i+=1
    ok=len(P)==len(obs)
    if ok:
        for a,b in zip(P,obs):
            if a[0]!=b[0] or a[1]!=b[1]: ok=False
            if a[2] not in ('','?') and a[2]!=b[2]: ok=False
            if a[3] is not None and a[3]!=b[3]: ok=False
            if a[4] is not None and a[4]!=b[4]: ok=False
    return ok,P

res={}
rows=[]
for e in out:
    d,W=parse(e['toks'])
    if d is None: res['unparsed']=res.get('unparsed',0)+1; continue
    a,V,tick=levels(d,e['n'])
    if len(V)!=e['r']: res['V!=r']=res.get('V!=r',0)+1; continue
    if a==0: res['rootfed']=res.get('rootfed',0)+1; continue
    v=sum(ss<<(2*q) for q,(_,ss) in enumerate(V)); G=G_of(d,e['n'],a)
    obs=obs_norm(e['rbs'])
    cands=[]
    for c in (4**len(V)-v, 2*4**len(V)-v):
        pred,info,kind=predict(tick,c)
        ok,P=compare(pred,obs)
        cands.append((ok,c,kind,info,P))
    WT={'|':'0','|b':'0','| a2':'11','|b a1':'11','|b a1 .1 a2':'Eb','|b .2 a2':'AEb','| a1 .2 a2':'AEb','|b a1 .1 a1 .1 a2':'Ea','|b .2 a1 .1 a2':'AEa','| a2 .1 a1 .1 a2':'Ea'}
    wk=WT.get(W[:-2].strip() if W.endswith('$') else W,'?')
    wi=1 if wk in ('11','Eb','Ea') else 0
    if wk=='?': res['Wunknown']=res.get('Wunknown',0)+1
    good=[cands[wi]] if cands[wi][0] else []
    if cands[0][2].startswith('S0@0') and cands[1][2].startswith('S0@0'): good=[]
    kind0=cands[0][2]
    if kind0.startswith('S0@0'): res['lvl0exit']=res.get('lvl0exit',0)+1; continue
    if not good:
        res['nomatch']=res.get('nomatch',0)+1
        if verbose: print('NOMATCH root',e['root'],'W',W,'obs',obs,'\n   c1',cands[0][2],cands[0][4],'\n   c2',cands[1][2],cands[1][4])
        continue
    ok,c,kind,info,P=good[0]
    amb=len(good)==2 and good[0][1]!=good[1][1]
    res['match']=res.get('match',0)+1
    if amb: res['ambiguous_c']=res.get('ambiguous_c',0)+1
    Nf=e['own']['dV']-1 if e['own'] else None
    rows.append(dict(root=e['root'],r=e['r'],W=W,c=c,which=('c1' if c==cands[0][1] else 'c2'),amb=amb,G=G,Rem=G-c,N=Nf,kind=kind,info=info,tick=tick,nret=e.get('ownret_nret'),own=e['own']))
print(res)
import pickle; pickle.dump(rows,open(sys.argv[1].split('/')[-1]+'.omega.pkl','wb'))
for x in rows:
    lv=' | '.join('h%d j%d sig%s D%d'%(i['h'],i['j'],x['tick'][i['h']]['sig'] if i['h']<len(x['tick']) else '-',i['D']) for i in x['info'])
    print('root %d r %d %s %s kind %s N %s Rem %d G %d log2(Rem/(N+1)) %.1f  :: %s'%(x['root'],x['r'],x['which'],'AMB' if x['amb'] else '',x['kind'],x['N'],x['Rem'],x['G'],(x['Rem'].bit_length()-(x['N']+1).bit_length()) if x['N'] is not None else -1,lv[:300]))
