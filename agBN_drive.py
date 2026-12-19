"""agBN_drive.py RULEFILE NAMES MAXPAR (agent BN): expand the P and Q of whole-life rules (P = A 1 | 0 110 w $) for every
value of n, p (and m if used) <= MAXPAR, print agBN_sim lines (tape from c-1, c index 1, stop at 0) and the expected Q
tape.  No machine stepping here: agBN_sim runs the lines.  Usage:
   python3 agBN_drive.py agBK_rules.rule KLIFEA,KLIFEB 30 > jobs ; ./_build/agBN_sim < jobs.sim"""
import sys, re, itertools
def ex(e, v):
    # exponent like 2n, n, 2n+1, 3 ...
    tot = 0
    for term in e.split('+'):
        m = re.fullmatch(r'(\d*)([nmp]?)', term)
        k = int(m.group(1)) if m.group(1) else 1
        tot += k * (v[m.group(2)] if m.group(2) else 1) if m.group(2) else int(m.group(1))
    return tot
def side(toks, v):
    out = ''
    for t in toks:
        if t == '$': continue
        if '^' in t: w, e = t.split('^'); out += w * ex(e, v)
        else: out += t
    return out
def load(fn):
    R = {}; cur = None
    for ln in open(fn):
        ln = ln.split('#')[0].strip()
        if ln.startswith('RULE '): cur = ln.split()[1]; R[cur] = {}
        elif cur and ln[:2] in ('P ', 'Q ') and ln[0] not in R[cur]: R[cur][ln[0]] = ln[2:]
    return R
if __name__ == '__main__':
    R = load(sys.argv[1]); names = sys.argv[2].split(','); M = int(sys.argv[3])
    meta = open(sys.argv[4], 'w')
    for nm in names:
        P, Q = R[nm]['P'], R[nm]['Q']
        vs = sorted(set(re.findall(r'\^\d*([nmp])', P + ' ' + Q)))
        for vals in itertools.product(range(M + 1), repeat=len(vs)):
            v = dict(zip(vs, vals))
            ps, pl, pr = P[0], *P[1:].split('|'); qs, ql, qr = Q[0], *Q[1:].split('|')
            Lp, Rp = side(pl.split(), v), side(pr.split(), v); Lq, Rq = side(ql.split(), v), side(qr.split(), v)
            assert Lp == '1' and Lq == '', nm
            print(ps, Lp + Rp, 1, 1, 0)
            meta.write('%s %s %s %s\n' % (nm, ','.join('%s=%d' % kv for kv in v.items()) or '-', qs, (Lq + Rq).rstrip('0')))
