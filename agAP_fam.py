# agAP_fam.py (agent AP, 2026-12-19): phase ends of machine #9 at the level of FAMILIES (OBSERVED only).
# A phase tape is  left_L  U^x  mid  V^y  tail : the left cycle L in {A,B,C,D} (it alone fixes the period) and the
# decoration M = (mid, V word, tail) between the U run and the V run (MA, MB, MC as in the base templates, or
# M4(c) = mid 010100010001 (0101010100)^c 01 with V 0101000100, tail 0101).  For each L, k = 0..|dx|-1, par = 0,1 and each M
# asked for, the tape left_L U^(C0+k) M with V count N0+par is run by agAP_tpl (C), and the next family (L', M') is printed.
# This script only builds tapes (strings) and starts the C program.
#   python3 agAP_fam.py TEMPLATES.json OUTFILE N0 "L list" "M list" [MAXSTEPS]      M list e.g. "MA MB MC M4:38"
import sys, os, re, json, subprocess
TF, OUT, N0, LL, ML = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4].split(), sys.argv[5].split()
MAX = sys.argv[6] if len(sys.argv) > 6 else '3e10'
C0 = 20; PER = {6464: 'A', 2624: 'B', 8736: 'C', 192: 'D'}
d = json.load(open(TF)); R = {v['name']: v['ref'] for v in d.values()}
def parts(r):
    i = [j for j, t in enumerate(r) if '^' in t]
    return r[0], ''.join(r[1:i[0]]), r[i[0]].split('^')[0], ''.join(r[i[0] + 1:i[1]]), r[i[1]].split('^')[0], ''.join(r[i[1] + 1:])
MIDS = {'MA': parts(R['A'])[3:], 'MB': parts(R['B'])[3:], 'MC': parts(R['C'])[3:]}
def mid(name):
    if name.startswith('M4:'):
        c = int(name[3:]); return ('010100010001' + '0101010100' * c + '01', '0101000100', '0101')
    if name.startswith('F:'):
        a, V, t = name[2:].split('|'); pre, w, c, suf = a.split(':'); return (pre + w * int(c) + suf, V, t)
    return MIDS[name]
def classify(m, V, t):
    for k, v in MIDS.items():
        if (m, V, t) == v: return k
    g = re.fullmatch(r'010100010001((?:0101010100)*)01', m)
    if g and V == '0101000100' and t == '0101': return 'M4:%d' % (len(g.group(1)) // 10)
    # generic: the longest run of a 10-periodic word inside mid -> F:prefix:word:c:suffix|V|tail
    best = None
    for i in range(len(m)):
        j = i
        while j + 10 < len(m) and m[j] == m[j + 10]: j += 1
        c = (j + 10 - i) // 10
        if c >= 3 and (best is None or c > best[1]): best = (i, c)
    if best:
        i, c = best; return 'F:%s:%s:%d:%s|%s|%s' % (m[:i], m[i:i + 10], c, m[i + 10 * c:], V, t)
    return 'OTHER:%s|%s|%s' % (m, V, t)
DX = {'A': 100, 'B': 40, 'C': 132, 'D': 3}
done = set()
if os.path.exists(OUT):
    for l in open(OUT): f = l.split(); done.add((f[0], f[1], f[2], f[3]))
fo = open(OUT, 'a'); tmp = OUT + '.tape'
for L in LL:
    st, left, U, _, _, _ = parts(R[L])
    for M in ML:
        mm, V, t = mid(M)
        for k in range(DX[L]):
            for par in (0, 1):
                if (L, str(k), str(par), M) in done: continue
                N = N0 + par
                open(tmp, 'w').write('[%s]%s%s%s%s%s\n' % (st, left, U * (C0 + k), mm, V * N, t))
                r = subprocess.run(['nice', '-n', '19', './_build/agAP_tpl', tmp, MAX], capture_output=True, text=True, env=dict(os.environ, MINX=str(N // 4)))
                res = 'NONE ' + ' / '.join(r.stdout.strip().split('\n'))[:150]
                for l in r.stdout.split('\n'):
                    if l.startswith('TPL'): f = l.split(); dev, x, y = int(f[3]), int(f[9]), int(f[11])
                    if l.startswith('REF'):
                        ref = l.split()[1:]; p = parts(ref)
                        res = '%s %s x=%d y=%d' % (PER.get(dev, 'P%d' % dev), classify(p[3], p[4], p[5]), x, y)
                fo.write('%s %d %d %s -> %s\n' % (L, k, par, M, res)); fo.flush()
