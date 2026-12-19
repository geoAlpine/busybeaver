"""agAV_lv.py (agent AV, 2026-12-19): reads agAV_ends MODE 1 output (left visits of #10) and checks the observed phase law.
Only parses C output (no machine stepping).  Usage: python3 agAV_lv.py lv.txt
Gap code -> symbols: 2 = x (cells 100), 110 = Y (10101), 12 = y (10100, a flag f at the head of a Y segment), 01 = X (110).
A left visit is  m2 x^L  [f1] Y^c1 x^e1  [f2] Y^c2 x^e2 ...  [fk] Y^ck m2   (the last Y segment is N)."""
import sys
def parse(toks):
    res=[]
    def push(s,k):
        if k<=0: return
        if res and res[-1][0]==s: res[-1][1]+=k
        else: res.append([s,k])
    buf=''
    def flush():
        nonlocal buf
        i=0
        while i<len(buf):
            if buf.startswith('110',i): push('Y',1); i+=3
            elif buf[i]=='2': push('x',1); i+=1
            elif buf.startswith('12',i): push('y',1); i+=2
            elif buf.startswith('01',i): push('X',1); i+=2
            elif buf[i]=='1': push('m',1); i+=1
            else: push('?'+buf[i],1); i+=1
        buf=''
    for t in toks:
        if t=='<H>': continue
        if '^' in t:
            w,n=t.split('^'); n=int(n)
            if w in ('2','110','12','01'):
                flush(); push({'2':'x','110':'Y','12':'y','01':'X'}[w],n); continue
            buf+=w*n
        else: buf+=t
    flush(); return res
def tup(r):
    if not r or r[0]!=['m',2]: return None
    i=1; L=0
    if i<len(r) and r[i][0]=='x': L=r[i][1]; i+=1
    segs=[]
    while i<len(r) and r[i]!=['m',2]:
        f=c=e=0
        if r[i][0]=='y': f=r[i][1]; i+=1
        if i<len(r) and r[i][0]=='Y': c=r[i][1]; i+=1
        if i<len(r) and r[i][0]=='x': e=r[i][1]; i+=1
        if f==0 and c==0 and e==0: return None
        segs.append((f,c,e))
    return L,segs
prev=None; tot=ok=0
for line in open(sys.argv[1]):
    T=line.split()[0]; t=tup(parse(line.split(':',1)[1].split()))
    if t: print(T,'L=%d'%t[0],' '.join(('f' if f else '')+'%d/%d'%(c,e) for f,c,e in t[1]))
    if t and prev and len(t[1])==len(prev[1]) and len(t[1])>2 and t[0]-prev[0]==3:
        (L,s),(pL,ps)=t,prev
        fl=[x[0] for x in ps]; lev=next((j for j in range(1,len(fl)) if fl[j]),None)
        Yt=[x[0]+x[1] for x in ps]; e=[x[2] for x in ps]
        pY=list(Yt); pY[0]-=1; pY[lev]-=1; pe=list(e); pe[lev-1]+=1
        tot+=1; ok+= (pY[:-1]==[x[0]+x[1] for x in s][:-1] and pe==[x[2] for x in s])
    prev=t
print('PHASE LAW: %d of %d single phases (dL=3, >=3 segments) agree'%(ok,tot))
