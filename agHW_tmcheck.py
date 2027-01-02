#!/usr/bin/env python3
# agHW_tmcheck.py (agent HW): plain-TM cross-check of EXC, EXC2, TOPW, TOPW2, TOPW3 (agHW_tr.rule) with agHS_tmq.c (C).
# Python only builds the tapes P and Q (left context: high tau digits or the blank; right context: R digits and the end 0 1)
# and calls tmq, which must reach Q (state C, same head cell, every cell equal) at exactly the predicted step.
# env TMQ = path of the tmq binary; PLANT=1 plants a wrong Q (V's top digit kept), which must give no match.
import os, subprocess, random, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHW_ytape import G, Gs
TMQ=os.environ.get('TMQ','./tmq'); plant=os.environ.get('PLANT')=='1'
C3=Gs[3:]; Vq='0101'*29+'1111' if plant else '0101'*30
random.seed(7); bad=0; tot=0
def run(PL,QL,PR,QR,exp,tag):
    global bad,tot
    P='0000'+PL+'[0]'+PR+'0000'; Q='0000'+QL+'[0]'+QR+'0000'
    out=subprocess.run([TMQ,P,Q,'400000'],capture_output=True,text=True).stdout.split()
    tot+=1
    if not (out[0]=='MATCH' and int(out[1])==exp): bad+=1; print(tag,out,exp) if not plant else None
def rr(m,rc): return '1111'+'1101'*m+'1111'+rc+'01', '1111'+'1111'*m+'1101'+rc+'01'
for m in range(0,4):
    for ctx in range(2):
        rc=''.join(random.choice(['1111','1101']) for _ in range(3)); PR,QR=rr(m,rc)
        for n in range(0,6):
            hi=''.join(random.choice(['1111','0101']) for _ in range(3))
            run('1'+hi+'0101'+'1111'*n+'0101'*12+G+'1111'*30, '1'+hi+'1111'+'0101'*n+'0101'*12+G+Vq, PR,QR, 260926+8*n+14*m, 'EXC n%d m%d'%(n,m))
            run('101'+hi+'0101'+'1111'*n+'0101'*12+'0'+Gs+'1111'*30, '101'+hi+'1111'+'0101'*n+'0101'*12+'0'+Gs+Vq, PR,QR, 254782+8*n+14*m, 'EXC2 n%d m%d'%(n,m))
        run('1'+'1111'*20+'0101'*12+G+'1111'*30, '1'+'0101'*33+'010'+Gs+Vq, PR,QR, 261494+14*m, 'TOPW m%d'%m)
        run('1111'*22+'0101'*12+'0'+Gs+'1111'*30, '1'+'0101'*34+'0'+Gs+Vq, PR,QR, 254952+14*m, 'TOPW2 m%d'%m)
        run('1'+'1111'*22+'0101'*12+'0'+Gs+'1111'*30, '1'+'0101'*35+'010'+C3+Vq, PR,QR, 255390+14*m, 'TOPW3 m%d'%m)
print('checked',tot,'mismatches',bad)
