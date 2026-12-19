"""agBN_tok.py (agent BN): token words -> cells, and (Pi) birth lines for agBN_sim.  No machine stepping here.
Tokens: C<y> = (011)^y 0111, C-1 = 1, H<x> = (011)^x 0, E1<x> = (011)^x 01 (then blank), E0<x> = (011)^x.
A (Pi) birth with odd n: w = (110)^(n-1) 1 Z; tape from c-1:  1 0 110 w ;  c index 1, head 1, stop 0 (= c-1)."""
import sys
def tok(t):
    if t == 'C-1': return '1'
    if t.startswith('E1'): return '011' * int(t[2:]) + '01'
    if t.startswith('E0'): return '011' * int(t[2:])
    if t[0] == 'C': return '011' * int(t[1:]) + '0111'
    if t[0] == 'H': return '011' * int(t[1:]) + '0'
    raise ValueError(t)
def word(ts): return ''.join(tok(t) for t in ts)
def birth(n, ts): return '1' + '0110' + '110' * (n - 1) + '1' + word(ts)
def fam(kind, i, j):
    mid = ['H1'] if kind == 'H' else ['C-1']
    return ['C2'] * i + mid + ['C0'] * j + ['E10']
if __name__ == '__main__':
    # usage: agBN_tok.py life n tok tok ...   -> one agBN_sim line
    if sys.argv[1] == 'life':
        n = int(sys.argv[2]); print('A', birth(n, sys.argv[3:]), 1, 1, 0)
