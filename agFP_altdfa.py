# agFP_altdfa.py -- writes the transition table of the "alternation-compressing" DFA used by agFP_ctl (tables only, no TM loop).
# State = (pre, last, L): L = length of the maximal alternating suffix (no two equal neighbours) of the cells read, capped at k;
# last = last cell read; pre = the k cells read just before that alternating suffix.
# Reading c: if c != last, L := min(L+1, k); else pre := last k cells of (pre . alternating suffix), last := c, L := 1.
# Start (blank) = (0^k, 0, 1); reading 0 keeps it. usage: python3 agFP_altdfa.py k > file
import sys
k=int(sys.argv[1])
def alt(last,L): # the alternating suffix of length L ending with last
    return [ (last if (L-1-i)%2==0 else 1-last) for i in range(L) ]
start=(tuple([0]*k),0,1)
idx={start:0}; order=[start]; tr=[]
i=0
while i<len(order):
    pre,last,L=order[i]; row=[]
    for c in (0,1):
        if c!=last: ns=(pre,c,min(L+1,k))
        else:
            w=list(pre)+alt(last,L); ns=(tuple(w[-k:]),c,1)
        if ns not in idx: idx[ns]=len(order); order.append(ns)
        row.append(idx[ns])
    tr.append(row); i+=1
print(len(order))
for r in tr: print(r[0],r[1])
