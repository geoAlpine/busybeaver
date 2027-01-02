#!/usr/bin/env python3
# usage: python3 -I agHS_start.py <agHQ_shape output with EXIT lines, run from E*>
# AGHS: the composed rules EXK.X1B (and TOPD) applied as string rewrites to the real E* tape (and to the real era-1 exit tape),
# then SE, SC and the CK count, compared with the next EXIT tape of the real run. String rewriting only.
import sys,re; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import *
def rewrite(cells,h,P,Q):
    # P, Q = (left, right) literal strings; head reads right[0]; Q's head position is len(Q.left) cells after the window start
    Pl,Pr=P; Ql,Qr=Q; s=h-len(Pl); assert cells[s:h]==Pl and cells[h:h+len(Pr)]==Pr, 'P does not match'
    assert len(Pl)+len(Pr)==len(Ql)+len(Qr)
    return cells[:s]+Ql+Qr+cells[h+len(Pr):], s+len(Ql)
def word(cells,h):
    L=cells[:h].lstrip('0'); R=cells[h:].rstrip('0'); d,rest=leftdigits(L); a=sum(b<<i for i,b in enumerate(d))
    assert R[:5]=='01111'; return len(d),a,rest,code(R[5:]),R[5+len(R[5:])//4*4:]
def step_se_sc(l,a,rest,w,tl):
    m1=re.match(r'^(0*)e(.*)$',w); m2=re.match(r'^(0*)c(e*)1(.*)$',w)
    if m1: k=len(m1.group(1)); return l,a+1,rest,'1'*k+'c'+m1.group(2),tl
    k=len(m2.group(1)); j=len(m2.group(2)); return l,a+1,rest,'1'*(k+1+j)+'e'+m2.group(3),tl
def cks(l,a,rest,w,tl):
    k=len(w)-len(w.lstrip('01')); bs=sum(int(c)<<i for i,c in enumerate(w[:k])); return l,a+bs,rest,'0'*k+w[k:],tl
ex={}
for ln in open(sys.argv[1]):
    if ln.startswith('EXIT'):
        f=ln.split(); cells,h=expand(f[3:]); ex[int(f[1][2:])]=(cells,h)
ts=sorted(ex)
# era 1 start
cells,h=ex[0]; p,q,n=22,7,28
cells,h=rewrite(cells,h,('00'+'1'*(4*p+7)+'1111'*q+'01101'+'1111'*n,'01111'),('1'*(4*p+4*q+12)+'0'+'1'*(4*n+4),'01'))
cells,h=rewrite(cells,h,('1'*(4*(p+q)+12)+'0'+'1'*(4*n+4),'011101'+'1111'),('1'+'1111'*(p+q+3)+'0101'*(n+1),'0111111101'))
Z0=word(cells,h); print('Z0 (EXK.X1B):','l=%d a=2^l-%d rest=%s w=%s tail=%s'%(Z0[0],2**Z0[0]-Z0[1],Z0[2],Z0[3][:40],Z0[4]))
X=cks(*step_se_sc(*step_se_sc(*Z0)))
print('  predicted next EXIT == real EXIT t=%d:'%ts[1], X==word(*ex[ts[1]]))
# era 2 start from the real era-1 exit tape
cells,h=ex[30064771673]; cells='0000'+cells; h+=4; lw=word(cells,h); l=lw[0]; assert lw[1]==2**l-1
cells,h=rewrite(cells,h,('0001'+'1111'*l,'01111'+'1101'+'1111'),('101'+'0101'*(l+1),'0111111101'))
Z1=word(cells,h); print('Z1 (TOPD):','l=%d a=%d rest=%s w=%s tail=%s'%Z1)
i=ts.index(30064771673); X=cks(*step_se_sc(*step_se_sc(*Z1)))
print('  predicted next EXIT == real EXIT t=%d:'%ts[i+1], X==word(*ex[ts[i+1]]))
