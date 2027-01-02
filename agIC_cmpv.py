# text only: compares the visit sequences (entry state, exit state, in, out over the read extent) of traces with different left contexts
import sys
def vis(t): return [(x[4],x[6],x[7],x[10],x[12]) for x in (l.split() for l in open('e_%s.txt'%t) if l.startswith('SEG'))]
base=sys.argv[1]; B=vis(base)
for t in sys.argv[2:]:
    V=vis(t); d=[i for i in range(min(len(B),len(V))) if B[i]!=V[i]]
    print(base,'vs',t,'visits',len(B),len(V),'first difference',d[:3],'n_diff',len(d))
