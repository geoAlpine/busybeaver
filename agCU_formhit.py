"""agCU_formhit.py (agent CU, 2026-12-20).  Reads configurations printed by agCU_trace ("step STATE left|right") on stdin and
reports, for each FORM of a rule file, how many of them are members.  Text matching only (no machine steps).
Membership: regex per form (left side matched reversed, head first; DFA contexts turned into regexes by state elimination),
then the exponents of the matched items are checked for one common value of n, m, p.  A regex finds one parse only, so a
configuration may be missed (counts are lower bounds); every reported hit is a real member.
  python3 agCU_formhit.py RULEFILE [dump-forms-comma-list] < trace"""
import sys, re, itertools, collections
rf = sys.argv[1]; dump = set(sys.argv[2].split(',')) if len(sys.argv) > 2 else set()
lines = open(rf).read().split('\n')
dfa = []; forms = []
i = 0
while i < len(lines):
    l = lines[i]
    if l.startswith('DFA '):
        n = int(l.split()[1]); dfa = [tuple(map(int, lines[i+1+k].split())) for k in range(n)]; i += n
    elif l.startswith('FORM '):
        forms.append([l.split()[1], lines[i+1][2:], ''])
        if i + 2 < len(lines): forms[-1][2] = lines[i+2]
    i += 1
def ctx_regex(qs):
    # regex for { u : delta(q,u) accepting, q in qs } by state elimination; trailing 0* added by caller
    N = len(dfa); S, F = N, N + 1
    E = collections.defaultdict(dict)
    def add(a, b, r):
        E[a][b] = r if b not in E[a] else '(?:%s|%s)' % (E[a][b], r)
    for q in qs: add(S, q, '')
    for q in range(N):
        if q == 0: continue
        acc, d0, d1 = dfa[q]
        if d0: add(q, d0, '0')
        if d1: add(q, d1, '1')
        if acc: add(q, F, '')
    for k in range(1, N):
        loop = E[k].get(k)
        star = '(?:%s)*' % loop if loop else ''
        ins = [(a, E[a][k]) for a in list(E) if a != k and k in E[a]]
        outs = [(b, r) for b, r in E[k].items() if b != k]
        for a, ra in ins:
            for b, rb in outs: add(a, b, ra + star + rb)
            del E[a][k]
        E[k] = {}
    return E[S].get(F, '(?!)')
def items(side_tokens, rev):
    out = []
    for t in side_tokens:
        if t.startswith('@') or t == '$': continue
        body, _, ex = t.partition('^')
        if body.startswith('('): ws = body[1:-1].split('|'); st = True
        else: ws = [body]; st = False
        if rev: ws = [w[::-1] for w in ws]
        co = [0, 0, 0]; k = 0
        if ex:
            for term in ex.split('+'):
                if term[-1] in 'nmp':
                    c = int(term[:-1]) if term[:-1] else 1; co['nmp'.index(term[-1])] += c
                else: k += int(term)
        else: k = 1
        out.append((ws, co, k, st))
    return out
def side_regex(its, gbase):
    rs = []
    for j, (ws, co, k, st) in enumerate(its):
        alt = '|'.join(map(re.escape, ws))
        if co == [0, 0, 0] and not st: rs.append('(?:%s){%d}' % (alt, k)); continue
        rs.append('(?P<g%s%d>(?:%s)*)' % (gbase, j, alt))
    return ''.join(rs)
comp = []
for name, f, just in forms:
    toks = f.split(); st = toks[0]; bar = toks.index('|'); Lt, Rt = toks[1:bar], toks[bar+1:]
    Li = items(Lt[::-1], True); Ri = items(Rt, False)
    Lat = [int(x) for t in Lt if t.startswith('@') for x in t[1:].split(',')]
    Rat = [int(x) for t in Rt if t.startswith('@') for x in t[1:].split(',')]
    Lc = ctx_regex(Lat) if Lat else ('' if '$' in Lt else '[01]*')
    Rc = ctx_regex(Rat) if Rat else ('' if '$' in Rt else '[01]*')
    try:
        lr = re.compile('^' + side_regex(Li, 'L') + '(?:' + Lc + ')0*$'); rr = re.compile('^' + side_regex(Ri, 'R') + '(?:' + Rc + ')0*$')
    except re.error as e:
        print('# regex error', name, e); continue
    comp.append((name, st, lr, rr, Li, Ri, 'TO %s' % name in just or False))
def consistent(m, its, gb, cons):
    for j, (ws, co, k, st) in enumerate(its):
        if co == [0, 0, 0] and not st: continue
        g = m.group('g%s%d' % (gb, j)); cnt = len(g) // len(ws[0]) if len(set(map(len, ws))) == 1 else None
        if cnt is None: return False
        cons.append((co, k, cnt))
    return True
def solvable(cons):
    for vals in itertools.product(range(0, 400), repeat=0): pass
    # brute force over the variables that occur; each value is at most the largest count
    used = [v for v in range(3) if any(c[0][v] for c in cons)]
    top = max([c[2] for c in cons] + [0])
    fixed = {}
    for co, k, cnt in cons:
        vs = [v for v in range(3) if co[v]]
        if len(vs) == 1:
            v = vs[0]; r = cnt - k
            if r < 0 or r % co[v]: return False
            if fixed.setdefault(v, r // co[v]) != r // co[v]: return False
    for co, k, cnt in cons:
        if all(co[v] == 0 or v in fixed for v in range(3)):
            if sum(co[v] * fixed.get(v, 0) for v in range(3)) + k != cnt: return False
        else:
            free = [v for v in range(3) if co[v] and v not in fixed]
            if not any(sum(co[v] * (dict(zip(free, vv)).get(v, fixed.get(v, 0))) for v in range(3)) + k == cnt
                       for vv in itertools.product(range(top + 1), repeat=len(free))): return False
    return True
hits = collections.Counter(); total = 0; nomem = 0
for line in sys.stdin:
    a = line.split()
    if len(a) < 3 or '|' not in a[2]: continue
    total += 1; L, R = a[2].split('|'); L = '0' * 40 + L; R = R + '0' * 40; Lr = L[::-1]; st = a[1]; any_ = False   # blank cells beyond the printed tape
    for name, fst, lr, rr, Li, Ri, ph in comp:
        if fst != st: continue
        ml = lr.match(Lr)
        if not ml: continue
        mr = rr.match(R)
        if not mr: continue
        cons = []
        if not (consistent(ml, Li, 'L', cons) and consistent(mr, Ri, 'R', cons) and solvable(cons)): continue
        hits[name] += 1; any_ = True
        if name in dump: print('MEMBER', name, a[0], a[2])
    if not any_: nomem += 1
print('# configurations %d, in no form %d' % (total, nomem))
for name, c in sorted(hits.items(), key=lambda x: -x[1]): print('# hit %s %d' % (name, c))
