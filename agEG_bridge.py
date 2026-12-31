# agEG_bridge.py — AGEG summarizer (parses agEE_fast MODE 1 output only; no machine loop)
# summarizer: N_act (agEE) vs G (normal V-ticks per root call, exact odometer transfer from the RET word)
import sys,re,math
fn,sumf,init=sys.argv[1],sys.argv[2],int(sys.argv[3])
nact={int(l.split()[1]):int(l.split()[-4]) for l in open(sumf) if l.split() and l.split()[0].isdigit()}
last=None; rows=[]
for s in open(fn):
    if s.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',s.rstrip()); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
    if s.startswith('RA DP1') and last and last[0]>=init:
        r=int(re.search(r' r=(\d+)',s).group(1)); k,n,toks=last; digs=[]
        for tk in toks:
            if tk in('|','|b','$'): break
            if tk.startswith('3.'): digs.append(('3',int(tk[2])))
            else: p,ss=tk[1:].split('.'); digs.append((int(p),int(ss)))
        a=len(digs)
        while a>0 and digs[a-1][0]=='3': a-=1
        x=1<<((n-1)//3-1)
        for (p,ss) in digs[:a]:
            x=(ss+x)//4 if p=='3' else ((x+1-ss)//2)<<((p-1)//3-1)
        N=nact[k]; rows.append((k,r,a,N,x, (math.log2(N+1)-math.log2(x)) ))
w=max(rows,key=lambda t:t[5])
print('events',len(rows),' max log2((N_act+1)/G) = %.2f at root %d r %d N_act %d G 2^%.1f'%(w[5],w[0],w[1],w[3],math.log2(w[4])))
print('sorted top 6:',[(t[0],t[3],round(t[5],2)) for t in sorted(rows,key=lambda t:-t[5])[:6]])
