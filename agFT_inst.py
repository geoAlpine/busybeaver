# agFT_inst.py (agent FT): encode root words to cells and run a plain TM root call (agFT_rootsim, C). Helper for agFT_mkrules.py.
import os
RS=os.environ.get('ROOTSIM','_build/agFT_rootsim')
import sys,subprocess,random,itertools
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import agFT_bmap as bmap
from agFT_bmap import fmt
WC={'blank':'','one':'1','11':'11','Eb':'11011','AEb':'10011','Ea':'1101011','AEa':'1001011'}
def enc(digs,Wc):
    out='';borrow=False
    for t,p,s in digs:
        if t=='3': c={0:'1110',1:'1010',2:'11110',3:'10110'}[s]
        else: c=('1'*(p+2)+'0') if s==1 else ('10'+'1'*p+'0')
        if borrow: assert c[0]=='1'; c=c[1:]
        out+=c; borrow=(t=='3' and s>=2)
    w=WC[Wc]
    if borrow:
        if not w or w[0]!='1': return None
        w=w[1:]
    return out+w
def root_cells(n,digs,Wc):
    e=enc(digs,Wc)
    return None if e is None else '000'+'1'*n+'0'+e
def tm(cells,lim=10**8):
    r=subprocess.run([RS,cells,str(lim)],capture_output=True,text=True).stdout.split()
    if r[0]!='STEPS': return None,r[0]
    return int(r[1]),r[3] if len(r)>3 else ''
