#!/usr/bin/env python3
"""agAM_fit.py (agent AM, 2026-12-19): write a composite RULE for machine #1 from concrete rule-driven runs.
usage: python3 agAM_fit.py LIB.rule NAME "P form" "Q form" [lo hi [ninst]]
  P and Q use the rule_check syntax (exponents c*v+k, v in n m p).  For ninst random values of the variables in
  [lo,hi], P is expanded into a concrete tape and _build/agAM_rsim (C) runs it by the rules of LIB until the tape
  equals Q (same values).  Python never steps the machine: it only reads the C trace (APP name values / RAW k),
  keeps the most frequent action sequence, fits every APPLY argument as an affine function of n,m,p (exact over all
  runs of that sequence), and prints the RULE block (APPLY v:=expr, STEP k).  rule_check then checks the block
  (run it yourself: the block is only a proposal until rule_check says RULES OK).
  CTXL / CTXR: concrete tape tokens put left / right of a window side (P and Q must then have no $ there).
  env: AMRSIM (path of agAM_rsim), SEED, VERB=1."""
import subprocess, re, sys, os, random, itertools
from fractions import Fraction
HERE = os.path.dirname(os.path.abspath(__file__))
RS = os.environ.get('AMRSIM', os.path.join(HERE, '_build', 'agAM_rsim'))
lib, name, P, Q = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
lo = int(sys.argv[5]) if len(sys.argv) > 5 else 2
hi = int(sys.argv[6]) if len(sys.argv) > 6 else 9
ninst = int(sys.argv[7]) if len(sys.argv) > 7 else 10
random.seed(int(os.environ.get('SEED', '1')))
VARS = sorted(set(re.findall(r'[nmp]', ''.join(t.split('^')[1] for t in (P + ' ' + Q).split() if '^' in t))))
def ev(e, env):
    s = 0
    for term in e.split('+'):
        mm = re.match(r'^(\d*)([nmp]?)$', term)
        c = int(mm.group(1)) if mm.group(1) else 1
        s += c * env[mm.group(2)] if mm.group(2) else c
    return s
def expand(form, env, head=True):
    tk = form.split(); st = tk[0]; out = []
    for t in tk[1:]:
        if t == '$': continue
        if t == '|': out.append('<' + st if head else '|'); continue
        if '^' in t:
            w, e = t.split('^'); k = ev(e, env)
            if k: out.append('%s^%d' % (w, k))
        else: out.append(t)
    return ' '.join(out)
def concrete_form(form, env):
    tk = form.split(); st = tk[0]; out = [st]
    for t in tk[1:]:
        if '^' in t:
            w, e = t.split('^'); k = ev(e, env)
            if k: out.append('%s^%d' % (w, k))
        else: out.append(t)
    return ' '.join(out)
runs = []
tried = set()
for it in range(ninst * 6):
    if len(runs) >= ninst: break
    env = {v: random.randint(lo, hi) for v in VARS}
    key = tuple(sorted(env.items()))
    if key in tried: continue
    tried.add(key)
    tape = (os.environ.get('CTXL', '') + ' ' + expand(P, env) + ' ' + os.environ.get('CTXR', '')).strip()
    stopq = concrete_form(Q, env)
    if os.environ.get('CTXL'): stopq = stopq.split()[0] + ' $ ' + os.environ['CTXL'] + ' ' + ' '.join(stopq.split()[1:])
    if os.environ.get('CTXR'): stopq = stopq + ' ' + os.environ['CTXR'] + ' $'
    r = subprocess.run([RS, lib], input='0 0\n', capture_output=True, text=True,
                       env=dict(os.environ, TR='1', QUIET='1', TAPE=tape, STOPQ=stopq, MAXAPP='200000'))
    lines = r.stdout.split('\n')
    if not any(l.startswith('STOPPED') for l in lines):
        if os.environ.get('VERB'): print('no stop for', env, file=sys.stderr)
        continue
    acts = []
    for l in lines:
        if l.startswith('APP '): x = l.split(); acts.append((x[1], tuple(int(v) for v in x[2:5])))
        elif l.startswith('RAW '): acts.append(('#RAW', (int(l.split()[1]), 0, 0)))
        elif l.startswith('STOPPED'): break
    runs.append((env, acts))
if not runs:
    print('FAILED no run reached Q'); sys.exit(1)
sig = lambda acts: tuple(a[0] for a in acts)
groups = {}
for env, acts in runs: groups.setdefault(sig(acts), []).append((env, acts))
best = max(groups.values(), key=len)
if os.environ.get('VERB'):
    for g, l in groups.items(): print(len(l), ' '.join(g)[:300], file=sys.stderr)
# rule variables (as agAM_rsim reports n m p in this order)
rvars = {}
for blk in re.split(r'\n(?=RULE )', open(lib).read()):
    mm = re.match(r'RULE (\S+)', blk)
    if mm:
        pq = re.search(r'\nP (.*)', blk).group(1) + ' ' + re.search(r'\nQ (.*)', blk).group(1)
        rvars[mm.group(1)] = sorted(set(re.findall(r'[nmp]', ''.join(t.split('^')[1] for t in pq.split() if '^' in t))))
def fit(points):
    """points: list of (env, value). Find integer affine value = sum c_v v + d, exact."""
    X = [[env[v] for v in VARS] + [1] for env, _ in points]; Y = [y for _, y in points]
    nv = len(VARS) + 1
    # Gaussian elimination over rationals on the normal equations
    A = [[Fraction(sum(X[i][a] * X[i][b] for i in range(len(X)))) for b in range(nv)] + [Fraction(sum(X[i][a] * Y[i] for i in range(len(X))))] for a in range(nv)]
    piv = []
    r = 0
    for c in range(nv):
        pr = next((i for i in range(r, nv) if A[i][c] != 0), None)
        if pr is None: continue
        A[r], A[pr] = A[pr], A[r]
        A[r] = [x / A[r][c] for x in A[r]]
        for i in range(nv):
            if i != r and A[i][c] != 0: A[i] = [a - A[i][c] * b for a, b in zip(A[i], A[r])]
        piv.append(c); r += 1
    sol = [Fraction(0)] * nv
    for i, c in enumerate(piv): sol[c] = A[i][nv]
    if any(x.denominator != 1 for x in sol): return None
    if any(sum(sol[a] * X[i][a] for a in range(nv)) != Y[i] for i in range(len(X))): return None
    return [int(x) for x in sol]
def fmt(sol):
    parts = []
    for v, c in zip(VARS, sol[:-1]):
        if c < 0: return None
        if c: parts.append((str(c) if c != 1 else '') + v)
    d = sol[-1]
    if d < 0: return None
    if d or not parts: parts.append(str(d))
    return '+'.join(parts)
proof = []
bad = []
for idx, (rn, _) in enumerate(best[0][1]):
    if rn == '#RAW':
        ks = set(acts[idx][1][0] for _, acts in best)
        if len(ks) != 1: bad.append('raw length varies at %d' % idx); continue
        if proof and proof[-1].startswith('STEP '): proof[-1] = 'STEP %d' % (int(proof[-1].split()[1]) + ks.pop())
        else: proof.append('STEP %d' % ks.pop())
        continue
    args = []
    for v in rvars.get(rn, []):
        vi = 'nmp'.index(v)
        sol = fit([(env, acts[idx][1][vi]) for env, acts in best])
        e = fmt(sol) if sol else None
        if e is None: bad.append('%s %s at %d: %s' % (rn, v, idx, [acts[idx][1][vi] for _, acts in best][:6])); e = '?'
        args.append('%s:=%s' % (v, e))
    proof.append(('APPLY %s ' % rn + ' '.join(args)).strip())
print('# agAM_fit: %d runs reached Q, %d with this action sequence (%d sequences)' % (len(runs), len(best), len(groups)))
if len(best) < len(VARS) + 2: bad.append('too few runs of one sequence to fit')
for b in bad: print('# FIT PROBLEM', b)
print('RULE %s DIRECT\nP %s\nQ %s\n%s\nEND' % (name, P, Q, '\n'.join(proof)))
