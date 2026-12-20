"""agCI_ovf.py (agent CI, 2026-12-20): overflow experiments for machines a and c (no machine steps here: every run is
_build/agCI_drec; this file only builds start tapes and reads the C output).

  python3 agCI_ovf.py first M N          first-kind rule test: lead 10 / 11, random tau, even T (N trials per lead)
  python3 agCI_ovf.py p2 M LEAD TAU [T...] phase-2 law: grids (offset, K) on which the post-overflow tape is a typed counter
                                         with fixed types sigma and value B + T/2 (default T = 2 4 6 8)
  python3 agCI_ovf.py law M N SEED       phase-2 law and wrap law for N random tau (lead 1)
M = a | c.  A start tape is  LEAD . units (1, 1 xor tau_i) . 11 . tail(T)  (all counter bits 1, i.e. at an overflow).
"""
import os, random, subprocess, sys
sys.set_int_max_str_digits(1000000)
HERE = os.path.dirname(os.path.abspath(__file__))
DREC = os.path.join(HERE, '_build', 'agCI_drec')
M = {'c': ('1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---', 'D', '1'),
     'a': ('1LB---_0LC0RA_1RD0LB_1RE0LF_1RF1RC_1RB0RD', 'B', '1')}   # a: mirror image, records at its right end

def tail(T): return ('10' * (T + 1))[-T:] if T > 0 else ''      # alternating, ends in 0 (as in the runs)

def run(m, lead, tau, T, T1=10**12, stop=6, vals=None):
    spec, rq, suf = M[m]
    vals = vals or '1' * len(tau)
    D = lead + ''.join(v + str(int(v) ^ int(t)) for v, t in zip(vals, tau)) + '11' + tail(T)
    env = dict(os.environ, INITD=D, SUF=suf, STOPAFTER=str(stop))
    out = subprocess.run(['nice', '-n', '19', DREC, spec, str(T1), '1', rq, str(len(suf))], env=env,
                         capture_output=True, text=True).stdout.split('\n')
    return [l for l in out if l.startswith('L')], [l.split() for l in out if l.startswith('R')]

def post(m, lead, tau, T):
    Ls, R = run(m, lead, tau, T)
    tl = int(Ls[0].split()[1])
    return Ls, [r for r in R if int(r[1]) > tl]

def parse(R):
    """lead / units / b1b0 / tail from 4 consecutive records: b0 = first digit that flips in all 3 transitions."""
    d = [r[5][2:] for r in R[:4]]; n = min(map(len, d))
    B = next(k for k in range(n) if d[0][k] != d[1][k] and d[1][k] != d[2][k] and d[2][k] != d[3][k])
    dd = d[0]; l = 2 if (B - 1) % 2 == 0 else 1
    U = [dd[k:k + 2] for k in range(l, B - 1, 2)]
    return dict(lead=dd[:l], tau=''.join(str(int(u[0]) ^ int(u[1])) for u in U), v=''.join(u[0] for u in U),
                b=dd[B - 1:B + 1], W=len(U), tail=len(dd) - B - 1)

def summarize(m, lead, tau, T):
    Ls, P4 = post(m, lead, tau, T)
    P = parse(P4); t, v = P['tau'], P['v']; k = len(t)
    while k > 0 and t[k - 1] == '1' and v[k - 1] == '0': k -= 1
    return dict(lead=P['lead'], top_tau=t[:k], top_v=v[:k], zeros=len(t) - k, b=P['b'], tail=P['tail'], W=P['W'], nL=len(Ls))

def analyze(m, lead, tau, Ts):
    D = {T: post(m, lead, tau, T)[1][0][5][2:] for T in Ts}; W = len(tau); best = []
    for off in range(4):
        for K in range(W - 1, W + 5):
            rs = []
            for T in Ts:
                pr = [D[T][off + 2 * i:off + 2 * i + 2] for i in range(K)]
                if any(len(p) < 2 for p in pr): rs = None; break
                rs.append((''.join(str(int(p[0]) ^ int(p[1])) for p in pr), int(''.join(p[0] for p in pr), 2) - T // 2))
            if rs and len({x[1] for x in rs}) == 1 and len({x[0][:-1] for x in rs}) == 1:
                best.append((off, K, rs[0][0], rs[0][1]))
    return D, best

def rle(s):
    out = []; i = 0
    while i < len(s):
        j = i
        while j < len(s) and s[j] == s[i]: j += 1
        out.append(s[i] + ('^%d' % (j - i) if j - i > 1 else '')); i = j
    return ' '.join(out)

if __name__ == '__main__':
    cmd, m = sys.argv[1], sys.argv[2]
    if cmd == 'first':
        random.seed(5)
        for lead, nl in (('10', '1'), ('11', '10')):
            ok = bad = 0
            for _ in range(int(sys.argv[3])):
                W = random.randint(1, 16); tau = ''.join(random.choice('01') for _ in range(W)); T = 2 * random.randint(0, 40)
                S = summarize(m, lead, tau, T)
                if (S['lead'] == nl and S['top_tau'] + '1' * S['zeros'] == '0' + tau and S['top_v'] == '0' * len(S['top_tau'])
                        and S['b'] == '00' and S['tail'] == T + 1): ok += 1
                else: bad += 1
            print(m, 'lead', lead, '-> lead', nl, 'tau -> 0.tau, N -> 0, tail T -> T+1:', ok, 'ok', bad, 'bad')
    elif cmd == 'p2':
        lead, tau = sys.argv[3], sys.argv[4]
        if tau.endswith('.txt'): tau = open(tau).read().strip()
        Ts = list(map(int, sys.argv[5:])) or [2, 4, 6, 8]
        D, best = analyze(m, lead, tau, Ts)
        for off, K, s, B in best:
            print('offset', off, 'K', K, 'sigma', rle(s[:-1]), '| B', B, 'bits', rle(bin(B % (1 << K))[2:].zfill(K)), 'B/2^K = %.6f' % (B / 2 ** K))
    elif cmd == 'law':
        random.seed(int(sys.argv[4])); n = int(sys.argv[3]); ok = wt = wok = 0
        for _ in range(n):
            W = random.randint(2, 10); tau = ''.join(random.choice('01') for _ in range(W))
            D, best = analyze(m, '1', tau, [2, 4, 6, 8])
            if not best: continue
            ok += 1; off, K, s, B = max(best, key=lambda x: x[1]); Tw = 2 * ((1 << K) - B)
            if 0 < Tw < 6000:
                wt += 1; D2, b2 = analyze(m, '1', tau, [Tw + 20, Tw + 22, Tw + 24, Tw + 26])
                if any(B2 == B - (1 << K) for _, _, _, B2 in b2): wok += 1
        print(m, 'phase-2 law', ok, 'of', n, '; wrap tested', wt, 'wrap law (count continues as B + T/2 - 2^K)', wok)
