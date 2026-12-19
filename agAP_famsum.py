# agAP_famsum.py (agent AP): summarize agAP_fam.py output (which phase ends land on a base template = AJ's T_Y with its own
# decoration, which on a decorated one).  Table only.
import sys, collections, re
base = {'A': 'MA', 'B': 'MB', 'C': 'MC', 'D': 'MA'}
cnt = collections.Counter(); decos = collections.Counter(); tot = collections.Counter()
for l in open(sys.argv[1]):
    f = l.split()
    if len(f) < 7 or f[4] != '->': continue
    L, M, nt, mid = f[0], f[3], f[5], f[6]
    if M != base[L]: continue
    tot[L] += 1
    if nt == 'NONE': cnt[(L, 'NONE')] += 1; continue
    ok = base.get(nt) == mid
    cnt[(L, 'base' if ok else 'decorated')] += 1
    if not ok: decos[(nt, re.sub(r':\d+', lambda m: m.group(0), mid))] += 1
print('from base templates (L with its own decoration):')
for L in 'ABCD': print(' ', L, tot[L], 'classes:', cnt[(L, 'base')], 'to a base template,', cnt[(L, 'decorated')], 'to a decorated one,', cnt[(L, 'NONE')], 'none found')
fam = collections.Counter()
for (nt, mid), c in decos.items(): fam[(nt, re.sub(r':\d+$', ':c', mid.split('|')[0]))] += c
print('decorated targets by family:'); [print('  %s+%s %d' % (k[0], k[1][:40], v)) for k, v in sorted(fam.items())]
print('distinct decorated targets:', len(decos))
cs = sorted(int(m.split(':')[-1].split('|')[0]) for (nt, m) in decos if m.startswith('M4:'))
print('M4 c values:', cs)
