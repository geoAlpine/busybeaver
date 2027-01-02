#!/usr/bin/env python3
# usage: python3 -I agHS_run.py <agHQ_shape output with EXIT lines, run from E*>
# AGHS: checks the EXIT tapes of the real run from E* (agHQ_shape output, C) against the rules SE / SC and the CK count between
# stretches; summary only (string parsing and integer arithmetic, no machine steps).
import sys,re; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import *
ex=[]
for ln in open(sys.argv[1]):
    if ln.startswith('EXIT'):
        f=ln.split(); cells,h=expand(f[3:]); L=cells[:h].lstrip('0'); R=cells[h:].rstrip('0')
        d,rest=leftdigits(L); a=sum(b<<i for i,b in enumerate(d))
        assert R[:5]=='01111', R[:10]
        w=code(R[5:]); tl=R[5+len(R[5:])//4*4:]
        ex.append((int(f[1][2:]),len(d),a,rest,w,tl))
ok=bad=0; kinds={}
for (t,l,a,rest,w,tl),(t2,l2,a2,rest2,w2,tl2) in zip(ex,ex[1:]):
    m1=re.match(r'^(0*)e(.*)$',w); m2=re.match(r'^(0*)c(e*)1(.*)$',w)
    if m1 and set(m1.group(2))<=set('1e'*1+'s0o['+']c'):
        k=len(m1.group(1)); pred=('0'*k+'c'+m1.group(2), a+2**k); kind='SE'
    elif m2:
        k=len(m2.group(1)); j=len(m2.group(2)); pred=('0'*(k+1+j)+'e'+m2.group(3), a+2**(k+1+j)); kind='SC'
    else:
        print('not SE/SC at t=%d: %s'%(t,w[:60])); continue
    good = (pred[0]==w2 and pred[1]==a2 and l==l2 and rest==rest2 and tl==tl2)
    kinds[kind]=kinds.get(kind,0)+1
    if good: ok+=1
    else:
        bad+=1; print('MISMATCH',kind,t,w[:50],'->',w2[:50],a,a2,pred[1])
print('pairs checked',ok+bad,'ok',ok,'bad',bad,kinds)
# closed form of the era-1 exit (AGHS Theorem HS-2) from (p, q, n, b, r) at the SK exit alone
p,q,n,b,r=22,7,28,126100715947584950,58
l=p+q+n+4; N=2**(n+1)-1; E=[(b>>i)&1 for i in range(r)]
istar=max(i for i in range(1,r) if E[i]==1 and b%2**i<=N); k=istar-1; Rm=N-b%2**istar
if Rm<=2**k-1: Y='e'; bs=2**k-1-Rm
else: Y='c'; bs=2**(k+1)-1-Rm
S=''.join('1' if (bs>>i)&1 else '0' for i in range(k)); T=''.join('1' if E[i] else 'e' for i in range(istar+1,r))
pred=S+Y+T
act=[e for e in ex if e[0]==30064771673][0]
print('HS-2 prediction: l=%d i*=%d k=%d Y=%s b_s=%d'%(l,istar,k,Y,bs))
print('  predicted word', pred); print('  actual    word', act[4], 'tail', act[5], 'a = 2^l-1:', act[2]==2**l-1, 'l', act[1]==l)
print('  equal:', pred==act[4])
# the last SC of era 1 is cut by the overflow: check that case
t,l0,a,rest,w,tl=[e for e in ex if e[0]==26286227807][0]
m2=re.match(r'^(0*)c(e*)1(.*)$',w); k2=len(m2.group(1))+1+len(m2.group(2)); left=2**l-1-(a+1)
print('last SC cut by overflow: k=%d, CKs after it = %d, predicted b_s = %d, actual S = %d'%(k2,left,2**k2-1-left, int(act[4][:k2][::-1].replace('e','x'),2) if set(act[4][:k2])<=set('01') else -1))
