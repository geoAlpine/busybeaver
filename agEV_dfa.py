# agEV_dfa.py (agent EV, 2026-12-31): DFA generators for agEV_far.c (no machine stepping here).
#   db K          de Bruijn: last K bits
#   dbp K M       last K bits x (position mod M from the first 1); leading zeros absorbed in q0
#   run T m K [C] run window: last K completed run classes + current run (bit, class) [+ number of completed runs, capped at C];
#                 class = exact 1..T, then residue mod m above T; 'L' = the leading blank run.  NAMES=file writes state names.
#   prune DFA SEEN  keep the seen states, every other transition goes to one dead state (last state).  NAMES=file maps names.
# Output: "n q0" then n lines "d0 d1" (d[q0][0] = q0).
import sys, os
def out(order, tr):
    print(len(order), 0)
    for r in tr: print(*r)
def bfs(q0, step):
    idx = {q0: 0}; order = [q0]; tr = []; i = 0
    while i < len(order):
        row = []
        for b in (0, 1):
            t = step(order[i], b)
            if t not in idx: idx[t] = len(order); order.append(t)
            row.append(idx[t])
        tr.append(row); i += 1
    return order, tr
cmd = sys.argv[1]
if cmd == 'db':
    K = int(sys.argv[2]); mask = (1 << K) - 1
    out(*bfs(0, lambda q, b: ((q << 1) | b) & mask))
elif cmd == 'dbp':
    K = int(sys.argv[2]); M = int(sys.argv[3]); mask = (1 << K) - 1
    def st(s, b):
        if s[0] == 'L': return s if b == 0 else ('S', 1 & mask, 0)
        return ('S', ((s[1] << 1) | b) & mask, (s[2] + 1) % M)
    out(*bfs(('L',), st))
elif cmd == 'run':
    T = int(sys.argv[2]); m = int(sys.argv[3]); K = int(sys.argv[4]); C = int(sys.argv[5]) if len(sys.argv) > 5 else 0
    def inc(c):
        if c == 'L': return 'L'
        if isinstance(c, int): return c + 1 if c < T else ('b', (T + 1) % m)
        return ('b', (c[1] + 1) % m)
    def st(s, b):
        h, cb, cc, cn = s
        if b == cb: return (h, cb, inc(cc), cn)
        return ((h + (cc,))[len(h) + 1 - K:] if K > 0 else (), b, 1, min(cn + 1, C))
    order, tr = bfs((('L',) * K, 0, 'L', 0), st); out(order, tr)
    if os.environ.get('NAMES'):
        nm = lambda c: c if isinstance(c, str) else (str(c) if isinstance(c, int) else 'b%d' % c[1])
        with open(os.environ['NAMES'], 'w') as g:
            for h, cb, cc, cn in order: g.write(' '.join(nm(c) for c in h) + ' | %d:%s #%d\n' % (cb, nm(cc), cn))
elif cmd == 'prune':
    L = open(sys.argv[2]).read().split('\n'); n, q0 = map(int, L[0].split()); d = [tuple(map(int, L[1 + i].split())) for i in range(n)]
    seen = sorted(set(int(x) for x in open(sys.argv[3]).read().split()))
    seen = [q0] + [q for q in seen if q != q0]; idx = {q: i for i, q in enumerate(seen)}; D = len(seen)
    print(D + 1, 0)
    for q in seen: print(*[idx.get(d[q][b], D) for b in (0, 1)])
    print(D, D)
    if os.environ.get('NAMES'):
        nm = open(os.environ['NAMES']).read().split('\n')
        with open(os.environ['NAMES'] + '.p', 'w') as g:
            for q in seen: g.write(nm[q] + '\n')
            g.write('DEAD\n')
