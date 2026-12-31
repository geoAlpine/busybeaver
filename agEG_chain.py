# agEG_chain.py — AGEG summarizer (parses agEE_fast MODE 1 output only; no machine loop)
# summarizer: predict the level-0 climb from the binary runs of D (Lemma EG-1) and compare with the RB lines of agEE_fast
import sys,re
fn=sys.argv[1]; init=int(sys.argv[2])
L=open(fn).read().split('\n'); i=0; last=None; res={'match':0,'mismatch':0,'skip':0}; shown=0
def runs(D,width):
    out=[];b=0
    while b<width:
        if D>>b&1:
            e=b
            while e<width and D>>e&1: e+=1
            out.append((b,e-b)); b=e
        else: b+=1
    return out
while i<len(L):
    s=L[i]
    if s.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',s); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
    if s.startswith('RA DP1') and last and last[0]>=init:
        r=int(re.search(r' r=(\d+)',s).group(1)); k,n,toks=last
        rbs=[]; t=i+1
        while t<len(L) and not L[t].startswith('RET') and not L[t].startswith('RA'):
            if L[t].startswith('RB '):
                w=L[t].split(); typ=w[1]; jr=int(re.search(r' j=(-?\d+)',L[t]).group(1))
                ex=re.search(r'exit=(\w+)',L[t]); f=re.search(r' f=(\d+)',L[t])
                rbs.append((typ,jr,ex.group(1) if ex else '', int(f.group(1)) if f else None))
            t+=1
        digs=[]
        for tk in toks:
            if tk in('|','|b','$'): break
            if re.match(r'^3\.[0-3]$',tk): digs.append(('3',int(tk[2])))
            elif re.match(r'^D\d+\.[01]$',tk): p,ss=tk[1:].split('.'); digs.append((int(p),int(ss)))
            else: digs=None;break
        if not digs: res['skip']+=1; i+=1; continue
        a=len(digs)
        while a>0 and digs[a-1][0]=='3': a-=1
        V=digs[a:]
        if len(V)!=r: res['skip']+=1; i+=1; continue
        v=sum(ss<<(2*q) for q,(_,ss) in enumerate(V))
        if a==0: j=(n-1)//3; D=(1<<(j-1))-(4**r-v)
        else:
            p=digs[a-1][0]; j=(p-1)//3
            pass
            D=(v-4**r)%(1<<(j-1)) if j>=2 else 0
        if D<0: res['skip']+=1; i+=1; continue
        rr=runs(D,j-1) if j>=2 else []; pred=[]
        for (b,ln) in rr:
            if ln==1: pred.append(('DW3',3*b-1,'',None))
            else: pred.append(('DY0',3*b-1,'S',3*ln-3)); break
        else:
            pred.append(('DY0',max(3*j-4,0),'ROOT' if a==0 else '?',None))
        obs=rbs[:len(pred)]
        ok=all(o[0]==p_[0] and o[1]==p_[1] and (p_[2] in('','?') or o[2]==p_[2]) and (p_[3] is None or o[3]==p_[3]) for o,p_ in zip(obs,pred)) and len(obs)==len(pred)
        res['match' if ok else 'mismatch']+=1
        if (not ok or len(pred)>3) and shown<12:
            shown+=1; print('root',k,'n',n,'r',r,'feeder','root' if a==0 else 'D%d'%digs[a-1][0],'D bits',bin(D)[2:][-60:]); print('  pred',pred[:16]); print('  obs ',rbs[:16]); print('  ',ok)
    i+=1
print(res)
