#!/usr/bin/env python3
# agHW_rolls.py (agent HW): reads the ROLL tape lines of an agHQ_shape run from E* (parsing and integer work only) and checks
# each ROLL with k >= 30 against the closure of AGHW sec. 3: the left part is $ 1 T G V with T = 2^(k-30) * 2^12, G the gadget,
# and the right part is R = 1101^k (b = 0) as printed (after the ROLL: R = 1111^k 1101, value 2^k - 1).   usage: python3 -I agHW_rolls.py run.txt
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import expand; from agHW_ytape import left
n=0; bad=0
for ln in open(sys.argv[1]):
    if not ln.startswith('ROLL t='): continue
    f=ln.split(); c,h=expand(f[3:]); s=c.rstrip('0'); L=s[:h]; R=s[h:]
    k=(len(R)-11)//4
    if k<30: continue
    n+=1; Vd=L[-120:]; a=sum((Vd[4*i:4*i+4]=='1111')<<(29-i) for i in range(30))
    ok = L==left(2**(k-30),a) and R=='0'+'1111'+'1111'*k+'1101'+'01'
    if not ok: bad+=1; print('ROLL k',k,'differs')
    else: print('ROLL k=%d t=%s tau=2^%d a=%d ok'%(k,f[1][2:],k-30,a))
print('ROLLs with k>=30:',n,'differing:',bad)
