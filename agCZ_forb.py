# agCZ_forb.py (agent CZ, 2026-12-20): minimal forbidden factors from agCZ_rwin output (reads C output only, no machine steps).
# Usage: python3 agCZ_forb.py RWIN_OUTPUT MAXLEN   (blank cells "_" are read as 0)
import sys, itertools
f=sys.argv[1]; L=int(sys.argv[2])
seen=set()
for line in open(f):
    c,st,w=line.split()
    w=w.replace('_','0')  # blank = 0 for factor purposes
    seen.add(w)
# all factors that occur
fac=set()
for w in seen:
    for i in range(len(w)):
        for j in range(i+1,len(w)+1): fac.add(w[i:j])
# minimal forbidden words of length<=L: not in fac, but both proper factors (drop first / drop last) in fac
for n in range(1,L+1):
    for t in itertools.product('01',repeat=n):
        w=''.join(t)
        if w not in fac and (n==1 or (w[1:] in fac and w[:-1] in fac)): print(w)
