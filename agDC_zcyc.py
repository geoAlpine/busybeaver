"""agDC_zcyc.py (agent DC): text-only check of a generated rule file: after dropping the FRONTIER placeholders (GO / TO itself),
is the graph of possibly-0-step edges (SPLIT, SPLITVAR, SPLITW, GO without a STEP line) acyclic?  Prints the frontier forms.
usage: python3 agDC_zcyc.py FILE.rule"""
import sys, re
txt = open(sys.argv[1]).read().split('\nFORM ')
edges, front = {}, []
for b in txt[1:]:
    ls = b.split('\n'); name = ls[0]; body = [l for l in ls[2:] if l and not l.startswith('#')]
    if not body: continue
    h = body[0].split()
    if h[0] in ('SPLIT', 'SPLITVAR', 'SPLITW'):
        edges[name] = h[2:] if h[0] != 'SPLITW' else h[3:]
        if h[0] == 'SPLIT': edges[name] = h[2:4]
        if h[0] == 'SPLITVAR': edges[name] = h[2:4]
    elif h[0] == 'GO':
        to = [l for l in body if l.startswith('TO ')][0].split()[1]
        steps = any(l.startswith('STEP ') for l in body)
        if to == name and not steps: front.append((name, ls[1])); continue
        if not steps: edges[name] = [to]
col = {}
def dfs(u):
    st = [(u, iter(edges.get(u, [])))]; col[u] = 1
    while st:
        x, it = st[-1]
        for y in it:
            if col.get(y) == 1: return y
            if not col.get(y): col[y] = 1; st.append((y, iter(edges.get(y, [])))); break
        else: col[x] = 2; st.pop()
    return None
bad = None
for u in list(edges):
    if not col.get(u):
        bad = dfs(u)
        if bad: break
print('zero-step cycle through', bad if bad else 'none (placeholders removed)')
print('frontier forms:', len(front))
for n, f in front: print('  ', n, f)
