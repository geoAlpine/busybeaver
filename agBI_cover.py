#!/usr/bin/env python3
"""agBI_cover.py (2026-12-20, agent BI): exhaustiveness of the life rules of agBG_rules.rule over all right tapes
w = T[c+4..] (finite, blank after) with up to MAXLEN cells, against AGBE's (M1)-(M3) exclusions; and the c+5
excursions of every such life by _build/agBI_life (C; no stepping here).  usage: agBI_cover.py RULEFILE MAXLEN"""
import sys, re, subprocess, collections, itertools
rf, ML = sys.argv[1], int(sys.argv[2])
txt = open(rf).read().split('\n')
P = {}
for i, l in enumerate(txt):
    m = re.match(r'RULE ((BELIFE|BGLIFE)\S*)', l)
    if m: P[m.group(1)] = txt[i+1][2:].split('#')[0]
def ev(e, v):
    s = 0
    for t in e.split('+'):
        mm = re.fullmatch(r'(\d*)([nmp]?)', t)
        k = int(mm.group(1)) if mm.group(1) else 1
        s += k * v[mm.group(2)] if mm.group(2) else int(mm.group(1))
    return s
win = collections.defaultdict(dict); dol = {}
for r, f in P.items():
    L, R = f.split(None, 1)[1].split('|'); toks = R.split(); bnd = toks[-1] == '$'
    toks = [t for t in toks if t != '$']
    for n, m, p in itertools.product(range(ML // 3 + 2), repeat=3):
        v = {'n': n, 'm': m, 'p': p}
        s = ''.join(w * (ev(e, v) if e else 1) for w, _, e in (t.partition('^') for t in toks))
        if len(s) > ML + 30: continue
        if bnd: dol.setdefault(s.rstrip('0'), r)
        else: win[len(s)].setdefault(s, r)
def rule_of(tape):   # tape = cells from c, blank after
    for Ln, d in win.items():
        x = (tape + '0' * Ln)[:Ln]
        if x in d: return d[x]
    return dol.get(tape.rstrip('0'))
def excl(w):
    if w.startswith('10'): return 'M1'
    if not w.startswith('11'): return None
    R = w[2:]; j = 0
    while R[3*j:3*j+3] == '011': j += 1
    rest = R[3*j:]
    if j % 2 == 1 and rest.startswith('1'): return 'M2'
    if j % 2 == 1 and rest.startswith('01') and rest[2:].strip('0'):
        mm = re.fullmatch(r'01((?:0111)*)01', rest.rstrip('0'))
        if not mm: return 'M3'
    return None
ws = [''] + [format(x, 'b')[1:] + '1' for x in range(1, 1 << ML)]   # every w of length <= ML ending in 1
jobs = [f"{i} 1 10110{w}" for i, w in enumerate(ws)]
out = subprocess.run(['nice', '-n', '19', './_build/agBI_life'], input='\n'.join(jobs) + '\n', capture_output=True, text=True, env={'CAP': '20000000'}).stdout
tab = collections.Counter(); gaps = []; contra = []; exbad = collections.Counter(); exam = {}
for l in out.splitlines():
    f = l.split(' ev='); i = int(f[0].split()[0]); w = ws[i]; head = f[0]
    r = rule_of('0110' + w); x = excl(w)
    p79 = re.findall(r'E0:(0000|0100)(\*?)>(.)', f[1])
    inlife = [(a, ret) for a, star, ret in p79 if not star]
    badret = [z for z in inlife if z[1] not in 'ACF']
    end = re.search(r'end=(\S+)', head).group(1)
    if r:
        tab[(r, x or '-')] += 1
        if badret or end != 'L': contra.append((w, r, head, f[1]))
    else:
        if not x: gaps.append(w)
        tab[('UNCOVERED', x)] += 1
        if badret: exbad[x] += 1; exam.setdefault(x, (w, f[1].strip()))
print(f'w up to {ML} cells: {len(ws)} tapes')
for k, c in sorted(tab.items(), key=str): print('  ', k, c)
print('uncovered and not excluded by M1-M3:', len(gaps), gaps[:10])
print('covered with a B/D return at P7/P9 inside the life, or no end:', len(contra), contra[:5])
print('excluded tapes with a B/D P7/P9 return in the life:', dict(exbad))
for k, v in exam.items(): print('   e.g.', k, v)
