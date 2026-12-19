#!/usr/bin/env python3
"""agBP_drive.py (2026-12-20, agent BP): exhaustiveness and simulation check of AGBN's F1/F2 life rules.
For every family member (family, i, j, n odd) in the grid it builds the (Pi) birth tape  1 [0] 110 (110)^(n-1) 1 Z,
finds EVERY life rule NLIFE* whose P matches it (own backtracking matcher on P's tokens; no agBN code), instantiates
that rule's Q, runs agBP_sim (C) and compares.  Python does no machine stepping.
usage: agBP_drive.py SIM MAXN MAXI MAXJ OUTDIR"""
import sys, subprocess, re, collections, os
SIM, MAXN, MAXI, MAXJ, OUT = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
VN = 'nmp'
def pexpr(s):
    c = [0, 0, 0, 0]
    for t in s.split('+'):
        m = re.fullmatch(r'(\d*)([nmp]?)', t)
        a = int(m.group(1)) if m.group(1) else 1
        if m.group(2): c[VN.index(m.group(2))] += a
        else: c[3] += int(m.group(1))
    return c
def ptoks(toks):
    out = []
    for t in toks:
        if t == '$': continue
        w, _, e = t.partition('^')
        out.append((w, pexpr(e) if e else [0, 0, 0, 1]))
    return out
def lives(fn):
    R = {}; lines = open(fn).read().split('\n')
    for k, l in enumerate(lines):
        if l.startswith('RULE NLIFE'):
            name = l.split()[1]; P = lines[k + 1].split(); Q = lines[k + 2].split()
            assert P[0] == 'P' and Q[0] == 'Q'
            bp, bq = P.index('|'), Q.index('|')
            R[name] = dict(PL=P[2:bp], PR=ptoks(P[bp + 1:]), PRdollar=P[-1] == '$', QL=Q[2:bq], QR=ptoks(Q[bq + 1:]), Qst=Q[1], Pst=P[1])
    return R
def match(items, s):
    sols = []
    def rec(k, pos, b):
        if k == len(items):
            if pos == len(s): sols.append(dict(b))
            return
        w, e = items[k]; L = len(w)
        rmax = 0
        while s.startswith(w, pos + rmax * L): rmax += 1
        known = e[3] + sum(e[v] * b[v] for v in range(3) if v in b)
        unb = [v for v in range(3) if e[v] and v not in b]
        for r in range(rmax + 1):
            if not unb:
                if known == r: rec(k + 1, pos + r * L, b)
                continue
            def assign(ui, rem):
                v = unb[ui]
                if ui == len(unb) - 1:
                    if rem >= 0 and rem % e[v] == 0:
                        b[v] = rem // e[v]; rec(k + 1, pos + r * L, b); del b[v]
                    return
                for x in range(rem // e[v] + 1):
                    b[v] = x; assign(ui + 1, rem - x * e[v]); del b[v]
            assign(0, r - known)
    rec(0, 0, {})
    return sols
def inst(items, b):
    return ''.join(w * (e[3] + sum(e[v] * b.get(v, 0) for v in range(3))) for w, e in items)
def Zword(fam, i, j):
    return '0110110111' * i + ('0110' if fam == 'F1' else '1') + '0111' * j + '01'
files = {'F1': ['agBN_rules.rule'], 'F2': ['agBN_rules2.rule', 'agBN_rules3.rule']}
stats = collections.Counter(); jobs = []; meta = {}
for fam, fns in files.items():
    RS = []
    for fn in fns:
        for name, r in lives(fn).items():
            assert r['PL'] == ['1'] and r['QL'] == [] and r['Pst'] == 'A' and r['PRdollar'], name
            RS.append((fn, name, r))
    for i in range(0 if fam == 'F1' else 1, MAXI + 1):
        for j in range(MAXJ + 1):
            for n in range(1, MAXN + 1, 2):
                s = '0' + '110' * n + '1' + Zword(fam, i, j)        # cells c, c+1, ...
                hits = []
                for fn, name, r in RS:
                    for b in match(r['PR'], s): hits.append((fn, name, b))
                key = '%s_%d_%d_%d' % (fam, i, j, n)
                stats['%s members' % fam] += 1
                if len(hits) == 0: stats['%s GAP' % fam] += 1; print('GAP', key); continue
                if len(hits) > 1: stats['%s OVERLAP' % fam] += 1; print('OVERLAP', key, hits)
                fn, name, b = hits[0]
                q = inst(lives(fn)[name]['QR'], b) if False else inst(dict((nm, rr) for f2, nm, rr in RS if f2 == fn)[name]['QR'], b)
                meta[key] = (fn, name, b, q.rstrip('0'), dict((nm, rr) for f2, nm, rr in RS if f2 == fn)[name]['Qst'])
                stats['%s rule %s' % (fam, name)] += 1
                jobs.append('%s 1%s\n' % (key, s))
os.makedirs(OUT, exist_ok=True)
open(OUT + '/jobs.txt', 'w').writelines(jobs)
res = subprocess.run(['nice', '-n', '19', SIM], input=''.join(jobs), capture_output=True, text=True).stdout
open(OUT + '/sim.txt', 'w').write(res)
evsig = collections.Counter(); qok = 0; qbad = 0; bad = 0
for line in res.split('\n'):
    if not line: continue
    t = line.split()
    key, st, tape = t[0], t[2], t[3]
    fn, name, b, q, qst = meta[key]
    ev = t[t.index('EV') + 1] if 'EV' in t and t.index('EV') + 1 < len(t) and t[t.index('EV') + 1] not in ('BAD', 'LEFT', 'CAP', 'RIGHT') else ''
    if 'BAD' in t or 'LEFT' in t or 'CAP' in t or 'RIGHT' in t: bad += 1; print('SIMBAD', line[:300])
    if st == qst and tape == q: qok += 1
    else: qbad += 1; print('QMISMATCH', key, name, b, st, qst, tape[:80], q[:80])
    evsig[(key.split('_')[0], name, ev, t[t.index('FC') + 1])] += 1
for k in sorted(stats): print('STAT', k, stats[k])
print('Q-match', qok, 'Q-mismatch', qbad, 'sim-bad', bad)
sig2 = collections.Counter()
for (fam, name, ev, fc), c in evsig.items(): sig2[(fam, ev, fc)] += c
for k, c in sorted(sig2.items()): print('EVSIG', k, c)
print('rules with >1 signature:', [nm for nm in set(n for f, n, e, fc in evsig) if len(set(e for f, n2, e, fc in evsig if n2 == nm)) > 1])
