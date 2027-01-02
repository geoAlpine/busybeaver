#!/usr/bin/env python3
# agHQ_tmcheck.py (agent HQ): builds the P and Q tapes of CKHM, TOPX, TOPM, TOPK for small parameters and compares Q with the
# plain-TM result (also TOPX1, TOPM1) of tmrun (C) at the first return of state C to the start cell. String building only; no machine steps here.
import subprocess, itertools, sys
J='01111101'
def D(bit,k): return ('1111' if bit else '0101')*k
def R(m,one_after=True): return '1111'+'1101'*m+'1111'
def Rq(m): return '1111'+'1111'*m+'1101'
TAIL='010000'
def rules(p,q,n,m):
    out={}
    out['CKHM']=('0000'+'0101'+D(1,p)+'01101'+D(1,q)+J+D(1,n), '0000'+'1111'+D(0,p)+'01101'+D(0,q)+J+D(0,n))
    out['TOPX']=('000000000'+'1'+D(1,p)+J+D(1,q)+J+D(1,n), '00000'+D(0,p+2)+'01101'+D(0,q)+J+D(0,n))
    out['TOPM']=('00000'+D(1,p)+'01101'+D(1,q)+J+D(1,n), '0000'+'1'+D(0,p)+'01101'+D(0,q)+J+D(0,n))
    out['TOPK']=('00000'+'1'+D(1,p)+'01101'+D(1,q)+J+D(1,n), '0'+'1'*(4*p+7)+D(0,q+1)+'01101'+D(0,n))
    out['TOPX1']=('000000000'+'1'+D(1,p)+J+D(1,n), '00000'+D(0,p+2)+'01101'+D(0,n))
    out['TOPM1']=('00000'+D(1,p)+'01101'+D(1,n), '0000'+'1'+D(0,p)+'01101'+D(0,n))
    return out
bad=0; tot=0
for p,q,n,m in itertools.product(range(0,4),range(0,3),range(0,3),range(0,3)):
    for name,(P,Q) in rules(p,q,n,m).items():
        tape=P+'[0]'+R(m)+TAIL; want=Q+'0'+Rq(m)+TAIL
        r=subprocess.run([sys.argv[1] if len(sys.argv)>1 else './tmrun',tape,'C','10000000','C'],capture_output=True,text=True,env={'STOPOFF':'0'}).stdout.strip()
        got=r.split(': ',1)[1] if ': ' in r else r
        gl,gr=got.split('[')[0].lstrip('0'), got.split(']')[1].rstrip('0')
        wl,wr=Q.lstrip('0'), (Rq(m)+TAIL).rstrip('0')
        ok = (gl==wl and gr==wr and got.split('[')[1][0]=='0')
        tot+=1
        if not ok:
            bad+=1
            if bad<=12: print('MISMATCH',name,p,q,n,m,'\n  got ',got,'\n  want',wl,'|',wr)
print('checked',tot,'mismatches',bad)
