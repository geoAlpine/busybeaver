# agent DE 2026-12-20: builds the DFA text for agDE templates (text only, no machine steps).
# DC's 16-state DFA (agDC_F08_zig.tpl) with state 8 ("anything left of the marker") replaced by a language
#   reversed(S) (L_high digits read leftward: 0101|1111)* (left end: e | 01 | 111) 0*
# S = the fixed block between L_high and the marker, in tape order (default: the 2.07e6..9.2e6 block).
import sys, itertools
S = sys.argv[1] if len(sys.argv) > 1 else '11111111101111110101111111110101010111111111111'
ENDS = sys.argv[2].split(',') if len(sys.argv) > 2 else ['', '01', '111']
base = [(0,0,0),(1,1,0),(0,0,3),(0,6,4),(0,0,5),(0,0,2),(0,0,7),(0,2,8),None,(0,14,10),(0,0,11),(0,12,12),(0,0,9),(0,0,0),(0,0,15),(0,1,0)]
# NFA for (0101|1111)* E 0*  ; states: ('d',i,w) inside digit word w at pos i ; ('e',k,i) ; 'z'
digits = ['0101', '1111']
def eps(st):
    out = set(st)
    for s in st:
        if s == 'D':
            for e in ENDS:
                out.add(('e', e, 0) if e else 'Z')
    for s in list(out):
        if isinstance(s, tuple) and s[0] == 'e' and s[2] == len(s[1]): out.add('Z')
    return frozenset(out)
def step(st, b):
    nx = set()
    for s in st:
        if s == 'D':
            for w in digits:
                if w[0] == str(b): nx.add('D' if len(w) == 1 else ('d', w, 1))
        elif s == 'Z':
            if b == 0: nx.add('Z')
        elif s[0] == 'd':
            w, i = s[1], s[2]
            if w[i] == str(b): nx.add('D' if i + 1 == len(w) else ('d', w, i + 1))
        elif s[0] == 'e':
            e, i = s[1], s[2]
            if i < len(e) and e[i] == str(b): nx.add(('e', e, i + 1))
    return eps(nx)
rows = {}
n0 = 16
chain = [8] + list(range(n0, n0 + len(S) - 1))   # chain[i] = state before reading S reversed char i
start = eps({'D'})
dmap = {start: n0 + len(S) - 1}
todo = [start]; ds = {}
nxt = n0 + len(S)
while todo:
    st = todo.pop(); r = []
    for b in (0, 1):
        t = step(st, b)
        if not t: r.append(0); continue
        if t not in dmap: dmap[t] = nxt; nxt += 1; todo.append(t)
        r.append(dmap[t])
    ds[dmap[st]] = (1 if 'Z' in st else 0, r[0], r[1])
Sr = S[::-1]
for i, c in enumerate(Sr):
    q = chain[i]; to = chain[i + 1] if i + 1 < len(Sr) else dmap[start]
    rows[q] = (0, to if c == '0' else 0, to if c == '1' else 0)
rows.update(ds)
# right extension (agent DE): read rightward from a cell inside S: rest of S, then the marker 1101, then (0101)*, then DC's right state 9
RCHAIN = len(sys.argv) > 3 and sys.argv[3] == 'R'
if RCHAIN:
    def reps(st):
        out = set(st)
        for x in list(out):
            if x == ('m', 4): out.add(('z', 0))
        for x in list(out):
            if x == ('z', 0): out.add(('dc', 9))
        return frozenset(out)
    def rstep(st, b):
        nx = set()
        for x in st:
            if x[0] == 'm' and x[1] < 4 and '1101'[x[1]] == str(b): nx.add(('m', x[1] + 1))
            elif x[0] == 'z':
                if '0101'[x[1]] == str(b): nx.add(('z', (x[1] + 1) % 4))
            elif x[0] == 'dc':
                t = base[x[1]][1 + b]
                if t: nx.add(('dc', t))
        return reps(nx)
    r0 = reps({('m', 0)})
    rmap = {}; todo = [r0]; rrows = {}
    def rid(st):
        global nxt
        if st in rmap: return rmap[st]
        if len(st) == 1 and next(iter(st))[0] == 'dc': return next(iter(st))[1]
        rmap[st] = nxt; nxt += 1; todo.append(st); return rmap[st]
    rchain0 = nxt; nxt += len(S)
    rid(r0)
    while todo:
        st = todo.pop(); r = []
        for b in (0, 1):
            t = rstep(st, b); r.append(rid(t) if t else 0)
        rrows[rmap[st]] = (1 if any(x[0] == 'dc' and base[x[1]][0] for x in st) else 0, r[0], r[1])
    for i, ch in enumerate(S):
        q = rchain0 + i; to = rchain0 + i + 1 if i + 1 < len(S) else rmap[r0]
        rrows[q] = (0, to if ch == '0' else 0, to if ch == '1' else 0)
    rows.update(rrows)
    print('# right chain: S[0] read at state %d, marker entry %d' % (rchain0, rmap[r0]))
N = nxt
Dq = dmap[start]
def reachD(q):
    seen = {q}; st = [q]
    while st:
        x = st.pop()
        if x == Dq: return True
        for y in rows[x][1:]:
            if y and y not in seen: seen.add(y); st.append(y)
    return False
ends = [dmap[t] for t in dmap if dmap[t] != Dq and not reachD(dmap[t])]   # the carry has passed the last digit: L_high overflow
print('# left-end states (no digit can follow): ' + ' '.join(map(str, sorted(ends))))
stops = [dmap[t] for t in dmap if 'Z' in t and 'D' not in t and not any(isinstance(x, tuple) and x[0] == 'd' and x[2] < 2 for x in t) and not any(isinstance(x, tuple) and x[0] == 'd' and x[1] == '1111' for x in t)]
print('# stop states (the carry is in the top 0101-digit or past it): ' + ' '.join(map(str, sorted(stops))))
print('# digit-region states: ' + ' '.join(map(str, sorted(dmap.values()))))
print('DFA %d' % N)
for q in range(N):
    r = base[q] if q < 16 and q != 8 else rows[q]
    print('%d %d %d' % r)
