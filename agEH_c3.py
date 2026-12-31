# agEH_c3.py (agent EH) -- summarizer only: parses agEH_fast MODE 1 output (no machine loop).
# For every post-INIT D'1: the RB cascade, the OWNRET line (owner's early return after the last S exit), the measured
# C3 (ticks to V between the last RB and the owner's return) and N_full = dV at OWNRET - 1, against AGEG EG-2's
# prediction 2*D_low + 2^(bK-1) + C3 for level-0 exits, and against the clock 4^(r+1)-1 and G (normal V-ticks/root call).
import sys,re,math
fn=sys.argv[1]; init=int(sys.argv[2])
L=open(fn).read().split('\n')
last=None; ev=None; out=[]
def parse(toks):
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',int(t[2])))
        elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); d.append((int(p),int(s)))
        else: return None
    return d
for s in L:
    if s.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',s); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
        if ev is not None: ev['nret']+=1
    elif s.startswith('RA DP1') and last and last[0]>=init:
        if ev: out.append(ev)
        r=int(re.search(r' r=(\d+)',s).group(1)); ev=dict(root=last[0],n=last[1],toks=last[2],r=r,rbs=[],own=None,nret=0)
    elif s.startswith('RB ') and ev is not None and ev['own'] is None:
        dv=int(re.search(r'dV=(\d+)',s).group(1)); ex=re.search(r'exit=(\w+)',s)
        ev['rbs'].append((s.split()[1],ex.group(1) if ex else '',dv))
    elif s.startswith('OWNRET') and ev is not None and ev['own'] is None:
        g=dict(re.findall(r'(\w+)=(\d+)',s)); ev['own']={k:int(v) for k,v in g.items()}
if ev: out.append(ev)
st={'lvl0':0,'lvl0_ok':0,'lvl0_bad':0,'noown':0}; worst=(1e9,None); worstG=(-1e9,None)
for e in out:
    d=parse(e['toks']); r=e['r']
    if d is None: st['noown']+=0; continue
    a=len(d)
    while a>0 and d[a-1][0]=='3': a-=1
    V=d[a:]; v=sum(ss<<(2*q) for q,(_,ss) in enumerate(V))
    x=1<<((e['n']-1)//3-1)
    for (p,ss) in d[:a]: x=(ss+x)//4 if p=='3' else ((x+1-ss)//2)<<((p-1)//3-1)
    G=x
    j=(e['n']-1)//3 if a==0 else (d[a-1][0]-1)//3
    pred=None
    if j>=2 and len(V)==r:
        D=(1<<(j-1))-(4**r-v) if a==0 else (v-4**r)%(1<<(j-1))
        b=0; low=0; exi=None
        while b<j-1:
            if D>>b&1:
                q=b
                while q<j-1 and D>>q&1: q+=1
                if q-b==1: low+=1<<b; b=q; continue
                exi=(b,q-b); break
            b+=1
        if exi:
            bK,LK=exi; C3p=(1<<(bK+LK-4))-(1<<(bK-1)) if LK>=4 else 0
            pred=(2*low+(1<<(bK-1)),C3p)
    own=e['own']
    if own is None: st['noown']+=1; print('NO OWNRET root',e['root'],'r',r,'rbs',e['rbs']); continue
    lastdv=e['rbs'][-1][2] if e['rbs'] else 1
    Nf=own['dV']-1; C3=own['C3']
    clock=4**(r+1)-1
    mg=math.log2(clock)-math.log2(Nf+1)
    if mg<worst[0]: worst=(mg,e['root'],r,Nf)
    gg=math.log2(Nf+1)-math.log2(G) if G>0 else 99
    if gg>worstG[0]: worstG=(gg,e['root'],r,Nf,G)
    if pred and len(e['rbs'])>=1 and all(t[0]=='DW3' for t in e['rbs'][:-1]):
        st['lvl0']+=1
        ok=(lastdv-1==pred[0] and C3==pred[1] and own['C3m']==0 and own['C3p']==0)
        st['lvl0_ok' if ok else 'lvl0_bad']+=1
        print('LVL0 root %d r %d fd %s  N12 pred %d meas %d   C3 pred %d meas %d (nbr %d %d)  %s'%(e['root'],r,'root' if a==0 else 'D%d'%d[a-1][0],pred[0],lastdv-1,pred[1],C3,own['C3m'],own['C3p'],'OK' if ok else 'BAD'))
    elif C3 or own['C3m'] or own['C3p']:
        print('OTHER root %d r %d C3 %d (nbr %d %d) N_full %d cascade %s'%(e['root'],r,C3,own['C3m'],own['C3p'],Nf,' '.join(t[0]+':'+t[1] for t in e['rbs'])))
print(st,' events',len(out))
print('min log2(clock/(N_full+1)) = %.1f at root %d r %d N_full %d'%worst)
print('max log2((N_full+1)/G) = %.2f at root %d r %d N_full %d G %d'%worstG)
