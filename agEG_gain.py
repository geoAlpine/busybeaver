# agEG_gain.py — AGEG summarizer (parses agEE_fast MODE 1 output only; no machine loop)
# summarizer: per D'1, normal V-ticks per root call (G) from the preceding RET word, vs clock 4^(r+1)
import sys,re,math
fn=sys.argv[1]; init=int(sys.argv[2])
lines=open(fn).read().split('\n')
last=None; out=[]
for L in lines:
    if L.startswith('RET #'):
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L); last=(int(m.group(1)),int(m.group(2)),m.group(3).split())
    elif L.startswith('RA DP1') and last:
        r=int(re.search(r' r=(\d+)',L).group(1)); k,n,toks=last
        if k<init: continue
        digs=[]
        for t in toks:
            if t in('|','|b','$'): break
            if re.match(r'^3\.[0-3]$',t): digs.append(('3',int(t[2])))
            elif re.match(r'^D\d+\.[01]$',t): p,s=t[1:].split('.'); digs.append((int(p),int(s)))
            else: digs=None; break
        if digs is None: out.append((k,n,r,'unparsed')); continue
        # V = last maximal D3 block
        i=len(digs)
        while i>0 and digs[i-1][0]=='3': i-=1
        V=digs[i:]; pre=digs[:i]
        j=(n-1)//3; x=1<<(j-1)   # root call ticks to the first digit
        for (p,s) in pre:
            if p=='3': x=(s+x)//4
            else: jj=(p-1)//3; x=((x+1-s)//2)<<(jj-1)
        G=x
        v=sum(s<<(2*t) for t,(_,s) in enumerate(V))
        lg=math.log2(G) if G>0 else -1
        out.append((k,n,r,len(V),len(pre),round(lg-(2*r+2),2), round(math.log2(max(G-(4**len(V)-v),1))-(2*r+2),2)))
for o in out: print(*o)
