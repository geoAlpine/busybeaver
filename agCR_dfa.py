import sys,re
# agCR_dfa.py (agent CR, 2026-12-20): left DFAs for agCK_pds (read from the far blank side toward the head; start 0, d(0,0)=0).
# usage: python3 agCR_dfa.py win K            last K cells exactly
#        python3 agCR_dfa.py rle K C           run-length window: last K runs, run lengths capped at C (exact below C)
#        python3 agCR_dfa.py rlem K C M        as rle, but lengths >= C kept mod M (C >= M)
#        python3 agCR_dfa.py far K C Z O F1    rlem K C 4 window near the head; every run that leaves the window must fit the far
#              language 0* 1^F1 (0^z 1^o)* with z mod 4 in Z, o mod 4 in O (Z, O, F1 comma lists; F1 exact lengths), else garbage
# Output: n, then n rows "d0 d1".  State names to stderr count only.
def build(start,step):
    idx={start:0}; order=[start]; rows=[]; i=0
    while i<len(order):
        s=order[i]; r=[]
        for a in (0,1):
            t=step(s,a)
            if t not in idx: idx[t]=len(order); order.append(t)
            r.append(idx[t])
        rows.append(r); i+=1
    print(len(rows))
    for r in rows: print(*r)
    sys.stderr.write('states %d\n'%len(rows))
    import os
    if os.environ.get('NAMES'): open(os.environ['NAMES'],'w').write('\n'.join(str(i)+' '+''.join(map(str,o)) if m=='win' else str(i)+' '+str(o) for i,o in enumerate(order))+'\n')
    return order
m=sys.argv[1]
if m=='win':
    K=int(sys.argv[2])
    build((0,)*K, lambda s,a: s[1:]+(a,))
elif m=='far':
    K=int(sys.argv[2]); C=int(sys.argv[3]); Z=set(map(int,sys.argv[4].split(','))); O=set(map(int,sys.argv[5].split(','))); F1=set(map(int,sys.argv[6].split(',')))
    def cap(l): return l if l<C else C+((l-C)%4)
    def ok(r,first):
        a,l=r; l4=l%4  # cap keeps l mod 4 when C%4==0 offset handled below
        if first: return a==1 and l<C and l in F1
        return (l4 in Z) if a==0 else (l4 in O)
    def step(s,a):
        if s=='#': return '#'
        ev,w=s
        if w==() and ev==0: return (0,()) if a==0 else (0,((1,1),))
        if w[-1][0]==a: w=w[:-1]+((a,cap(w[-1][1]+1)),)
        else: w=w+((a,1),)
        if len(w)>K:
            old=w[0]; w=w[1:]
            if not ok(old,ev==0): return '#'
            ev=1
        return (ev,w)
    build((0,()),step)
elif m in('rle','rlem'):
    K=int(sys.argv[2]); C=int(sys.argv[3]); M=int(sys.argv[4]) if m=='rlem' else 0
    # state: tuple of (sym,len) runs, newest last; at most K runs; lengths capped
    def cap(l):
        if l<C: return l
        if M: return C+((l-C)%M)
        return C
    def step(s,a):
        if s==(): return () if a==0 else ((1,1),)
        if s[-1][0]==a: s=s[:-1]+((a,cap(s[-1][1]+1)),)
        else: s=s+((a,1),)
        if len(s)>K: s=s[1:]
        return s
    build((),step)
