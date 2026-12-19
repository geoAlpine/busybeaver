"""agBN_gen.py (agent BN): writes the JOB file for agBN_auto (CONT and life_1 rules of the families
F1: Z = C(2)^i H(1) C(0)^j E1(0) and F2: Z = C(2)^i C(-1) C(0)^j E1(0)), and the level-induction and whole-life rules
(written here from templates; every one is checked by rule_check).  String building only, no machine stepping."""
import sys
T = {'C-1': '1', 'E1': '01', 'PI': '110110111', 'Q': '111'}
for y in range(0, 20):
    T['C%d' % y] = '011' * y + '0111'; T['H%d' % y] = '011' * y + '0'; T['E1_%d' % y] = '011' * y + '01'; T['E0_%d' % y] = '011' * y
T['P2'] = '110110'
def r(tpl):
    """tpl: list of (token, exponent) ; exponent int or str like 'n+1'"""
    out = []
    for t, e in tpl:
        w = T[t] if t in T else t
        if isinstance(e, int):
            if e: out.append(w * e)
        else: out.append('%s^%s' % (w, e))
    return ' '.join(x for x in out if x)
def t(s):
    """'PI C4^n H3 C2^p H1 C0^m E1' -> template"""
    out = []
    for x in s.split():
        if '^' in x: a, b = x.split('^'); out.append((a, int(b) if b.isdigit() else b))
        else: out.append((x, 1))
    return out
def cont(name, X, Y): return 'JOB %s PAIR\nP B 100100 | 0 10110 %s $\nQ B | 0 10110 %s $\n' % (name, r(t(X)), r(t(Y)))
def life1(name, Z, X): return 'JOB %s PAIR\nP A | 0 110 1 %s $\nQ B | 0 10110 %s $\n' % (name, r(t(Z)), r(t(X)))
F1_CONT = [
    ('NCA', 'PI C4^n H3 C2^p C2 H1 C0^m E1', 'PI C4^n C4 H3 C2^p H1 C0^m E1'),
    ('NCT1', 'PI C4^n H3 H1 C0^m C0 E1', 'PI C4^n C4 H2 C-1 C0^m E1'),
    ('NCT1Z', 'PI C4^n H3 H1 E1', 'PI C4^n C4 E1_2'),
    ('NCT2', 'PI C4^n H2 C-1 C0^m C0 E1', 'PI C4^n C2 C0 H1 C0^m E1'),
    ('NCT2Z', 'PI C4^n H2 C-1 E1', 'PI C4^n C2 E1_2'),
    ('NCB', 'PI C4^n C2 C0 C2^p H1 C0^m C0 E1', 'PI C4^n C2 C0 C2^p C2 H1 C0^m E1'),
    ('NCT3', 'PI C4^n C2 C0 C2^p H1 E1', 'PI C4^n C2 C0 C2^p E1_4'),
    ('NCT4', 'PI C4^n C2 C0 C2^p E1_4', 'PI C4^n C2 C0 C2^p C4 C0 E1'),
    ('NCC', 'PI C4^n C2 C0 C2^p C4 C0^m E1', 'PI C4^n C2 C0 C2^p C4 C0^m C0 C0 E1'),
    ('NCE2', 'PI C4^n E1_2', 'PI C4^n C2 C0 E1'),
    ('NCC2', 'PI C4^n C2 C0^m E1', 'PI C4^n C2 C0^m C0 C0 E1'),
    ('NCE2B', 'PI C4^n C2 E1_2', 'PI C4^n C2 C2 C0 E1'),
    ('NCC3', 'PI C4^n C2 C2 C0^m E1', 'PI C4^n C2 C2 C0^m C0 C0 E1'),
    ('NDB', 'Q C2^p H1 C0^m C0 E1', 'Q C2^p C2 H1 C0^m E1'),
    ('NDT3', 'Q C2^p H1 E1', 'Q C2^p E1_4'),
    ('NDT4', 'Q C2^p E1_4', 'Q C2^p C4 C0 E1'),
    ('NDC', 'Q C2^p C4 C0^m E1', 'Q C2^p C4 C0^m C0 C0 E1'),
]
F1_L1 = [
    ('NL1S1', 'C2^p C2 C2 H1 C0^m E1', 'PI H3 C2^p H1 C0^m E1'),
    ('NL1S2', 'C2 H1 C0^m C0 E1', 'PI H2 C-1 C0^m E1'),
    ('NL1S3', 'C2 H1 E1', 'PI E1_2'),
    ('NL1S4', 'H1 C0^m C0 E1', 'Q H1 C0^m E1'),
    ('NL1S5', 'H1 E1', 'P2 C-1'),
]
if __name__ == '__main__':
    what = sys.argv[1]
    if what == 'f1jobs':
        for nm, a, b in F1_CONT: print(cont(nm, a, b))
        for nm, a, b in F1_L1: print(life1(nm, a, b))

# ---------------- level inductions (Y') and whole lives ----------------
# Y'(k): P  A | 011011^k 01101 Z $   (head at the pair cell c, EMPTY left window: k RA pairs, life_1 at c+6k, k CONTs)
#        Q  B | 0 10110 X $          (X = T_{k-1}(Z); the head is back at c, one step before the life's last step)
# LIFE : P  A 1 | 011011^k 01101 Z $  ->  APPLY Y', STEP 1  ->  Q  A | 1 1 10110 X $   (birth with n = 2k+1)
def yrule(name, k, Z, X, proof, ind=None):
    P = 'A | %s 01101 %s $' % (('011011^%s' % k) if k not in ('0', 0) else '', r(t(Z)))
    Q = 'B | 0 10110 %s $' % r(t(X))
    head = 'RULE %s INDUCTION %s' % (name, ind) if ind else 'RULE %s DIRECT' % name
    return '%s\nP %s\nQ %s\n%s\nEND\n' % (head, ' '.join(P.split()), Q, proof)
def life(name, yname, k, Z, X):
    P = 'A 1 | %s 01101 %s $' % (('011011^%s' % k) if k not in ('0', 0) else '', r(t(Z)))
    Q = 'A | 1 1 10110 %s $' % r(t(X))
    return 'RULE %s DIRECT\nP %s\nQ %s\nAPPLY %s\nSTEP 1\nEND\n' % (name, ' '.join(P.split()), Q, yname)
F1_Y = []   # (yname, k, Z, X, proof, ind, makelife)
def Y(*a): F1_Y.append(a)
# S1: i = n+p+2 >= 2 (phase A: n CA steps), any j = m
Y('NYA', 'n', 'C2^n C2^p C2 C2 H1 C0^m E1', 'PI C4^n H3 C2^p H1 C0^m E1',
  'BASE\nAPPLY NL1S1\nINDSTEP\nSTEP 6\nAPPLY NYA p:=p+1\nAPPLY NCA', 'n', 1)
# S1, j >= 1: transition CT1 at k = a+1  (a = n, i = n+2, j = m+1)
Y('NYT1', 'n+1', 'C2^n C2 C2 H1 C0^m C0 E1', 'PI C4^n C4 H2 C-1 C0^m E1',
  'STEP 6\nAPPLY NYA p:=0 m:=m+1\nAPPLY NCT1', None, 1)
# S1, j >= 2: CT2 at k = a+2 (base of phase B)
Y('NYT2', 'n+2', 'C2^n C2 C2 H1 C0^m C0 C0 E1', 'PI C4^n C4 C2 C0 H1 C0^m E1',
  'STEP 6\nAPPLY NYT1 m:=m+1\nAPPLY NCT2 n:=n+1', None, 0)
# S1 phase B: i = p+2, j = n+m+2, k = p+2+n
Y('NYB', 'n+p+2', 'C2^p C2 C2 H1 C0^n C0^m C0 C0 E1', 'PI C4^p C4 C2 C0 C2^n H1 C0^m E1',
  'BASE\nAPPLY NYT2 n:=p\nINDSTEP\nSTEP 6\nAPPLY NYB m:=m+1\nAPPLY NCB n:=p+1 p:=n', 'n', 1)
# S1 CT3: j = n+2, k = p+n+3
Y('NYT3', 'n+p+3', 'C2^p C2 C2 H1 C0^n C0 C0 E1', 'PI C4^p C4 C2 C0 C2^n E1_4',
  'STEP 6\nAPPLY NYB m:=0\nAPPLY NCT3 n:=p+1 p:=n', None, 1)
Y('NYT4', 'n+p+4', 'C2^p C2 C2 H1 C0^n C0 C0 E1', 'PI C4^p C4 C2 C0 C2^n C4 C0 E1',
  'STEP 6\nAPPLY NYT3\nAPPLY NCT4 n:=p+1 p:=n', None, 0)
Y('NYC', 'm+n+p+4', 'C2^p C2 C2 H1 C0^n C0 C0 E1', 'PI C4^p C4 C2 C0 C2^n C4 C0^2m C0 E1',
  'BASE\nAPPLY NYT4\nINDSTEP\nSTEP 6\nAPPLY NYC\nAPPLY NCC n:=p+1 p:=n m:=2m+1', 'm', 1)
# S1, j = 1
Y('NYT2Z', 'n+2', 'C2^n C2 C2 H1 C0 E1', 'PI C4^n C4 C2 E1_2',
  'STEP 6\nAPPLY NYT1 m:=0\nAPPLY NCT2Z n:=n+1', None, 1)
Y('NYE2B', 'n+3', 'C2^n C2 C2 H1 C0 E1', 'PI C4^n C4 C2 C2 C0 E1',
  'STEP 6\nAPPLY NYT2Z\nAPPLY NCE2B n:=n+1', None, 0)
Y('NYC3', 'm+n+3', 'C2^n C2 C2 H1 C0 E1', 'PI C4^n C4 C2 C2 C0^2m C0 E1',
  'BASE\nAPPLY NYE2B\nINDSTEP\nSTEP 6\nAPPLY NYC3\nAPPLY NCC3 n:=n+1 m:=2m+1', 'm', 1)
# S1, j = 0
Y('NYT1Z', 'n+1', 'C2^n C2 C2 H1 E1', 'PI C4^n C4 E1_2',
  'STEP 6\nAPPLY NYA p:=0 m:=0\nAPPLY NCT1Z', None, 1)
Y('NYE2', 'n+2', 'C2^n C2 C2 H1 E1', 'PI C4^n C4 C2 C0 E1',
  'STEP 6\nAPPLY NYT1Z\nAPPLY NCE2 n:=n+1', None, 0)
Y('NYC2', 'm+n+2', 'C2^n C2 C2 H1 E1', 'PI C4^n C4 C2 C0^2m C0 E1',
  'BASE\nAPPLY NYE2\nINDSTEP\nSTEP 6\nAPPLY NYC2\nAPPLY NCC2 n:=n+1 m:=2m+1', 'm', 1)
# S2: i = 1, j = m+1 >= 1
Y('NY2L', '0', 'C2 H1 C0^m C0 E1', 'PI H2 C-1 C0^m E1', 'APPLY NL1S2', None, 1)
Y('NY2T2', '1', 'C2 H1 C0^m C0 C0 E1', 'PI C2 C0 H1 C0^m E1', 'STEP 6\nAPPLY NL1S2 m:=m+1\nAPPLY NCT2 n:=0', None, 0)
Y('NY2B', 'n+1', 'C2 H1 C0^n C0^m C0 C0 E1', 'PI C2 C0 C2^n H1 C0^m E1',
  'BASE\nAPPLY NY2T2\nINDSTEP\nSTEP 6\nAPPLY NY2B m:=m+1\nAPPLY NCB n:=0 p:=n', 'n', 1)
Y('NY2T3', 'n+2', 'C2 H1 C0^n C0 C0 E1', 'PI C2 C0 C2^n E1_4', 'STEP 6\nAPPLY NY2B m:=0\nAPPLY NCT3 n:=0 p:=n', None, 1)
Y('NY2T4', 'n+3', 'C2 H1 C0^n C0 C0 E1', 'PI C2 C0 C2^n C4 C0 E1', 'STEP 6\nAPPLY NY2T3\nAPPLY NCT4 n:=0 p:=n', None, 0)
Y('NY2C', 'm+n+3', 'C2 H1 C0^n C0 C0 E1', 'PI C2 C0 C2^n C4 C0^2m C0 E1',
  'BASE\nAPPLY NY2T4\nINDSTEP\nSTEP 6\nAPPLY NY2C\nAPPLY NCC n:=0 p:=n m:=2m+1', 'm', 1)
Y('NY2T2Z', '1', 'C2 H1 C0 E1', 'PI C2 E1_2', 'STEP 6\nAPPLY NL1S2 m:=0\nAPPLY NCT2Z n:=0', None, 1)
Y('NY2E2B', '2', 'C2 H1 C0 E1', 'PI C2 C2 C0 E1', 'STEP 6\nAPPLY NY2T2Z\nAPPLY NCE2B n:=0', None, 0)
Y('NY2C3', 'm+2', 'C2 H1 C0 E1', 'PI C2 C2 C0^2m C0 E1',
  'BASE\nAPPLY NY2E2B\nINDSTEP\nSTEP 6\nAPPLY NY2C3\nAPPLY NCC3 n:=0 m:=2m+1', 'm', 1)
# S3: i = 1, j = 0
Y('NY3L', '0', 'C2 H1 E1', 'PI E1_2', 'APPLY NL1S3', None, 1)
Y('NY3E2', '1', 'C2 H1 E1', 'PI C2 C0 E1', 'STEP 6\nAPPLY NL1S3\nAPPLY NCE2 n:=0', None, 0)
Y('NY3C2', 'm+1', 'C2 H1 E1', 'PI C2 C0^2m C0 E1',
  'BASE\nAPPLY NY3E2\nINDSTEP\nSTEP 6\nAPPLY NY3C2\nAPPLY NCC2 n:=0 m:=2m+1', 'm', 1)
# S4: i = 0, j = n+m+1 >= 1
Y('NY4B', 'n', 'H1 C0^n C0^m C0 E1', 'Q C2^n H1 C0^m E1',
  'BASE\nAPPLY NL1S4\nINDSTEP\nSTEP 6\nAPPLY NY4B m:=m+1\nAPPLY NDB p:=n', 'n', 1)
Y('NY4T3', 'n+1', 'H1 C0^n C0 E1', 'Q C2^n E1_4', 'STEP 6\nAPPLY NY4B m:=0\nAPPLY NDT3 p:=n', None, 1)
Y('NY4T4', 'n+2', 'H1 C0^n C0 E1', 'Q C2^n C4 C0 E1', 'STEP 6\nAPPLY NY4T3\nAPPLY NDT4 p:=n', None, 0)
Y('NY4C', 'm+n+2', 'H1 C0^n C0 E1', 'Q C2^n C4 C0^2m C0 E1',
  'BASE\nAPPLY NY4T4\nINDSTEP\nSTEP 6\nAPPLY NY4C\nAPPLY NDC p:=n m:=2m+1', 'm', 1)
# S5: i = 0, j = 0
Y('NY5L', '0', 'H1 E1', 'P2 C-1', 'APPLY NL1S5', None, 1)
Y('NY5V', '1', 'H1 E1', 'PI C0 E1', 'STEP 6\nAPPLY NL1S5\nAPPLY KCV p:=0', None, 0)
Y('NY5P', 'm+1', 'H1 E1', 'PI C0^2m C0 E1',
  'BASE\nAPPLY NY5V\nINDSTEP\nSTEP 6\nAPPLY NY5P\nAPPLY KCP p:=0 m:=2m+1', 'm', 1)
def emit_y(L):
    out = []
    for (nm, k, Z, X, pf, ind, mk) in L:
        out.append(yrule(nm, k, Z, X, pf, ind))
        if mk: out.append(life(nm.replace('NY', 'NLIFE', 1), nm, k, Z, X))
    return ''.join(out)
if __name__ == '__main__' and sys.argv[1] == 'f1y':
    print(emit_y(F1_Y))
