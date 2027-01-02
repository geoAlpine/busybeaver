#!/usr/bin/env python3
# AGHS plain-TM cross-check: builds P and Q tapes of EXK, X1B, SE, SC, TOPD for small parameters (strings only) and asks tmq (C)
# whether the TM from P reaches exactly Q (state C, head at Q's head). Also a planted wrong Q.
import subprocess, os, itertools, sys
def D(b,k): return ('1111' if b else '0101')*k
def run(P,Q,off):
    r=subprocess.run([os.environ.get('TMQ','./tmq'),P,Q,'2000000'],capture_output=True,text=True,env={'OFF':str(off)}).stdout.strip()
    return r.startswith('MATCH')
pad='0'*12; tail='1111'+'1101'+'1111'+'010000'   # cells right of every window: a few R digits and the end (context; not read by the rules' proofs)
cases=[]
for p,q,n in itertools.product(range(0,3),range(0,3),range(0,3)):
    cases.append(('EXK',pad+'1'*(4*p+7)+'1111'*q+'01101'+'1111'*n+'[0]1111'+'1101'+'1111'+tail, pad[:-2]+'1'*(4*p+4*q+12)+'0'+'1'*(4*n+4)+'[0]1'+'1101'+'1111'+tail,3))
for p,n in itertools.product(range(0,4),range(0,4)):
    cases.append(('X1B',pad+'1'*(4*p+12)+'0'+'1'*(4*n+4)+'[0]11101'+'1111'+tail, pad+'1'+'1111'*(p+3)+'0101'*(n+1)+'[0]1111'+'1110'+'1'+tail,0))
for n,m in itertools.product(range(0,4),range(0,4)):
    cases.append(('SE',pad+'0101'+D(1,n)+'[0]1111'+'1101'*m+'1110'+tail, pad+'1111'+D(0,n)+'[0]1111'+'1111'*m+'1100'+tail,0))
for n,m,p in itertools.product(range(0,3),range(0,3),range(0,3)):
    cases.append(('SC',pad+'0101'+D(1,n)+'[0]1111'+'1101'*m+'1100'+'1110'*p+'1111'+tail, pad+'1111'+D(0,n)+'[0]1111'+'1111'*m+'1111'+'1111'*p+'1110'+tail,0))
for p in range(0,6):
    cases.append(('TOPD',pad+'1'+'1111'*p+'[0]1111'+'1101'+'1111'+tail, pad[:-3]+'1'+'01'+'0101'*(p+1)+'[0]1111'+'1110'+'1'+tail,3))
bad=0; tot={}
for name,P,Q,off in cases:
    ok=run(P,Q,off); tot[name]=tot.get(name,0)+1
    if not ok: bad+=1; print('MISMATCH',name,P,Q)
print('checked',sum(tot.values()),tot,'mismatches',bad)
# planted: SC with the new junction left as 1111
name,P,Q,off=[c for c in cases if c[0]=='SC'][5]
print('planted SC (Q tail 1111):', 'MATCH (bad)' if run(P,Q.replace('1110'+tail,'1111'+tail),off) else 'NOMATCH (good)')
# CSJ
b2=0; n2=0
for n,m in itertools.product(range(0,4),range(0,4)):
    P=pad+'0101'+D(1,n)+'[0]1111'+'1101'*m+'1100'+'0111'+tail
    Q=pad+'1111'+D(0,n)+'01'+'1111'*(m+1)+'[0]1111'+'11'+tail
    n2+=1
    if not run(P,Q,4*m+6): b2+=1; print('MISMATCH CSJ',n,m)
print('CSJ checked',n2,'mismatches',b2)
