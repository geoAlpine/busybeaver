# agFV_mk.py (agent FV, 2027-01-01): text only. Builds a test word: puts the motif 4H 4L 6H 4H (left to right) with the 6H at the given positions (counted from the right, 0 = last token) into a base word. No machine loop.
import sys
# text only: build a mutated token word from a base word file; args: base out pos1 pos2 ... (6H positions from the right)
base=open(sys.argv[1]).read().split(); out=sys.argv[2]; pos=[int(x) for x in sys.argv[3:]]
t=base[::-1]
for q in pos:
    for d,v in ((-1,'4H'),(1,'4L'),(2,'4H')):
        if 0<=q+d<len(t) and not t[q+d].startswith('6'): t[q+d]=v
    t[q]='6H'
open(out,'w').write(' '.join(t[::-1])+'\n')
