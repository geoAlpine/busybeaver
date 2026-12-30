"""agEC_sum.py (agent EC): summarizer of agEC_tick output (no step loops).
Parses every root word (RET) into G+ digits with absolute cell positions, takes V = the last maximal block of
normal D3 digits, its odometer value val(V) = sum s_i 4^i (first digit least significant), and the II-event count at
V's first cell (= A-ticks received by V).  Checks  delta(count) == delta(val)  between consecutive root returns
with the same V (no end event in between), and prints the clock and margin data used in AGEC."""
import sys, re
def cells_of(rs):
    out=[]
    for tok in rs.split():
        if tok=='$': break
        c=tok[0]; k=int(tok[1:]); out+= [1 if c=='a' else 0]*k
    return out
def parse(c, x0):
    """c: cells of X (word after 0 1^n 0), x0 abs pos of c[0]. returns list of (name,state,pos) or None"""
    n=len(c); i=0; virt=False; D=[]
    def cv(k): return c[k] if k<n else 0
    while True:
        rest=[cv(k) for k in range(i,n)]
        if virt:
            if not any(rest): D.append(('$b',None,i+x0)); return D
            # virtual leading 1 at position i-1
            s=[1]+rest; base=i-1
        else:
            if not any(rest): D.append(('$',None,i+x0)); return D
            s=rest; base=i
        tail=''.join(map(str,s)).rstrip('0')
        for e in ('1101011','1001011','11011','10011'):
            if tail==e: D.append(('E'+e,None,base+x0)); return D
        if s[0]!=1: return None
        k=0
        while k<len(s) and s[k]==1: k+=1
        if k>=2:
            nx=k+1; nxt=s[nx] if nx<len(s) else 0
            if k==3: D.append(('3',0,base+x0)); i=base+nx; virt=False; continue
            if k==4: D.append(('3',2,base+x0)); i=base+nx; virt=True; continue
            if k%3==0: D.append(('D%d'%(k-2),1,base+x0)); i=base+nx; virt=False; continue
            if k%3==2: D.append(('W%d'%(k-2),1,base+x0)); i=base+nx; virt=False; continue
            return None
        if len(s)<2 or s[1]!=0: return None
        k2=0
        while 2+k2<len(s) and s[2+k2]==1: k2+=1
        nx=2+k2+1
        if k2==1: D.append(('3',1,base+x0)); i=base+nx; virt=False; continue
        if k2==2: D.append(('3',3,base+x0)); i=base+nx; virt=True; continue
        if k2>=4 and k2%3==1: D.append(('D%d'%k2,0,base+x0)); i=base+nx; virt=False; continue
        if k2>=3 and k2%3==0: D.append(('W%d'%k2,0,base+x0)); i=base+nx; virt=False; continue
        return None
lines=open(sys.argv[1]).read().split('\n')
prev=None; nok=nbad=0
for a,b in zip(lines,lines[1:]):
    if not a.startswith('RET '): continue
    t=int(re.search(r't=(\d+)',a).group(1))
    rs=a.split('R:')[1]; c=cells_of(rs)
    m=re.match(r'CNT P=(-?\d+) end=(-?\d+):(.*)',b); P=int(m.group(1)); cnt={int(u):int(v) for u,v in (z.split(':') for z in m.group(3).split())}
    nn=0
    while c[1+nn]==1: nn+=1
    X=c[2+nn:]; x0=P+2+nn+2   # R starts at abs P+2 with 0 1^n 0
    D=parse(X,x0)
    if D is None: print('NOPARSE',t); prev=None; continue
    # V: last maximal block of plain D3 digits
    k=len(D)-1
    while k>0 and D[k-1][0]=='3' and D[k-1][1] is not None: k-=1
    V=D[k:-1]; val=sum(s*4**i for i,(nm,s,p) in enumerate(V)); xV=V[0][2] if V else None
    feeder=D[k-1][0]+'.'+str(D[k-1][1]) if k>0 else 'root'
    ct=cnt.get(xV-3,0) if xV is not None else 0   # an A-tick on the digit at x is the II event at x-3 (checked below)
    tag=''
    if prev and prev[1]==xV and prev[3]==len(V):
        d1=ct-prev[2]; d2=val-prev[4]
        ok = d1==d2
        nok+=ok; nbad+= (not ok); tag='dcnt=%d dval=%d %s'%(d1,d2,'OK' if ok else 'MISMATCH')
    print('RET t=%d n=%d |V|=%d feeder=%s val=%d clock=%d xV=%s cnt=%d %s  %s'%(t,nn,len(V),feeder,val,4**len(V)-val,xV,ct,tag,' '.join(nm+('' if s is None else '.%d'%s) for nm,s,p in D)))
    prev=(t,xV,ct,len(V),val)
print('CHECK ok',nok,'mismatch',nbad)
