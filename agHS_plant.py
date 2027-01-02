#!/usr/bin/env python3
# usage: RULES=agHS_tr.rule RC=<rule_check binary> python3 -I agHS_plant.py
# AGHS: planted errors in agHS_tr.rule (text substitution inside one named rule only), each must FAIL under rc3
import subprocess, os,sys
src=open(os.environ.get('RULES','agHS_tr.rule')).read()
def inrule(name,old,new):
    a=src.index('RULE '+name+' '); b=src.index('\nEND',a)
    blk=src[a:b]; assert old in blk,(name,old); return src[:a]+blk.replace(old,new,1)+src[b:]
P=[('EXK','Q C $ 1^4p+4q+12 0 1^4n+4 | 0 1','Q C $ 1^4p+4q+12 0 1^4n+3 | 0 1','EXK: Q with run 4n+3'),
   ('EXK','APPLY ESV n:=2p+2q+5','APPLY ESV n:=2p+2q+4','EXK: ESV one short'),
   ('X1B','P C $ 1^4p+12 0 1^4n+4 | 0 1 1101 1111','P C $ 1^4p+12 0 1^4n+4 | 0 1 1111 1111','X1B: P with R digit 0 = 1111'),
   ('X1B','Q C $ 1 1111^p+3 0101^n+1','Q C $ 1 1111^p+2 0101^n+2','X1B: Q top p+2 digits'),
   ('SE','Q C 1111 0101^n | 0 1111 1111^m 1100','Q C 1111 0101^n | 0 1111 1111^m 1110','SE: junction unchanged'),
   ('SC','Q C 1111 0101^n | 0 1111 1111^m 1111 1111^p 1110','Q C 1111 0101^n | 0 1111 1111^m 1111^p 1111 1111','SC: new junction 1111'),
   ('SC','APPLY BCW n:=4m+4p+10','APPLY BCW n:=4m+4p+9','SC: BCW one short'),
   ('SC','P C 0101 1111^n | 0 1111 1101^m 1100','P C 0101 1111^n | 0 1111 1101^m 1101','SC: P junction 1101'),
   ('TOPD','Q C 1 01 0101^p+1 | 0 1111 1110 1','Q C 1 01 0101^p | 0 1111 1110 1','TOPD: Q p zero digits'),
   ('RZC','STEP 10','STEP 9','RZC: 9 steps per digit'),
   ('EW','Q F 1111^p 0 |','Q F 1111^p 1 |','EW: Q last cell 1'),
   ('LPZ','Q F 1^2n+5 | 1','Q F 1^2n+4 | 1','LPZ: run 2n+4'),
   ('CSJ','Q C 1111 0101^n 01 1111^m+1 | 0 1111 11','Q C 1111 0101^n 01 1111^m | 0 1111 1111 11','CSJ: new left block m digits')]
for name,o,n,desc in P:
    open('pl.rule','w').write(inrule(name,o,n))
    r=subprocess.run('ulimit -s unlimited; /tmp/claude-1000/s/446330069410/scratchpad/chk/rc3 pl.rule',shell=True,capture_output=True,text=True).stdout.strip().splitlines()
    print('|',desc,'|',r[-1] if r else '?','|')
