# agFW_inst.py (agent FW, 2027-01-01): random small birth words, the AGFT maps (agFT_bmap, closed formulas) against a plain
# TM root call (agFT_rootsim, C).  Unlike agFT_inst.enc, the encoder here writes Delta pairs ('X',u,s) correctly:
#   Delta(s b)_u = D3.s with the follower D_u.0 (u >= 4) or D3.3 (u = 1) whose first cell 1 is missing (AGFF §5, G+).
# No machine loop in Python: every TM step is in C.  usage: python3 agFW_inst.py NINST SEED [MAXM] [RULEFILE NRULES]
import sys, random, re, subprocess, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agFT_bmap as bmap
RS = os.environ.get('ROOTSIM', '_build/agFT_rootsim')
WC = {'blank': '', 'one': '1', '11': '11', 'Eb': '11011', 'AEb': '10011', 'Ea': '1101011', 'AEa': '1001011'}
def dcells(t, p, s):
    if t == '3': return {0: '1110', 1: '1010', 2: '11110', 3: '10110'}[s]
    if t == 'D': return ('1' * (p + 2) + '0') if s == 1 else ('10' + '1' * p + '0')
    raise ValueError
def enc(digs, Wc):
    """cells of a digit list + end word; returns None if a borrow meets a cell 0"""
    out = ''; borrow = False
    for d in digs:
        t, p, s = d
        if t == 'X':
            c = dcells('3', 0, s); f = dcells('D', p, 0) if p >= 4 else dcells('3', 0, 3)
            if borrow: c = c[1:]
            out += c + f[1:]; borrow = (p < 4)        # the D3.3 follower borrows from the next digit
            continue
        c = dcells(t, p, s)
        if borrow: c = c[1:]
        out += c; borrow = (t == '3' and s >= 2)
    w = WC[Wc]
    if borrow:
        if not w or w[0] != '1': return None
        w = w[1:]
    return out + w
def root_cells(n, digs, Wc):
    e = enc(digs, Wc)
    return None if e is None else '000' + '1' * n + '0' + e
def tm(cells, lim):
    r = subprocess.run([RS, cells, str(lim)], capture_output=True, text=True).stdout.split()
    if not r or r[0] != 'STEPS': return None, (r[0] if r else 'none')
    return int(r[1]), (r[3] if len(r) > 3 else '')
def rl(cells):
    out = []; i = 0
    while i < len(cells):
        j = i
        while j < len(cells) and cells[j] == cells[i]: j += 1
        out.append('%s^%d' % (cells[i], j - i) if j - i > 1 else cells[i]); i = j
    return ' '.join(out)
def fmtx(digs):
    return ' '.join(('D%d.%d' % (d[1], d[2])) if d[0] == 'D' else ('X%d.%db' % (d[1], d[2])) if d[0] == 'X' else '3.%d' % d[2] for d in digs)
def main():
    N = int(sys.argv[1]); random.seed(int(sys.argv[2])); MAXM = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    rulef = sys.argv[4] if len(sys.argv) > 4 else None; nrules = int(sys.argv[5]) if len(sys.argv) > 5 else 0
    from collections import Counter
    C = Counter(); bad = []; keys = {}; tries = 0; unenc = []
    while sum(C[k] for k in C if k[0] in ('ok', 'bad')) < N and tries < 200 * N:
        tries += 1
        H = random.choice([0, 1, 1, 2, 2, 3]); pre = []
        for h in range(H):
            for _ in range(random.choice([0, 0, 1, 2])): pre.append(('3', 0, random.randint(0, 3)))
            pre.append(('D', random.choice([4, 4, 7, 7, 10, 13, 16]), random.randint(0, 1)))
        nu = random.randint(1, 4); Wc = random.choice(['one', 'AEb', 'AEa', 'Eb', 'Ea', '11'])
        V = [random.randint(0, 3) for _ in range(nu)]
        m = random.randint(2, MAXM); n = 3 * m + 1
        a = dict(n=n, pre=pre, V=V, nu=nu, val=sum(s * 4 ** i for i, s in enumerate(V)), Wc=Wc)
        w = bmap.walk(pre, m)
        if w is None or w[1] < 0: continue
        c, _ = bmap.cap(Wc, nu, a['val'])
        if not (1 <= c <= 2 ** w[1]): continue        # exactly one RA in the call, at its last V tick
        cells = root_cells(n, pre + [('3', 0, s) for s in V], Wc)
        if cells is None: continue
        pr, err = bmap.birth_all(a)
        if err: C[('err', err)] += 1; continue
        n2, digs, W2, desc = pr
        hasX = any(d[0] == 'X' for d in digs)
        pc = root_cells(n2, digs, W2)
        if pc is None and W2 == 'blank' and digs and digs[-1][0] == '3' and digs[-1][2] >= 2:
            # FO-1 convention: a top D3.2 / D3.3 under a blank W is the E_a / A(E_a) pseudo-digit word
            pc = root_cells(n2, digs[:-1], 'Ea' if digs[-1][2] == 2 else 'AEa'); desc = desc + ' EXTtop'
        if pc is None:
            C[('unenc', W2)] += 1
            continue
        st, out = tm(cells, 2 * 10 ** 7)
        if st is None: C[('tm', out)] += 1; continue
        ok = pc.rstrip('0') == out.rstrip('0')
        shape = re.sub(r'\d+', '#', desc)
        C[('ok' if ok else 'bad', shape.split()[0] + (' X' if hasX else '') + (' EXTtop' if 'EXTtop' in desc else ''))] += 1
        if not ok: bad.append((n, bmap.fmt(pre), V, Wc, desc, n2, fmtx(digs), W2, out))
        k = shape + ' W=' + Wc + (' X' if hasX else '') + (' root' if not pre else '')
        if ok and k not in keys: keys[k] = (desc, n, bmap.fmt(pre), V, Wc, n2, fmtx(digs), W2, cells, out, st)
    for k, v in sorted(C.items(), key=str): print(v, k)
    print('shapes', len(keys), 'bad', len(bad))
    for b in bad[:20]: print('BAD', b)
    if rulef:
        sel = [k for k in sorted(keys) if ' X' in k][:nrules]
        sel += [k for k in sorted(keys) if ' X' not in k][:max(0, nrules - len(sel))]
        with open(rulef, 'w') as f:
            f.write('# %s (agent FW, 2027-01-01): whole root calls of F15 with one birth, on small concrete words; P = the root\n' % os.path.basename(rulef))
            f.write('# return, Q = the AGFT maps\' prediction with Delta pairs encoded as in G+ (agFW_inst.py), proof = plain STEP.\n')
            f.write('SPEC 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF\n')
            for idx, k in enumerate(sel):
                desc, n, pre, V, Wc, n2, digs, W2, cells, out, st = keys[k]
                f.write('# %s :  n=%d  %s | V(lsd first)=%s  W=%s   ->  n=%d  %s  W=%s\n' % (desc, n, pre, V, Wc, n2, digs, W2))
                f.write('RULE FW%02d DIRECT\nP A $ | %s $\nQ A $ | %s $\nSTEP %d\nEND\n' % (idx, rl(cells.rstrip('0')), rl(out.rstrip('0')), st))
        print('wrote', len(sel), 'rules')
main()
