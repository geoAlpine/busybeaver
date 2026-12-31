# agEG_nform.py — AGEG summarizer (parses agEE_fast MODE 1 output only; no machine loop)
# summarizer: level-0 N formula (EG-2) vs agEE N_act (sumX.txt), for events whose climb exits inside the delivering call
import sys,re,math
fn,sumf,init=sys.argv[1],sys.argv[2],int(sys.argv[3])
nact={}
for l in open(sumf):
    w=l.split()
    if w and w[0].isdigit(): nact[int(w[1])]=int(w[-4])
# N_act column: find by header position
hdr=open(sumf).readline().split()
L=open(fn).read().split('\n'); last=None; st={'eq':0,'ne':0,'top':0}
for s in L:
    if s.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',s); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
    if s.startswith('RA DP1') and last and last[0]>=init:
        r=int(re.search(r' r=(\d+)',s).group(1)); k,n,toks=last
        digs=[];tail=''
        for q,tk in enumerate(toks):
            if tk in('|','|b','$'): tail=' '.join(toks[q:q+3]); break
            if re.match(r'^3\.[0-3]$',tk): digs.append(('3',int(tk[2])))
            else: p,ss=tk[1:].split('.'); digs.append((int(p),int(ss)))
        a=len(digs)
        while a>0 and digs[a-1][0]=='3': a-=1
        V=digs[a:]; v=sum(ss<<(2*q) for q,(_,ss) in enumerate(V))
        j=(n-1)//3 if a==0 else (digs[a-1][0]-1)//3
        if j<2: continue
        D=(1<<(j-1))-(4**r-v) if a==0 else (v-4**r)%(1<<(j-1))
        b=0; low=0; ex=None
        while b<j-1:
            if D>>b&1:
                e=b
                while e<j-1 and D>>e&1: e+=1
                if e-b==1: low+=1<<b; b=e; continue
                ex=(b,e-b); break
            b+=1
        if ex is None:
            st['top']+=1
            if a==0: print('ROOT-TOP root',k,'r',r,'N=2D+2^(j-2)=',2*D+(1<<(j-2)),'log2clock',2*r+2,'W',tail); 
            continue
        bK,LK=ex; N12=2*low+(1<<(bK-1)); N3=(1<<(bK+LK-4))-(1<<(bK-1)) if LK>=4 else 0
        ok=(nact.get(k)==N12); st['eq' if ok else 'ne']+=1
        print('root',k,'fd','root' if a==0 else 'D%d'%digs[a-1][0],'r',r,'bK',bK,'LK',LK,'N(i+ii)',N12,'EE',nact.get(k),'N(iii)',N3,'log2(N/(4^(r+1)))=%.1f'%(math.log2(N12+N3)-(2*r+2)),'N/D=%.3f'%((N12+N3)/D),'W',tail)
print(st)
