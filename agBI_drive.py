#!/usr/bin/env python3
"""agBI_drive.py (2026-12-20, agent BI): builds birth tapes from the P of every life rule in agBG_rules.rule
(instantiated for small n, m, p, random context beyond windows), runs _build/agBI_life (C), and compares the end of
the run with the rule's Q and tabulates the excursions from c+5.  No stepping in Python.
usage: agBI_drive.py RULEFILE MAXPAR"""
import sys, re, random, subprocess, collections
rf, MAXP = sys.argv[1], int(sys.argv[2])
random.seed(20261220)
txt = open(rf).read().split('\n')
rules = {}
for i, l in enumerate(txt):
    m = re.match(r'RULE (\S+)', l)
    if m: rules[m.group(1)] = (txt[i+1][2:].split('#')[0], txt[i+2][2:].split('#')[0])
LIFE = [r for r in rules if r.startswith('BELIFE') or r.startswith('BGLIFE')]
def ev(e, v):
    s = 0
    for t in e.split('+'):
        mm = re.fullmatch(r'(\d*)([nmp]?)', t)
        k = int(mm.group(1)) if mm.group(1) else 1
        s += k * (v[mm.group(2)] if mm.group(2) else 1) if mm.group(2) else int(mm.group(1))
    return s
def inst(form, v):
    st, rest = form.split(None, 1)
    L, R = rest.split('|')
    def side(s):
        out, bnd = '', False
        for tok in s.split():
            if tok == '$': bnd = True; continue
            w, _, e = tok.partition('^')
            out += w * (ev(e, v) if e else 1)
        return out, bnd
    return st, side(L), side(R)
def vars_of(r):
    return sorted(set(re.findall(r'\^[0-9+]*([nmp])', rules[r][0] + rules[r][1])) | set(x for x in 'nmp' if re.search(r'\^\d*' + x, rules[r][0])))
jobs, meta = [], {}
for r in LIFE:
    vs = vars_of(r)
    grid = [{}]
    for x in vs: grid = [dict(g, **{x: a}) for g in grid for a in range(MAXP + 1)]
    for g in grid:
        v = {'n': 0, 'm': 0, 'p': 0}; v.update(g)
        st, (L, Lb), (R, Rb) = inst(rules[r][0], v)
        qs, (QL, _), (QR, _) = inst(rules[r][1], v)
        lctx = ''.join(random.choice('01') for _ in range(12))
        tail = '' if Rb else ''.join(random.choice('01') for _ in range(16))
        tape = lctx + L + R + tail
        cidx = len(lctx) + len(L)
        exp = (QL + QR + tail).rstrip('0')
        jid = f"{r}:{v['n']}:{v['m']}:{v['p']}"
        meta[jid] = (r, qs, exp, len(QL))
        jobs.append(f"{jid} {cidx} {tape}")
out = subprocess.run(['nice', '-n', '19', './_build/agBI_life'], input='\n'.join(jobs) + '\n', capture_output=True, text=True).stdout
sig = collections.defaultdict(collections.Counter); bad = 0; cnt = collections.Counter(); p79 = collections.Counter()
for l in out.splitlines():
    f = l.split(' ev=')
    head = dict(x.split('=') for x in f[0].split()[1:]); jid = f[0].split()[0]
    r, qs, exp, ql = meta[jid]
    ok = head['end'] == 'L' and head['fin'] == qs and head['tape'].rstrip('0') == exp and ql == 0
    if not ok: bad += 1; print('MISMATCH', jid, head, 'expected', qs, exp)
    evs = f[1].split()
    s = ' '.join(re.sub(r'^\d+:', '', e) for e in evs)
    sig[r][s] += 1; cnt[r] += 1
    for e in evs:
        mm = re.match(r'\d+:E0:(0000|0100)(\*?)>(.)', e)
        if mm: p79[(r, 'P7' if mm.group(1) == '0000' else 'P9', mm.group(2) == '*', mm.group(3))] += 1
print('lives', sum(cnt.values()), 'Q-mismatch', bad)
for r in LIFE:
    print(f'== {r} ({cnt[r]} lives, vars {vars_of(r)})')
    for s, k in sig[r].most_common(): print(f'   {k:5d}  {s}')
print('P7/P9 departures (rule, point, after-first-c, return): count')
for k, c in sorted(p79.items()): print('  ', k, c)
