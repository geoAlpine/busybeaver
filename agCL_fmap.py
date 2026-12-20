"""agCL_fmap.py (agent CL, 2026-12-20): the epoch map of F09 written with the macro rules of agCL_rules.rule.
No machine steps here: only the bit-string map f and its 2^k-fold iterate.
  f:  '...' 1^(2m) '..' r   ->   '.'^(2m+3) '11' r          (one counter increment, rule COUNT / START2)
  epoch:  W0 = '.' 1^(2k) X   ->   '.' 1^(2k+2) drop2( f^(2^k)('..' X) )   (START1, START2, COUNT x (2^k-1), OVERFLOW)
Returns None when a precondition fails (then other macro cases occur, e.g. the nested ones; not covered).
  python3 agCL_fmap.py W        (prints W' or FAIL with the step)
  python3 agCL_fmap.py --check FILE   (FILE: lines 'step W' of consecutive canonical configurations, e.g. agCJ_epoch output)"""
import re, sys
def f(w):
    m = re.match(r'\.\.\.((?:11)*)\.\.', w)
    if not m: return None
    return '.' * (len(m.group(1)) + 3) + '11' + w[m.end():]
def epoch(w0):
    m = re.match(r'\.((?:11)*)', w0)
    if not m: return None, 'no leading .'
    k = len(m.group(1)) // 2; x = w0[m.end():]
    w = '..' + x
    for j in range(2 ** k):
        w = f(w)
        if w is None: return None, 'f fails at increment %d of %d' % (j + 1, 2 ** k)
    if not w.startswith('..'): return None, 'overflow precondition'
    return '.' + '1' * (2 * k + 2) + w[2:], None
if __name__ == '__main__':
    if sys.argv[1] == '--check':
        L = [l.split() for l in open(sys.argv[2]) if l.strip() and not l.startswith('#')]
        L = [x for x in L if len(x) == 2]
        ok = bad = na = 0
        for (s0, a), (s1, b) in zip(L, L[1:]):
            r, why = epoch(a)
            if r is None: na += 1
            elif r == b: ok += 1
            else: bad += 1; print('MISMATCH', s0, a, b, r)
        print('agree', ok, 'disagree', bad, 'not covered', na)
    else:
        r, why = epoch(sys.argv[1]); print(r if r is not None else 'FAIL ' + why)
