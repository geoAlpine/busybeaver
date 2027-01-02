# text only: builds synthetic L-words (left filler + U-unit + 4L^g + cluster) for one-epoch tests.  usage: syn.py kind k g [filler]
import sys
kind,k,g=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
fill=(sys.argv[4] if len(sys.argv)>4 and sys.argv[4] else '4L 6H 4H 4H 4L 6H 4H 4H 4L 6H 4H').split()
U=['4H','4L','6H','4H']
if kind=='E': C=['4H','4L','6H']+['4L','4H','6H']*(k-1)
elif kind=='O': C=['6L','4H']+['4L','6H','4H']*(k-1)
elif kind=='R': C=[]      # restart: lone unit, 4L^g to the right
w=fill+U+['4L']*g+C
print(' '.join(w))
sys.stderr.write('suffix_tokens=%d\n'%(len(U)+g+len(C)))
