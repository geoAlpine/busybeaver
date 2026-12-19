#!/usr/bin/env python3
"""agBJ_fam.py -- agent BJ. Machine #1. Word families for the pair life (AGBJ §1-§2).  Python only builds word lists;
every life is run by the C program _build/agBJ_phase (SUM=1).  w is the right tape T[c+4..] at the birth, blank after it.
Tokens (AGAD): C(y) = (011)^y 0111, C(-1) = 1, H(x) = (011)^x 0; a PI word is 11 H(n-2) C(-1) Z (n odd >= 3) or C(-1) Z (n = 1).
  ab      : w = (110)^a 1 (001)^b 011, a,b < 30                 (bad iff a = b+1, a even)
  ceC     : Z = C(e1)..C(ej) C(-1) C(0)^m E1(0), e in {0,2,4}, j <= 5, m <= 20, n <= 21
  ceven   : Z = C(e1)..C(ek) then E1(0) or blank, e in {0,..,8} even, k <= 5, n <= 21
  ltok N S: N random Z over {C(y>=0)} and non-adjacent H(odd), end E1(0) (90%) or blank, n odd <= 15, seed S
Prints the number of words and every word whose life is not 'ok E'."""
import itertools, random, subprocess, sys
PH = '/home/bear/busybeaver/_build/agBJ_phase'
def C(y): return '1' if y == -1 else '011'*y + '0111'
def H(x): return '011'*x + '0'
def pi(n, z): return ('11' + H(n-2) + C(-1) + z) if n > 1 else C(-1) + z
def run(items):
    ws = [w for w, _ in items]
    out = subprocess.run([PH], input='\n'.join(ws)+'\n', capture_output=True, text=True,
                         env={'SUM': '1', 'CAP': '400000000'}).stdout.split('\n')
    bad = [(m, o) for (w, m), o in zip(items, out) if not o.startswith('ok E')]
    print('words', len(ws), 'not ok', len(bad))
    for m, o in bad: print(m, o)
def main():
    mode = sys.argv[1]; it = []
    if mode == 'ab':
        it = [('110'*a + '1' + '001'*b + '011', (a, b)) for a in range(30) for b in range(30)]
    elif mode == 'ceC':
        for n in range(1, 22, 2):
            for j in range(6):
                for ys in itertools.product([0, 2, 4], repeat=j):
                    for m in range(21):
                        it.append((pi(n, ''.join(C(y) for y in ys) + C(-1) + C(0)*m + '01'), (n, ys, m)))
    elif mode == 'ceven':
        for n in range(1, 22, 2):
            for k in range(6):
                for ys in itertools.product([0, 2, 4, 6, 8], repeat=k):
                    for end in ('01', ''):
                        it.append((pi(n, ''.join(C(y) for y in ys) + end), (n, ys, end)))
    elif mode == 'ltok':
        N = int(sys.argv[2]); random.seed(int(sys.argv[3]))
        for i in range(N):
            n = random.choice(range(1, 16, 2)); ts = []; prevH = False
            for j in range(random.randint(0, 20)):
                if not prevH and random.random() < 0.25: ts.append(H(random.choice([1, 3, 5, 7, 9, 11]))); prevH = True
                else: ts.append(C(random.choice([0, 0, 2, 4, 6, 1, 3, 5, 8, 10]))); prevH = False
            it.append((pi(n, ''.join(ts) + ('01' if random.random() < 0.9 else '')), (n, len(ts))))
    run(it)
main()
