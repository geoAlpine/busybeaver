#!/usr/bin/env python3
"""agBP_birthcheck.py (2026-12-20, agent BP): from the output of agBP_cover.py, writes a rule file with one zero-line DIRECT rule per
life rule: P = the life rule's P, Q = the (Pi) birth  A 1 | 0 110^(2k+1) 1 Z(i,j) $  with i, j, k the affine map of agBP_cover.
The UNCHANGED rule_check then checks P = Q as forms, i.e. for every n, m, p (RULES OK 78 = every map is exact).
usage: agBP_birthcheck.py COVER_OUTPUT OUT.rule"""
import re, sys
rows=[l.split() for l in open(sys.argv[1])]
def ex(s):  # "n + p + 2" tokens -> rule_check expr
    return s.replace(' ','')
P={}
for fn in ['agBN_rules.rule','agBN_rules2.rule','agBN_rules3.rule']:
    L=open(fn).read().split('\n')
    for k,l in enumerate(L):
        if l.startswith('RULE NLIFE'): P[(fn,l.split()[1])]=L[k+1]
out=['SPEC 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---']
for line in open(sys.argv[1]):
    m=re.match(r'(F\d) (\S+)\s+(\S+)\s+i = (.*?)\s+j = (.*?)\s+k = (.*?)\s+matches',line)
    fam,nm,fn,i,j,k=m.groups()
    i,j,k=ex(i),ex(j),ex(k)
    # 2k+1 with k affine: double coefficients
    def dbl(e):
        t=[]
        for x in e.split('+'):
            mm=re.fullmatch(r'(\d*)([nmp]?)',x); a=int(mm.group(1)) if mm.group(1) else 1
            t.append('%d%s'%(2*a,mm.group(2)))
        return '+'.join(t)+'+1'
    Z='0110' if fam=='F1' else '1'
    out+=['RULE BC_%s_%s DIRECT'%(fn.split('.')[0][-6:],nm), P[(fn,nm)], 'Q A 1 | 0 110^%s 1 0110110111^%s %s 0111^%s 01 $'%(dbl(k),i,Z,j),'END']
open(sys.argv[2],'w').write('\n'.join(out)+'\n')
