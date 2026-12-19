#!/usr/bin/env python3
"""agAM_seg2rule.py (agent AM, 2026-12-19): turn the raw clusters printed by agAM_rsim (SEGOUT) into concrete RULEs.
usage: python3 agAM_seg2rule.py LIB.rule PREFIX SEGFILE... > new.rule
A cluster is a concrete window (the cells read or written from the first to the last raw step of the cluster) with the
actions agAM_rsim made inside it (STEP k and APPLY of LIB rules with the values it bound).  Each distinct window gives
  RULE <PREFIX><i> DIRECT / P window / Q window / the same actions as proof lines / END
Only text: the proof is checked by rule_check (run it on LIB + the output; a rule that fails there must be dropped).
Windows are written cell by cell (no exponents), so every rule here is a statement about one fixed finite window."""
import sys, re, collections
lib = open(sys.argv[1]).read(); prefix = sys.argv[2]
rvars = {}
for blk in re.split(r'\n(?=RULE )', lib):
    mm = re.match(r'RULE (\S+)', blk)
    if mm:
        pq = re.search(r'\nP (.*)', blk).group(1) + ' ' + re.search(r'\nQ (.*)', blk).group(1)
        rvars[mm.group(1)] = sorted(set(re.findall(r'[nmp]', ''.join(t.split('^')[1] for t in pq.split() if '^' in t))))
seen = collections.OrderedDict()
for fn in sys.argv[3:]:
    for line in open(fn):
        if not line.startswith('SEG '): continue
        m = re.match(r'SEG (.*)\| P (\w) (\d*) \| (\d*) \| Q (\w) (\d*) \| (\d*)\s*$', line)
        if not m: continue
        acts, ps, pl, pr, qs, ql, qr = m.groups()
        key = (ps, pl, pr, qs, ql, qr)
        if key in seen: seen[key][1] += 1; continue
        proof = []
        for a in acts.strip(';').split(';'):
            x = a.split()
            if x[0] == 'STEP': proof.append('STEP %s' % x[1])
            else:
                vals = dict(zip('nmp', x[2:5]))
                proof.append(('APPLY %s ' % x[1] + ' '.join('%s:=%s' % (v, vals[v]) for v in rvars.get(x[1], []))).strip())
        seen[key] = [proof, 1]
sp = lambda s: ' '.join(s) if s else ''
for i, (key, (proof, cnt)) in enumerate(seen.items()):
    ps, pl, pr, qs, ql, qr = key
    print('# seen %d times' % cnt)
    print('RULE %s%d DIRECT\nP %s %s | %s\nQ %s %s | %s\n%s\nEND' % (prefix, i, ps, sp(pl), sp(pr), qs, sp(ql), sp(qr), '\n'.join(proof)))
