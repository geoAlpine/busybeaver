#!/usr/bin/env python3
# usage: python3 -I agHS_csj.py <agHQ_shape output> > tapes; OFF=118 ./tmq "$(sed -n 1p tapes)" "$(sed -n 2p tapes)" 100000
# AGHS: CSJ applied as a string rewrite to the real EXIT tape at t = E* + 86415770804 (era 2); prints both tapes for tmq (C).
import sys; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import *
for ln in open(sys.argv[1]):
    if ln.startswith('EXIT t=86415770804 '):
        f=ln.split(); cells,h=expand(f[3:])
L=cells[:h]; R=cells[h:]
import re
m=len(re.match(r'^01111((1101)*)',R).group(1))//4
assert R[5+4*m:5+4*m+8]=='11000111'
i=len(L); n=0
while L[i-4:i]=='1111': n+=1; i-=4
assert L[i-4:i]=='0101'
s=i-4; Pl=L[s:]; Pr=R[:5+4*m+8]
Ql='1111'+'0101'*n+'01'+'1111'*(m+1); Qr='0111111'
new=L[:s]+Ql+Qr+R[len(Pr):]
print('0000'+L+'['+R[0]+']'+R[1:]+'0000'); print('0000'+L[:s]+Ql+'['+Qr[0]+']'+Qr[1:]+R[len(Pr):]+'0000'); print(4*m+6, file=sys.stderr); print('m',m,'n',n,file=sys.stderr)
