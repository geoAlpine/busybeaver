#!/usr/bin/env python3
# agHW_real.py (agent HW): checks the overflow tapes of the real run (EXIT lines at the inner pivot, filtered by agHW_f369.py)
# against the closure of AGHW sec. 3 (string and integer work only), and applies EXC as a string rewrite to each of them;
# the plain TM (agHS_tmq.c, env TMQ) must reach the rewritten tape in exactly 260926 + 8n + 14m steps.
# usage: TMQ=./tmq python3 -I agHW_real.py r3.txt [NTM]
import sys, os, subprocess; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from agHS_util import expand
from agHW_ytape import G, L as Ldig
TMQ=os.environ.get('TMQ','./tmq'); NTM=int(sys.argv[2]) if len(sys.argv)>2 else 20
cp=461373405; K=0; bad=0; tm=0; tmbad=0
for ln in open(sys.argv[1]):
    if not ln.startswith('EXIT'): continue
    f=ln.split(); c,h=expand(f[3:]); s=c.rstrip('0')
    j=K.bit_length()-1
    r=30 if K==0 else 31+j; B=cp if K==0 else cp+2**30*(2**(j+1)-1-K)
    pred=''.join(['1',Ldig(K,20),'0101'*12,G,'1111'*30,'0','1111']+['1111' if (B>>i)&1 else '1101' for i in range(r)]+['01'])
    if h!=369 or s!=pred: bad+=1; print('K',K,'differs')
    if K<NTM:
        n=(K ^ (K+1)).bit_length()-1; m=(B & -B).bit_length()-1
        Q=''.join(['1',Ldig(K+1,20),'0101'*12,G,'0101'*30,'0','1111']+['1111' if ((B-1)>>i)&1 else '1101' for i in range(r)]+['01'])
        out=subprocess.run([TMQ,'0000'+s[:369]+'['+s[369]+']'+s[370:]+'0000','0000'+Q[:369]+'['+Q[369]+']'+Q[370:]+'0000','400000'],capture_output=True,text=True).stdout.split()
        tm+=1
        if not(out[0]=='MATCH' and int(out[1])==260926+8*n+14*m): tmbad+=1; print('K',K,'TM',out,n,m)
    K+=1
print('overflow tapes',K,'differing from Y(K, 2^30-1, r_K, B_K):',bad,'| EXC on real tapes by plain TM',tm,'mismatches',tmbad)
