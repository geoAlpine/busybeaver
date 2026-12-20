import sys
# agCK_left3.py (agent CK, 2026-12-20): aligned left DFA for agCK_pds / agCK_wit3.
# usage: python3 agCK_left3.py J [CAP] > l.dfa   (state names go to states.txt)
# aligned left DFA: alignment from the first 1; keeps the last J full 3-cell chunks exactly and the partial (0..2 cells);
# a chunk that falls out of the window must be a digit x11, else garbage.  Optional cap on #digits (CAP, 0 = none).
J=int(sys.argv[1]); CAP=int(sys.argv[2]) if len(sys.argv)>2 else 0
G='#'
def step(s,a):
    if s==G: return G
    if s=='Z': return 'Z' if a=='0' else ((),'1',1)
    ch,pa,c=s; pa=pa+a
    if len(pa)==3:
        ch=ch+(pa,); pa=''
        if len(ch)>J:
            old=ch[0]; ch=ch[1:]
            if old[1:]!='11': return G
            c=min(c+1,CAP) if CAP else 1
    return (ch,pa,c)
idx={'Z':0}; order=['Z']; rows=[]
i=0
while i<len(order):
    s=order[i]; r=[]
    for a in '01':
        t=step(s,a)
        if t not in idx: idx[t]=len(order); order.append(t)
        r.append(idx[t])
    rows.append(r); i+=1
print(len(rows))
for r in rows: print(*r)
def nm(s):
    if s in ('Z',G): return s
    ch,pa,c=s; return '|'.join(ch)+'.'+pa+(':%d'%c if CAP else '')
open('states.txt','w').write('\n'.join(nm(s) for s in order))
sys.stderr.write('states %d\n'%len(rows))
