#!/usr/bin/env python3
"""agAE_prove.py (agent AE, 2026-12-19): proof search for one rule of machine #1.
usage: python3 agAE_prove.py LIB.rule NAME "P form" ["Q form" | -] [STOPSTATE]
It never steps the machine: rule_check (C) does every symbolic step (RULE_DEBUG=1 prints the form before each proof
line).  Python only proposes lines: STEP 1 while the head cell is concrete, otherwise APPLY <rule> v:=expr for the rules
of LIB (expressions taken from the exponents of the current form).  With a Q form it stops when rule_check accepts
(RULES OK); with '-' it stops at the first form whose state is STOPSTATE after >= 1 step and prints that form as Q.
Prints the finished RULE block (P, Q, proof) on stdout.  Scratch file: $TMPDIR/_agAE_t.rule."""
import subprocess, re, sys, os, itertools
RC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '_build', 'rule_check')
TMP = os.path.join(os.environ.get('TMPDIR', '/tmp'), '_agAE_t_%d.rule' % os.getpid())
lib = open(sys.argv[1]).read()
name, P = sys.argv[2], sys.argv[3]
Q = sys.argv[4] if len(sys.argv) > 4 else '-'
stopst = sys.argv[5] if len(sys.argv) > 5 else None
librules = []
for blk in re.split(r'\n(?=RULE )', lib):
    m = re.match(r'RULE (\S+)', blk)
    if m:
        pl = re.search(r'\nP (.*)', blk).group(1)
        vs = sorted(set(re.findall(r'\^2?([nmp])', pl + re.search(r'\nQ (.*)', blk).group(1))))
        librules.append((m.group(1), pl.split()[0], vs, pl))
QQ = Q if Q != '-' else 'F ' + ('$ ' if P.split('|')[0].split()[1:2] == ['$'] else '') + '1 1 1 1 0 1 | 0 1 0 1 1 0 1 0 0 1 1 1' + (' $' if P.strip().endswith('$') else '')
def run(lines):
    txt = lib + '\nRULE %s DIRECT\nP %s\nQ %s\n' % (name, P, QQ) + '\n'.join(lines + ['STEP 0']) + '\nEND\n'
    open(TMP, 'w').write(txt)
    out = subprocess.run([RC, TMP], capture_output=True, text=True, env=dict(os.environ, RULE_DEBUG='1')).stdout
    bef = [l.strip()[9:] for l in out.split('\n') if l.strip().startswith('[before]')]
    res = [l for l in out.split('\n') if l.startswith('FAIL') or l.startswith('RULES OK')]
    return (bef[-1] if bef else None), (res[-1] if res else out[-300:])
def exprs(form):
    es = set(re.findall(r'\^([0-9a-z+]+)', form))
    return [e for e in es if re.search('[mnp]', e)]
def lin(e):
    d = {'k': 0}
    for t in e.split('+'):
        m = re.match(r'^(\d*)([mnp]?)$', t)
        c = int(m.group(1)) if m.group(1) else 1
        if m.group(2): d[m.group(2)] = d.get(m.group(2), 0) + c
        else: d['k'] += c
    return d
def fmt(d):
    s = []
    for v in 'mnp':
        if d.get(v): s.append((str(d[v]) if d[v] != 1 else '') + v)
    if d['k'] or not s: s.append(str(d['k']))
    return '+'.join(s)
def cands(form):
    out = set()
    for e in exprs(form):
        d = lin(e)
        bases = [d]
        for q in (2, 3, 4, 6):
            if all(c % q == 0 for v, c in d.items() if v != 'k'): bases.append({v: c // q for v, c in d.items()})
        for b0, k in itertools.product(bases, (1, 2)):
            for dl in range(-4, 9):
                nd = {v: c * k for v, c in b0.items()}; nd['k'] = b0['k'] * k + dl
                if nd['k'] < 0: continue
                out.add(fmt(nd))
    return sorted(out, key=lambda e: -sum(v * 100 for k, v in lin(e).items() if k != 'k') - lin(e)['k'])
def search(lines, depth=0, budget=[3000]):
    while budget[0] > 0:
        budget[0] -= 1
        form, res = run(lines)
        if form is None: return None, res
        if res.startswith('RULES OK') and Q != '-': return lines, form
        if Q != '-' and 'does not end at Q' not in res and lines: return None, res
        st = form.split()[0]
        if Q == '-' and lines and stopst and any(l.startswith('STEP') and l != 'STEP 0' or l.startswith('APPLY') for l in lines):
            rs = form.split('|')[1].split()
            first = rs[0][0] if rs and rs[0] != '$' else '0'
            if (len(stopst) == 1 and st == stopst) or (len(stopst) == 2 and st == stopst[0] and first == stopst[1]):
                return lines, form
        f2b, r2b = run(lines + ['STEP 1'])
        stepok = r2b.startswith('RULES OK') or 'does not end at Q' in r2b
        if stepok:
            if lines and lines[-1].startswith('STEP '): lines = lines[:-1] + ['STEP %d' % (int(lines[-1].split()[1]) + 1)]
            else: lines = lines + ['STEP 1']
            continue
        good = []
        for (rn, rst, vs, pl) in librules:
            if rst != st or not vs: continue
            cs = cands(form)
            for combo in itertools.product(cs, repeat=len(vs)) if len(vs) <= 1 else itertools.product(cs[:12], repeat=len(vs)):
                ln = 'APPLY %s ' % rn + ' '.join('%s:=%s' % (v, c) for v, c in zip(vs, combo))
                f3, r3 = run(lines + [ln])
                if r3.startswith('RULES OK') or 'does not end at Q' in r3:
                    good.append(ln); break
        if os.environ.get('VERB'): print('  ' * depth, len(lines), form[:150], '->', good, file=sys.stderr)
        if not good: return None, 'stuck at ' + form + ' :: ' + r2b
        for g in good[:3]:
            res = search(lines + [g], depth + 1, budget)
            if res[0] is not None: return res
        return None, 'dead end at ' + form
    return None, 'budget'
lines, form = search([])
if lines is None:
    print('FAILED', form); sys.exit(1)
print('RULE %s DIRECT\nP %s\nQ %s\n%s\nEND' % (name, P, Q if Q != '-' else form, '\n'.join(lines)))
