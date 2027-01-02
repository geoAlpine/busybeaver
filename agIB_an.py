#!/usr/bin/env python3
"""agIB_an.py (agent IB, 2027-01-02): text only. Reads the IBX / IBD / IBF lines printed by agIB_seg (env IB, IBD) and
summarises them; no machine step is done here.

  agIB_an.py token FILES   token cut: (head h, eaten token width/counter, end) -> (calls at g0, pattern, written cells)
  agIB_an.py fun FILES     is one boundary record a function of (the bit, the other record)?  both directions, lookahead 0..3
  agIB_an.py modes FILES   digit cut: modes, tiles (bit, mode_in) -> mode_out, affine fit of the count per parity class
  agIB_an.py gen FILES     the TILE lines for agIB_tile.c (prefix . period^m forms)
  agIB_an.py g0 FILES      calls into the created word (crossings >E0 of g0) against the mode at the token's right end z0
Records: a boundary record is the time-ordered list of crossings ('>' right, '<' left; the new state; the cell read).
Letters: X = >E1<A1, C = >C1<A1, B = >B1<D1, Y = >E1<A0>B1<D1; the lead <Db (the first crossing) is kept apart.
A mode is (lead, letter sequence, all counts but the last); its count is the last count.
"""
import sys, re, collections
from fractions import Fraction as F

LET = {'>E1<A1': 'X', '>C1<A1': 'C', '>B1<D1': 'B', '>E1<A0>B1<D1': 'Y', '>B0<C1': 's', '>A1<D0': 'a', '>E0<D1': 'p',
       '>E0<D0': 'q', '>A0<D0': 'A'}
BLK = {'X': '>E1<A1', 'C': '>C1<A1', 'B': '>B1<D1', 'Y': '>E1<A0>B1<D1'}


def rec(p):
    if p == '.':
        return None, []
    lead = None; out = []
    for it in p.split(','):
        if it.endswith('!'):
            raise ValueError('record overflow')
        m = re.match(r'^\((.*);(.*)\)\*(\d+)$', it)
        if m:
            out.append(('(' + LET.get(m.group(1), '?') + LET.get(m.group(2), '?') + ')', int(m.group(3)))); continue
        m = re.match(r'^(.*)\*(\d+)$', it); c = 1
        if m:
            it, c = m.group(1), int(m.group(2))
        if it in ('<D0', '<D1') and not out and lead is None:
            lead = it[2]; continue
        out.append((LET.get(it, '?' + it), c))
    mg = []
    for l, c in out:
        if mg and mg[-1][0] == l: mg[-1] = (l, mg[-1][1] + c)
        else: mg.append((l, c))
    return lead, mg


def seq(r): return ''.join(l for l, c in r)
def cnts(r): return tuple(c for l, c in r)


def parse_ibd(fn):
    for line in open(fn, errors='replace'):
        if not line.startswith('IBD '): continue
        head, rest = line.rstrip('\n').split(' : ')
        f = dict(kv.split('=', 1) for kv in head.split()[1:])
        yield f, [(int(x), p) for x, p in (it.split('=', 1) for it in rest.split())]


SKIPPED = [0]


def eats(fns):
    """every h = 2 eat that ends in a contract return: (fields, records u, o, o+2, ..., o+2q (= z0), g0; q; counter)"""
    for fn in fns:
        for f, bd in parse_ibd(fn):
            if f['h'] != '2' or f['end'] != 'ret': continue
            w, r = f['tok'].split('/'); odd = w.endswith('o'); wn = int(w.rstrip('o'))
            q = (wn - 4) // 2 if not odd else (wn - 3) // 2 - 1
            try: recs = [rec(p) for x, p in bd]
            except ValueError:
                SKIPPED[0] += 1; continue   # a record whose print buffer overflowed ('!'): not used
            assert len(recs) == q + 3
            yield f, recs, q, int(r), bd


def mode(rc):
    lead, r = rc
    if not r: return (lead, '', ()), None
    return (lead, seq(r), tuple(c for l, c in r[:-1])), r[-1][1]


def fit(pairs):
    res = {}
    for par in (0, 1):
        pts = sorted(set(p for p in pairs if p[0] is not None and p[0] % 2 == par))
        if not pts: continue
        if len(pts) == 1: res[par] = ('1pt', pts[0]); continue
        (x0, y0), (x1, y1) = pts[0], pts[-1]
        a = F(y1 - y0, x1 - x0); b = F(y0) - a * x0
        res[par] = (str(a), str(b), len(pts)) if all(F(y) == a * x + b for x, y in pts) else ('NONAFFINE', pts[:6])
    return res


def tiles(fns):
    T = collections.defaultdict(list); modes = collections.Counter()
    for f, recs, q, r, bd in eats(fns):
        for j in range(q):
            bit = (r >> (q - 1 - j)) & 1
            mi, ni = mode(recs[1 + j]); mo, no = mode(recs[2 + j])
            T[(bit, mi, mo)].append((ni, no)); modes[mi] += 1; modes[mo] += 1
    return T, modes


def cmd_modes(fns):
    T, modes = tiles(fns); bad = 0
    print('distinct modes', len(modes)); print('distinct tiles (bit, mode_in, mode_out)', len(T))
    for k in sorted(T, key=lambda k: -len(T[k])):
        ft = fit(T[k])
        if any(isinstance(v, tuple) and v[0] == 'NONAFFINE' for v in ft.values()): bad += 1
        print(len(T[k]), 'bit=%d' % k[0], 'in=', k[1], 'out=', k[2], ft)
    print('non-affine tiles', bad, '| eats skipped (overflowed record):', SKIPPED[0])


def cmd_fun(fns):
    for d in ('RL', 'LR'):
        for la in range(4):
            T = collections.defaultdict(collections.Counter)
            for f, recs, q, r, bd in eats(fns):
                bits = [(r >> (q - 1 - j)) & 1 for j in range(q)]
                for j in range(q):
                    lr = recs[1 + j]; rr = recs[2 + j]
                    win = tuple(bits[j - i] if j - i >= 0 else 'H' for i in range(la, 0, -1)) + (bits[j],)
                    key, val = ((win, str(rr)), str(lr)) if d == 'RL' else ((win, str(lr)), str(rr))
                    T[key][val] += 1
            print(d, 'left lookahead', la, 'non-functional', sum(1 for k in T if len(T[k]) > 1), 'of', len(T))


def _items(s):
    return re.findall(r'\([A-Z]+\)|[A-Z]', s)


def _rec(lead, s, cs):
    out = ('<D' + lead) if lead else ''
    it = _items(s); assert len(it) == len(cs)
    for l, c in zip(it, cs): out += ''.join(BLK[x] for x in l.strip('()')) * c
    return out


def cmd_gen(fns):
    T, _ = tiles(fns); tid = 0
    for (bit, mi, mo), pairs in sorted(T.items(), key=lambda kv: -len(kv[1])):
        (li, ls, lc), (ro, rs, rc) = mi, mo
        classes = {}
        for ni, no in pairs: classes.setdefault(None if ni is None else ni % 2, set()).add((ni, no))
        for par, pts in classes.items():
            pts = sorted(pts); tid += 1
            if par is None or len(pts) == 1:
                ni, no = pts[0]
                Lr = _rec(li, ls, lc + ((ni,) if ni is not None else ())); Rr = _rec(ro, rs, rc + ((no,) if no is not None else ()))
                print('TILE %d %d 1pt | %s - | %s - # n_in=%s n_out=%s' % (tid, bit, Lr or '-', Rr or '-', ni, no)); continue
            (x0, y0), (x1, y1) = pts[0], pts[-1]; a = F(y1 - y0, x1 - x0); b = F(y0) - a * x0
            assert all(F(y) == a * x + b for x, y in pts)
            c0 = a * x0 + b; k = 2 * a; assert c0.denominator == 1 and k.denominator == 1
            lastL = ''.join(BLK[x] for x in _items(ls)[-1].strip('()')); lastR = ''.join(BLK[x] for x in _items(rs)[-1].strip('()'))
            print('TILE %d %d m | %s %s | %s %s # n_in=%d+2m n_out=%s+%sm (%d points, n_in %d..%d)' % (
                tid, bit, _rec(li, ls, lc + (x0,)), lastL * 2, _rec(ro, rs, rc + (int(c0),)), (lastR * int(k)) or '-', x0, c0, k, len(pts), x0, x1))


def _ncalls(p):
    n = 0
    for it in p.split(','):
        m = re.match(r'^\((.*);(.*)\)\*(\d+)$', it)
        if m: n += int(m.group(3)) * ((m.group(1)[:3] == '>E0') + (m.group(2)[:3] == '>E0')); continue
        m = re.match(r'^(.*)\*(\d+)$', it); c = 1
        if m: it, c = m.group(1), int(m.group(2))
        n += c * it.count('>E0')
    return n


def cmd_g0(fns):
    T = collections.defaultdict(list); tok = collections.Counter(); wmax = 0
    for f, recs, q, r, bd in eats(fns):
        mz, nz = mode(recs[q + 1]); T[mz].append((nz, _ncalls(bd[-1][1])))
        tok[f['tok']] += 1; wmax = max(wmax, int(f['tok'].split('/')[0].rstrip('o')))
    print('h2 eats', sum(tok.values()), 'distinct eaten (width, counter)', len(tok), 'max width', wmax)
    for k in sorted(T, key=lambda k: -len(T[k])):
        nz0 = [c for n, c in T[k] if n is None]
        print(len(T[k]), 'z0 mode', k, '-> calls at g0', fit(T[k]) if not nz0 else sorted(set(nz0)))


def cmd_token(fns):
    d = collections.defaultdict(collections.Counter)
    for fn in fns:
        for line in open(fn, errors='replace'):
            if not line.startswith('IBX ') or ' k=1 ' not in line: continue
            f = dict(kv.split('=', 1) for kv in line.split()[1:] if '=' in kv)
            d[(f['h'], f['tok'], f['end'])][(_ncalls(f['pat']) if f['pat'] != '.' else 0, f['out'])] += 1
    nd = sum(1 for k in d if len(d[k]) > 1)
    widths = sorted(set(int(k[1].split('/')[0].rstrip('o')) for k in d))
    print('token-cut keys (h, width/counter, end):', len(d), 'non-deterministic:', nd, 'widths:', widths)
    for k in sorted(d, key=lambda k: (k[0], int(k[1].split('/')[0].rstrip('o')), int(k[1].split('/')[1]))):
        if k[0] == '2' and k[2] == 'ret': print(k, dict(d[k]))


if __name__ == '__main__':
    {'token': cmd_token, 'fun': cmd_fun, 'modes': cmd_modes, 'gen': cmd_gen, 'g0': cmd_g0}[sys.argv[1]](sys.argv[2:])
