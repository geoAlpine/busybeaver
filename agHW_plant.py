#!/usr/bin/env python3
# agHW_plant.py (agent HW): planted errors in the new rules of agHW_tr.rule; each must make rule_check / rc3 FAIL.
# env RULES = the rule file, RC = the checker binary.  (Text substitution only.)
import os, subprocess
RULES=os.environ.get('RULES','agHW_tr.rule'); RC=os.environ.get('RC','./rule_check')
src=open(RULES).read(); start=src.index('# ==== agent HW')
def plant(rule, old, new, tag):
    i=src.index('RULE '+rule+' DIRECT', start); j=src.index('\nEND', i)
    body=src[i:j]; assert old in body, (rule, old)
    t=src[:i]+body.replace(old,new,1)+src[j:]
    open('/tmp/agHW_plant.rule' if not os.environ.get('TMPD') else os.environ['TMPD']+'/pl.rule','w').write(t)
    fn='/tmp/agHW_plant.rule' if not os.environ.get('TMPD') else os.environ['TMPD']+'/pl.rule'
    out=subprocess.run([RC,fn],capture_output=True,text=True).stdout.strip().split('\n')[-1]
    print('%-6s %-40s %s'%(rule,tag,out))
plant('EXC','STEP 260430','STEP 260431','concrete part one step long')
plant('EXC','Q C 1111 0101^n 0101^12 0111','Q C 1111 0101^n 0101^12 1111','Q: gadget first digit changed')
plant('EXC','Q C 1111 0101^n','Q C 1111 0101^n+1','Q: tau digits n+1')
plant('EXC','P C 0101 1111^n 0101^12','P C 0101 1111^n 0101^11','P: T low 11 digits')
plant('EXC','APPLY BFX n:=2n+25','APPLY BFX n:=2n+23','BFX two short')
plant('EXC','0101^30 | 0 1111 1111^m 1101','0101^29 1111 | 0 1111 1111^m 1101','Q: V top digit kept')
plant('EXC2','APPLY FCH1 n:=2n+26','APPLY FCH1 n:=2n+25','FCH1 one short')
plant('EXC2','P C 0101 1111^n 0101^12 0 ','P C 0101 1111^n 0101^12 1 ','P: junction 1')
plant('EXC2','Q C 1111 0101^n 0101^12','Q C 1111 0101^n 0101^11 1111','Q: T low digit 11 kept 1')
plant('TOPW','Q C $ 1 0101^33 010','Q C $ 1 0101^32 010','Q: 32 top digits')
plant('TOPW','P C $ 1 1111^20','P C $ 1 1111^19','P: tau 19 digits')
plant('TOPW2','Q C $ 1 0101^34 0 ','Q C $ 1 0101^33 0 ','Q: 33 digits')
plant('TOPW2','STEP 254938','STEP 254937','concrete part one short')
plant('TOPW3','Q C $ 1 0101^35 010','Q C $ 1 0101^35 0 1 1','Q: junction 0 1 1')
plant('TOPW3','P C $ 1 1111^22','P C $ 1 1111^21','P: tau 21 digits')
