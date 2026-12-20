# agent DE: text only. agDE_path.py RULEFILE FORM: prints the BFS-parent chain from the INIT form to FORM (first edge found in file order)
import sys
txt = open(sys.argv[1]).read(); forms = {}; kids = {}; order = []
for blk in txt.split('\nFORM ')[1:]:
    lines = blk.split('\n'); name = lines[0].strip(); forms[name] = lines[1][2:]; order.append(name); ks = []
    for l in lines[2:]:
        w = l.split()
        if not w: continue
        if w[0] == 'TO': ks.append(w[1])
        elif w[0] in ('SPLIT', 'SPLITVAR'): ks += w[2:4]
        elif w[0] == 'SPLITW': ks += w[3:]
    kids[name] = ks
init = [l.split()[1] for l in txt.split('\n') if l.startswith('INIT ')][0]
par = {init: None}; q = [init]
while q:
    x = q.pop(0)
    for k in kids.get(x, []):
        if k not in par: par[k] = x; q.append(k)
x = sys.argv[2]; ch = []
while x: ch.append(x); x = par.get(x)
for c in reversed(ch): print(c.ljust(7), forms.get(c, '?')[:230])
