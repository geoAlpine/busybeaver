# text only (agent IC): writes FAMH*/UR*/MU* (RIG in m) from famH2.json and the agIC_visit answers rH2.txt, appends to agIC_reader.rule.
import json
M=json.load(open('famH2.json')); R={}
for l in open('rH2.txt'):
    x=l.split(); R[x[0]]=dict(kv.split('=') for kv in x[1:])
sp=lambda w:' '.join(w)
r='# FAMH / UR (RIG in m): a call through the U-unit 4H 4L 6H 4H (carry state 0101 0101 010111 0101) and a run of n 4-tokens in carry state\n# (0101)^n into a tail X (absorbing 4L, or the eat front), for every n.  Generated from the traces with n = 4, 5, 6 (gaps of O_k, E_k, R_j).\n'
for i,(X,A,ms) in enumerate(M):
    t=int(R['t%d'%i]['steps']); Xo=R['t%d'%i]['out']
    r+='RULE FAMH%d INDUCTION n\nP E 1 | 0101^n %s\nQ D | 1 0111^n %s\nBASE\nSTEP %d\nINDSTEP\nSTEP 4\nAPPLY FAMH%d\nSTEP 4\nEND\n'%(i,sp(X),sp(Xo),t,i)
    m=ms[0]; rest=m['n']-18-t-8*m['k']; Ao=m['Ao']
    r+='RULE UR%d DIRECT\nP E 1 | %s 0101^n %s\nQ D | 1 %s 0111^n %s\nSTEP 18\nAPPLY FAMH%d n:=n\nSTEP %d\nEND\n'%(i,sp(A),sp(X),sp(Ao),sp(Xo),i,rest)
    for j,m in enumerate(ms):
        r+='RULE MU%d_%d DIRECT\nP E 1 | %s\nQ D | 1 %s\nAPPLY UR%d n:=%d\nEND\n'%(i,j,sp(m['IN']),sp(m['OUT']),i,m['k'])
open('agIC_reader.rule','a').write(r)
