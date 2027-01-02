#!/usr/bin/env python3
# agHW_ytape.py (agent HW): prints a tape of the family Y_J(tau, a, r, b) of AGHW (string building only, no machine steps):
#   $ X T J Gs V [0] 1111 R 0 1 $,  X = the top remnant (1 after Z2, 1 0 1 after Omega2), T = W digits (high W-12 = tau, low 12 = 0; 1111 = 1, 0101 = 0, high digit first in tape
#   order), J = the junction word (0111 after Z2, 0 after the exit Omega2), Gs = the 116-cell gadget core, V = 30 digits of
#   value a, R = r digits of value b (1111 = 1, 1101 = 0, lowest first).   usage: agHW_ytape.py tau a r b [W J X]
import sys
G='0111 1111 1111 1101 0111 1111 1111 1111 1111 1111 1111 1101 0111 1101 0101 0111 1111 1101 0111 1111 1101 0111 1111 1101 0111 1111 1101 0111 1111 1101'.replace(' ','')
Gs=G[4:]
def L(v,w): return ''.join('1111' if (v>>(w-1-i))&1 else '0101' for i in range(w))   # high digit first (tape order)
def left(tau,a,W=32,J='0111',X='1'): return X+L(tau,W-12)+'0101'*12+J+Gs+L(a,30)
def right(r,b): return '1111'+''.join('1111' if (b>>j)&1 else '1101' for j in range(r))+'01'
if __name__=='__main__':
    tau,a,r,b=(int(x) for x in sys.argv[1:5]); W=int(sys.argv[5]) if len(sys.argv)>5 else 32; J=sys.argv[6] if len(sys.argv)>6 else '0111'; X=sys.argv[7] if len(sys.argv)>7 else '1'
    print('0000'+left(tau,a,W,J,X)+'[0]'+right(r,b)+'0000')
