# agFP_rundfa.py -- writes the transition table of the "run history" DFA for agFP_ctl / agFP_leak (tables only, no TM loop).
# The DFA remembers the last J completed maximal runs and the current run, each as (symbol, length class);
# length class = the length if <= cap, else cap+1 / cap+2 for odd / even lengths > cap (parity is kept).
# The infinite blank run is its own class 'inf'. Start = current run (0, inf), no history; reading 0 keeps it.
# usage: python3 agFP_rundfa.py J cap > file
import sys
J=int(sys.argv[1]); cap=int(sys.argv[2])
def inc(cl):
    if cl=='inf': return 'inf'
    if cl<cap: return cl+1
    if cl==cap: return cap+1
    return cap+2 if cl==cap+1 else cap+1
start=((),(0,'inf'))
idx={start:0}; order=[start]; tr=[]
i=0
while i<len(order):
    hist,(sym,cl)=order[i]; row=[]
    for c in (0,1):
        if c==sym: ns=(hist,(sym,inc(cl)))
        else:
            h=(hist+((sym,cl),))[-J:] if J>0 else ()
            ns=(h,(c,1))
        if ns not in idx: idx[ns]=len(order); order.append(ns)
        row.append(idx[ns])
    tr.append(row); i+=1
print(len(order))
for r in tr: print(r[0],r[1])
