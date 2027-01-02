# text only (agent IF): cluster-cut suffixes  O_k S7,  E_k S6  (cells), and the token helper.  usage: agIF_syn.py O|E k [g]
import sys
T={'4L':'0111','4H':'0101','6H':'010111','6L':'011111'}
S={6:'011101101010101',7:'010101101010101'}
def cells(ws): return ''.join(T[w] for w in ws.split())
kind,k=sys.argv[1],int(sys.argv[2])
g=int(sys.argv[3]) if len(sys.argv)>3 else -1      # g>=0: U-cut suffix  U 4L^g cluster S
pre=cells('4H 4L 6H 4H'+' 4L'*g) if g>=0 else ''
if kind=='O': print(pre+cells('6L 4H'+' 4L 6H 4H'*(k-1))+S[7])
else: print(pre+cells('4H 4L 6H'+' 4L 4H 6H'*(k-1))+S[6])
