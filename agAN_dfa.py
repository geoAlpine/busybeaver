#!/usr/bin/env python3
"""agAN_dfa.py (agent AN, 2026-12-19): writes DFA tables for agAN_ctl.c (builds automata only; no machine is run).
  L KIND K OUT     KIND=ptail: L in P* s, |s|<=K (s does not start with P), else dead
  R KIND K DM OUT  KIND=win: last K compressed symbols (runs of 1 -> '+'), digits < DM
A DFA is built by exploring states (hashable python values) from the start; start state is the token 'START'."""
import sys
def build(start, delta, alpha):
    idx={start:0}; order=[start]; tab=[]
    i=0
    while i<len(order):
        s=order[i]; row=[]
        for x in range(alpha):
            t=delta(s,x)
            if t is None: row.append(-1); continue
            if t not in idx: idx[t]=len(order); order.append(t)
            row.append(idx[t])
        tab.append(row); i+=1
    return order,tab
def write(fn,order,tab,alpha):
    with open(fn,'w') as f:
        f.write(f"{len(order)} {alpha} 0\n")
        for r in tab: f.write(' '.join(map(str,r))+'\n')
    print(fn,len(order),'states')
LET='zotPOT'
def L_ptail(K):
    def d(s,x):
        if s=='START': s=None
        if s is None: return ('',) if x==3 else (LET[x],)
        w=s[0]
        if w=='' and x==3: return s
        w=w+LET[x]
        return (w,) if len(w)<=K else None
    return d
def R_win(K):
    def d(s,x):
        w,tr = ('',False) if s=='START' else s
        c='+' if x==1 else str(x)
        if c=='+' and w.endswith('+'): return (w,tr)
        w=w+c
        if len(w)>K: w=w[1:]; tr=True
        return (w,tr)
    return d
if __name__=='__main__':
    a=sys.argv
    if a[1]=='L':
        K=int(a[3]); o,t=build('START',L_ptail(K),6); write(a[4],o,t,6)
    else:
        K=int(a[3]); DM=int(a[4]); o,t=build('START',R_win(K),DM); write(a[5],o,t,DM)
