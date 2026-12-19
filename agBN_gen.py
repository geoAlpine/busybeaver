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
            if e:
                lw = w * e
                out.append(' '.join(lw[i:i + 30] for i in range(0, len(lw), 30)))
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

# ---------------- family F2: Z = C(2)^i C(-1) C(0)^j E1(0), i >= 1 (i = 0 is not a (Pi) birth) ----------------
T['P6'] = '110' * 6; T['P8'] = '110' * 8; T['P10'] = '110' * 10; T['P12'] = '110' * 12; T['P14'] = '110' * 14; T['P16'] = '110' * 16
W3 = 'PI C4^n C14 C0 C2 C0'          # i >= 3, phase B' prefix
W2 = 'P12 Q C0 C2 C0'                # i = 2
W1 = 'PI C0'                         # i = 1
F2_CONT = [
    # i >= 3 (n = number of C4 tokens = i - 3 after phase A)
    ('GCA', 'PI C4^n H3 C2^p C2 C2 C-1 C0^m E1', 'PI C4^n C4 H3 C2^p C2 C-1 C0^m E1'),
    ('GT1', 'PI C4^n H3 C2 C-1 C0^m C0 C0 C0 E1', 'PI C4^n H8 C2 H1 C0^m E1'),
    ('GT2', 'PI C4^n H8 C2 H1 C0^m E1', 'PI C4^n H12 C0 H1 C0^m E1'),
    ('GT3', 'PI C4^n H12 C0 H1 C0^m E1', 'PI C4^n C14 C0 H0 C0^m E1'),
    ('GT4', 'PI C4^n C14 C0 H0 C0^m C0 C0 E1', W3 + ' C-1 C0^m E1'),
    ('GB', W3 + ' C2^p C-1 C0^m C0 E1', W3 + ' C2^p C2 C-1 C0^m E1'),
    ('GT5', W3 + ' C2^p C-1 E1', W3 + ' C2^p E0_3'),
    ('GT6', W3 + ' C2^p E0_3', W3 + ' C2^p C4 E1'),
    ('GC', W3 + ' C2^p C4 C0^m E1', W3 + ' C2^p C4 C0^m C0 C0 E1'),
    ('GJ4A', 'PI C4^n C14 C0 H0 C0 E1', 'PI C4^n C14 C0 C2 E0_1'),
    ('GJ4B', 'PI C4^n C14 C0 C2 E0_1', 'PI C4^n C14 C0 C2 C2 E1'),
    ('GJ4C', 'PI C4^n C14 C0 C2 C2 C0^m E1', 'PI C4^n C14 C0 C2 C2 C0^m C0 C0 E1'),
    ('GJ3A', 'PI C4^n C14 C0 H0 E1', 'PI C4^n C14 C0 C2 E1'),
    ('GJ3C', 'PI C4^n C14 C0 C2 C0^m E1', 'PI C4^n C14 C0 C2 C0^m C0 C0 E1'),
    ('GJ2A', 'PI C4^n H3 C2 C-1 C0 C0 E1', 'PI C4^n H8 E1_4'),
    ('GJ2B', 'PI C4^n H8 E1_4', 'PI C4^n H12 E1_2'),
    ('GJ2C', 'PI C4^n H12 E1_2', 'PI C4^n H16 E1'),
    ('GJ2D', 'PI C4^n H16 E1', 'PI C4^n C18 E1'),
    ('GJ2Z', 'PI C4^n C18 C0^m E1', 'PI C4^n C18 C0^m C0 C0 E1'),
    ('GJ1A', 'PI C4^n H3 C2 C-1 C0 E1', 'PI C4^n H10 C0 E1'),
    ('GJ1B', 'PI C4^n H10 C0 E1', 'PI C4^n C12 E0_1'),
    ('GJ1C', 'PI C4^n C12 E0_1', 'PI C4^n C12 C2 E1'),
    ('GJ1Z', 'PI C4^n C12 C2 C0^m E1', 'PI C4^n C12 C2 C0^m C0 C0 E1'),
    ('GJ0A', 'PI C4^n H3 C2 C-1 E1', 'PI C4^n C4 H2 E0_2'),
    ('GJ0B', 'PI C4^n C4 H2 E0_2', 'PI C4^n C4 E0_6'),
    ('GJ0C', 'PI C4^n C4 E0_6', 'PI C4^n H10 C-1 C0^4 E1'),
    ('GJ0D', 'PI C4^n H10 C-1 C0^4 E1', 'PI C4^n C10 C0 H1 C0^3 E1'),
    ('GJ0E', 'PI C4^n C10 C0 H1 C0^3 E1', 'PI C4^n C10 C0 C2 H1 C0^2 E1'),
    ('GJ0F', 'PI C4^n C10 C0 C2 H1 C0^2 E1', 'PI C4^n C10 C0 C2^2 H1 C0 E1'),
    ('GJ0G', 'PI C4^n C10 C0 C2^2 H1 C0 E1', 'PI C4^n C10 C0 C2^3 H1 E1'),
    ('GJ0H', 'PI C4^n C10 C0 C2^3 H1 E1', 'PI C4^n C10 C0 C2^3 E1_4'),
    ('GJ0I', 'PI C4^n C10 C0 C2^3 E1_4', 'PI C4^n C10 C0 C2^3 C4 C0 E1'),
    ('GJ0Z', 'PI C4^n C10 C0 C2^3 C4 C0^m E1', 'PI C4^n C10 C0 C2^3 C4 C0^m C0 C0 E1'),
    # i = 2
    ('HT1', 'P6 C2 H1 C0^m E1', 'P10 C0 H1 C0^m E1'),
    ('HT2', 'P10 C0 H1 C0^m E1', 'P12 Q C0 H0 C0^m E1'),
    ('HT3', 'P12 Q C0 H0 C0^m C0 C0 E1', W2 + ' C-1 C0^m E1'),
    ('HB', W2 + ' C2^p C-1 C0^m C0 E1', W2 + ' C2^p C2 C-1 C0^m E1'),
    ('HT5', W2 + ' C2^p C-1 E1', W2 + ' C2^p E0_3'),
    ('HT6', W2 + ' C2^p E0_3', W2 + ' C2^p C4 E1'),
    ('HC', W2 + ' C2^p C4 C0^m E1', W2 + ' C2^p C4 C0^m C0 C0 E1'),
    ('HJ4A', 'P12 Q C0 H0 C0 E1', 'P12 Q C0 C2 E0_1'),
    ('HJ4B', 'P12 Q C0 C2 E0_1', 'P12 Q C0 C2 C2 E1'),
    ('HJ4Z', 'P12 Q C0 C2 C2 C0^m E1', 'P12 Q C0 C2 C2 C0^m C0 C0 E1'),
    ('HJ3A', 'P12 Q C0 H0 E1', 'P12 Q C0 C2 E1'),
    ('HJ3Z', 'P12 Q C0 C2 C0^m E1', 'P12 Q C0 C2 C0^m C0 C0 E1'),
    ('HJ2A', 'P6 E1_4', 'P10 E1_2'),
    ('HJ2B', 'P10 E1_2', 'P14 E1'),
    ('HJ2C', 'P14 E1', 'P16 Q E1'),
    ('HJ2Z', 'P16 Q C0^m E1', 'P16 Q C0^m C0 C0 E1'),
    ('HJ1A', 'P8 C0 E1', 'P10 Q E0_1'),
    ('HJ1B', 'P10 Q E0_1', 'P10 Q C2 E1'),
    ('HJ1Z', 'P10 Q C2 C0^m E1', 'P10 Q C2 C0^m C0 C0 E1'),
    ('HJ0A', 'PI H2 E0_2', 'PI E0_6'),
    ('HJ0B', 'PI E0_6', 'P8 C-1 C0^4 E1'),
    ('HJ0C', 'P8 C-1 C0^4 E1', 'P8 Q C0 H1 C0^3 E1'),
    ('HJ0D', 'P8 Q C0 H1 C0^3 E1', 'P8 Q C0 C2 H1 C0^2 E1'),
    ('HJ0E', 'P8 Q C0 C2 H1 C0^2 E1', 'P8 Q C0 C2^2 H1 C0 E1'),
    ('HJ0F', 'P8 Q C0 C2^2 H1 C0 E1', 'P8 Q C0 C2^3 H1 E1'),
    ('HJ0G', 'P8 Q C0 C2^3 H1 E1', 'P8 Q C0 C2^3 E1_4'),
    ('HJ0H', 'P8 Q C0 C2^3 E1_4', 'P8 Q C0 C2^3 C4 C0 E1'),
    ('HJ0Z', 'P8 Q C0 C2^3 C4 C0^m E1', 'P8 Q C0 C2^3 C4 C0^m C0 C0 E1'),
    # i = 1
    ('KJ0A', 'PI E0_1', 'PI C2 E1'),
    ('KZ', 'PI C2 C0^m E1', 'PI C2 C0^m C0 C0 E1'),
    ('KB', W1 + ' C2^p C-1 C0^m C0 E1', W1 + ' C2^p C2 C-1 C0^m E1'),
    ('KT5', W1 + ' C2^p C-1 E1', W1 + ' C2^p E0_3'),
    ('KT6', W1 + ' C2^p E0_3', W1 + ' C2^p C4 E1'),
    ('KC', W1 + ' C2^p C4 C0^m E1', W1 + ' C2^p C4 C0^m C0 C0 E1'),
]
F2_L1 = [
    ('GL1', 'C2^p C2 C2 C2 C-1 C0^m E1', 'PI H3 C2^p C2 C-1 C0^m E1'),
    ('HL1', 'C2 C2 C-1 C0^m C0 C0 C0 E1', 'P6 C2 H1 C0^m E1'),
    ('HL12', 'C2 C2 C-1 C0 C0 E1', 'P6 E1_4'),
    ('HL11', 'C2 C2 C-1 C0 E1', 'P8 C0 E1'),
    ('HL10', 'C2 C2 C-1 E1', 'PI H2 E0_2'),
    ('KL1', 'C2 C-1 C0^m C0 E1', 'PI C0 C-1 C0^m E1'),
    ('KL10', 'C2 C-1 E1', 'PI E0_1'),
]
if __name__ == '__main__' and sys.argv[1] == 'f2jobs':
    g = sys.argv[2]     # G (i >= 3), H (i = 2), K (i = 1)
    for nm, a, b in F2_CONT:
        if nm[0] == g: print(cont(nm, a, b))
    for nm, a, b in F2_L1:
        if nm[0] == g: print(life1(nm, a, b))

F2G_Y = []; F2HK_Y = []
def YG(*a): F2G_Y.append(a)
def YH(*a): F2HK_Y.append(a)
def chain(add, pre, kvar, kc, Z, start, steps, phase):
    """DIRECT Y' rules: level kvar+kc+1, +2, ...: STEP 6, APPLY previous, APPLY cont; then a phase induction over m.
    steps: list of (cont rule, subst, X). phase: (cont rule, subst with m, X with m) or None."""
    prev = start; k = kc
    for idx, (cr, sb, X) in enumerate(steps):
        k += 1; nm = '%s%d' % (pre, idx + 1)
        kk = ('%s+%d' % (kvar, k)) if kvar else str(k)
        last = idx == len(steps) - 1
        add(nm, kk, Z, X, 'STEP 6\nAPPLY %s\nAPPLY %s %s' % (prev, cr, sb), None, 0 if (last and phase) else 1)
        prev = nm
    if phase:
        cr, sb, X = phase
        kk = ('m+%s+%d' % (kvar, k)) if kvar else 'm+%d' % k
        add(pre + 'C', kk, Z, X, 'BASE\nAPPLY %s\nINDSTEP\nSTEP 6\nAPPLY %s\nAPPLY %s %s' % (prev, pre + 'C', cr, sb), 'm', 1)
# ---- i >= 3: i = n+p+3; phase A (n GCA steps) for any j = m
YG('NYGA', 'n', 'C2^n C2^p C2 C2 C2 C-1 C0^m E1', 'PI C4^n H3 C2^p C2 C-1 C0^m E1',
   'BASE\nAPPLY GL1\nINDSTEP\nSTEP 6\nAPPLY NYGA p:=p+1\nAPPLY GCA', 'n', 1)
# j = m+3 >= 3: GT1, GT2, GT3 (m free)
ZG = 'C2^n C2 C2 C2 C-1 C0^m C0 C0 C0 E1'
YG('NYGT1', 'n+1', ZG, 'PI C4^n H8 C2 H1 C0^m E1', 'STEP 6\nAPPLY NYGA p:=0 m:=m+3\nAPPLY GT1', None, 1)
YG('NYGT2', 'n+2', ZG, 'PI C4^n H12 C0 H1 C0^m E1', 'STEP 6\nAPPLY NYGT1\nAPPLY GT2', None, 1)
YG('NYGT3', 'n+3', ZG, 'PI C4^n C14 C0 H0 C0^m E1', 'STEP 6\nAPPLY NYGT2\nAPPLY GT3', None, 1)
# j = m+5 >= 5: GT4, phase B' (i = p+3, j = n+m+5), GT5, GT6, phase C
ZG5 = 'C2^n C2 C2 C2 C-1 C0^m C0 C0 C0 C0 C0 E1'
YG('NYGT4', 'n+4', ZG5, 'PI C4^n C14 C0 C2 C0 C-1 C0^m E1', 'STEP 6\nAPPLY NYGT3 m:=m+2\nAPPLY GT4', None, 0)
YG('NYGB', 'n+p+4', 'C2^p C2 C2 C2 C-1 C0^n C0^m C0 C0 C0 C0 C0 E1', 'PI C4^p C14 C0 C2 C0 C2^n C-1 C0^m E1',
   'BASE\nAPPLY NYGT4 n:=p\nINDSTEP\nSTEP 6\nAPPLY NYGB m:=m+1\nAPPLY GB n:=p p:=n', 'n', 1)
ZGB = 'C2^p C2 C2 C2 C-1 C0^n C0 C0 C0 C0 C0 E1'
YG('NYGT5', 'n+p+5', ZGB, 'PI C4^p C14 C0 C2 C0 C2^n E0_3', 'STEP 6\nAPPLY NYGB m:=0\nAPPLY GT5 n:=p p:=n', None, 1)
YG('NYGT6', 'n+p+6', ZGB, 'PI C4^p C14 C0 C2 C0 C2^n C4 E1', 'STEP 6\nAPPLY NYGT5\nAPPLY GT6 n:=p p:=n', None, 0)
YG('NYGC', 'm+n+p+6', ZGB, 'PI C4^p C14 C0 C2 C0 C2^n C4 C0^2m E1',
   'BASE\nAPPLY NYGT6\nINDSTEP\nSTEP 6\nAPPLY NYGC\nAPPLY GC n:=p p:=n m:=2m', 'm', 1)
# j = 4, j = 3
chain(YG, 'NYG4', 'n', 3, 'C2^n C2 C2 C2 C-1 C0^4 E1', 'NYGT3 m:=1',
      [('GJ4A', '', 'PI C4^n C14 C0 C2 E0_1'), ('GJ4B', '', 'PI C4^n C14 C0 C2 C2 E1')],
      ('GJ4C', 'm:=2m', 'PI C4^n C14 C0 C2 C2 C0^2m E1'))
chain(YG, 'NYG3', 'n', 3, 'C2^n C2 C2 C2 C-1 C0^3 E1', 'NYGT3 m:=0',
      [('GJ3A', '', 'PI C4^n C14 C0 C2 E1')],
      ('GJ3C', 'm:=2m', 'PI C4^n C14 C0 C2 C0^2m E1'))
chain(YG, 'NYG2', 'n', 0, 'C2^n C2 C2 C2 C-1 C0^2 E1', 'NYGA p:=0 m:=2',
      [('GJ2A', '', 'PI C4^n H8 E1_4'), ('GJ2B', '', 'PI C4^n H12 E1_2'), ('GJ2C', '', 'PI C4^n H16 E1'), ('GJ2D', '', 'PI C4^n C18 E1')],
      ('GJ2Z', 'm:=2m', 'PI C4^n C18 C0^2m E1'))
chain(YG, 'NYG1', 'n', 0, 'C2^n C2 C2 C2 C-1 C0 E1', 'NYGA p:=0 m:=1',
      [('GJ1A', '', 'PI C4^n H10 C0 E1'), ('GJ1B', '', 'PI C4^n C12 E0_1'), ('GJ1C', '', 'PI C4^n C12 C2 E1')],
      ('GJ1Z', 'm:=2m', 'PI C4^n C12 C2 C0^2m E1'))
chain(YG, 'NYG0', 'n', 0, 'C2^n C2 C2 C2 C-1 E1', 'NYGA p:=0 m:=0',
      [('GJ0A', '', 'PI C4^n C4 H2 E0_2'), ('GJ0B', '', 'PI C4^n C4 E0_6'), ('GJ0C', '', 'PI C4^n H10 C-1 C0^4 E1'),
       ('GJ0D', '', 'PI C4^n C10 C0 H1 C0^3 E1'), ('GJ0E', '', 'PI C4^n C10 C0 C2 H1 C0^2 E1'), ('GJ0F', '', 'PI C4^n C10 C0 C2^2 H1 C0 E1'),
       ('GJ0G', '', 'PI C4^n C10 C0 C2^3 H1 E1'), ('GJ0H', '', 'PI C4^n C10 C0 C2^3 E1_4'), ('GJ0I', '', 'PI C4^n C10 C0 C2^3 C4 C0 E1')],
      ('GJ0Z', 'm:=2m+1', 'PI C4^n C10 C0 C2^3 C4 C0^2m C0 E1'))
# ---- i = 2
ZH = 'C2 C2 C-1 C0^m C0 C0 C0 E1'
YH('NYHL', '0', ZH, 'P6 C2 H1 C0^m E1', 'APPLY HL1', None, 1)
YH('NYHT1', '1', ZH, 'P10 C0 H1 C0^m E1', 'STEP 6\nAPPLY HL1\nAPPLY HT1', None, 1)
YH('NYHT2', '2', ZH, 'P12 Q C0 H0 C0^m E1', 'STEP 6\nAPPLY NYHT1\nAPPLY HT2', None, 1)
YH('NYHT3', '3', 'C2 C2 C-1 C0^m C0 C0 C0 C0 C0 E1', 'P12 Q C0 C2 C0 C-1 C0^m E1', 'STEP 6\nAPPLY NYHT2 m:=m+2\nAPPLY HT3', None, 0)
YH('NYHB', 'n+3', 'C2 C2 C-1 C0^n C0^m C0 C0 C0 C0 C0 E1', 'P12 Q C0 C2 C0 C2^n C-1 C0^m E1',
   'BASE\nAPPLY NYHT3\nINDSTEP\nSTEP 6\nAPPLY NYHB m:=m+1\nAPPLY HB p:=n', 'n', 1)
ZHB = 'C2 C2 C-1 C0^n C0 C0 C0 C0 C0 E1'
YH('NYHT5', 'n+4', ZHB, 'P12 Q C0 C2 C0 C2^n E0_3', 'STEP 6\nAPPLY NYHB m:=0\nAPPLY HT5 p:=n', None, 1)
YH('NYHT6', 'n+5', ZHB, 'P12 Q C0 C2 C0 C2^n C4 E1', 'STEP 6\nAPPLY NYHT5\nAPPLY HT6 p:=n', None, 0)
YH('NYHC', 'm+n+5', ZHB, 'P12 Q C0 C2 C0 C2^n C4 C0^2m E1',
   'BASE\nAPPLY NYHT6\nINDSTEP\nSTEP 6\nAPPLY NYHC\nAPPLY HC p:=n m:=2m', 'm', 1)
chain(YH, 'NYH4', None, 2, 'C2 C2 C-1 C0^4 E1', 'NYHT2 m:=1',
      [('HJ4A', '', 'P12 Q C0 C2 E0_1'), ('HJ4B', '', 'P12 Q C0 C2 C2 E1')], ('HJ4Z', 'm:=2m', 'P12 Q C0 C2 C2 C0^2m E1'))
chain(YH, 'NYH3', None, 2, 'C2 C2 C-1 C0^3 E1', 'NYHT2 m:=0',
      [('HJ3A', '', 'P12 Q C0 C2 E1')], ('HJ3Z', 'm:=2m', 'P12 Q C0 C2 C0^2m E1'))
YH('NYH2L', '0', 'C2 C2 C-1 C0^2 E1', 'P6 E1_4', 'APPLY HL12', None, 1)
chain(YH, 'NYH2', None, 0, 'C2 C2 C-1 C0^2 E1', 'HL12',
      [('HJ2A', '', 'P10 E1_2'), ('HJ2B', '', 'P14 E1'), ('HJ2C', '', 'P16 Q E1')], ('HJ2Z', 'm:=2m', 'P16 Q C0^2m E1'))
YH('NYH1L', '0', 'C2 C2 C-1 C0 E1', 'P8 C0 E1', 'APPLY HL11', None, 1)
chain(YH, 'NYH1', None, 0, 'C2 C2 C-1 C0 E1', 'HL11',
      [('HJ1A', '', 'P10 Q E0_1'), ('HJ1B', '', 'P10 Q C2 E1')], ('HJ1Z', 'm:=2m', 'P10 Q C2 C0^2m E1'))
YH('NYH0L', '0', 'C2 C2 C-1 E1', 'PI H2 E0_2', 'APPLY HL10', None, 1)
chain(YH, 'NYH0', None, 0, 'C2 C2 C-1 E1', 'HL10',
      [('HJ0A', '', 'PI E0_6'), ('HJ0B', '', 'P8 C-1 C0^4 E1'), ('HJ0C', '', 'P8 Q C0 H1 C0^3 E1'), ('HJ0D', '', 'P8 Q C0 C2 H1 C0^2 E1'),
       ('HJ0E', '', 'P8 Q C0 C2^2 H1 C0 E1'), ('HJ0F', '', 'P8 Q C0 C2^3 H1 E1'), ('HJ0G', '', 'P8 Q C0 C2^3 E1_4'), ('HJ0H', '', 'P8 Q C0 C2^3 C4 C0 E1')],
      ('HJ0Z', 'm:=2m+1', 'P8 Q C0 C2^3 C4 C0^2m C0 E1'))
# ---- i = 1
YH('NYK0L', '0', 'C2 C-1 E1', 'PI E0_1', 'APPLY KL10', None, 1)
YH('NYK0A', '1', 'C2 C-1 E1', 'PI C2 E1', 'STEP 6\nAPPLY KL10\nAPPLY KJ0A', None, 0)
YH('NYK0C', 'm+1', 'C2 C-1 E1', 'PI C2 C0^2m E1', 'BASE\nAPPLY NYK0A\nINDSTEP\nSTEP 6\nAPPLY NYK0C\nAPPLY KZ m:=2m', 'm', 1)
YH('NYKB', 'n', 'C2 C-1 C0^n C0^m C0 E1', 'PI C0 C2^n C-1 C0^m E1',
   'BASE\nAPPLY KL1\nINDSTEP\nSTEP 6\nAPPLY NYKB m:=m+1\nAPPLY KB p:=n', 'n', 1)
YH('NYKT5', 'n+1', 'C2 C-1 C0^n C0 E1', 'PI C0 C2^n E0_3', 'STEP 6\nAPPLY NYKB m:=0\nAPPLY KT5 p:=n', None, 1)
YH('NYKT6', 'n+2', 'C2 C-1 C0^n C0 E1', 'PI C0 C2^n C4 E1', 'STEP 6\nAPPLY NYKT5\nAPPLY KT6 p:=n', None, 0)
YH('NYKC', 'm+n+2', 'C2 C-1 C0^n C0 E1', 'PI C0 C2^n C4 C0^2m E1',
   'BASE\nAPPLY NYKT6\nINDSTEP\nSTEP 6\nAPPLY NYKC\nAPPLY KC p:=n m:=2m', 'm', 1)
if __name__ == '__main__' and sys.argv[1] == 'f2y':
    print(emit_y(F2G_Y if sys.argv[2] == 'G' else F2HK_Y))
