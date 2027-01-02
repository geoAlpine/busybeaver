# agHM_words.py (agent HM, 2027-01-02): string checks only (no machine steps): Lemma HM-1 on the words of L_BCH2, Lemma HM-R on right sides 0 1111 D^r 0 1, and the L-side token words.
# HM: word checks for Lemma HM-1 and Lemma HM-R (pure string combinatorics, no machine steps)
import itertools, re
PHI=re.compile(r'00(1110)*1101'); THETA=re.compile(r'0(1110)*1101')
# HM-1: every u in L_BCH2 (w = {eps,0}{1110,11100}^k, k<=6, parity odd), pre-sweep tape (10)^P u, P=2,3: a Phi starts at >= y-1
n=0; bad=0
for lead in ['','0']:
  for k in range(0,7):
    for blocks in itertools.product(['1110','11100'],repeat=k):
      par=(1 if lead else 0)+sum(1 for b in blocks if b=='11100')
      if par%2==0: continue
      u=lead+''.join(blocks)+'1101'+'1'
      for P in (2,3):
        pre='0'+'10'*P+u; y=1+2*P   # index of y in pre (f at index 0)
        ok=any(m.start()>=y-1 for m in [re.match(PHI.pattern,pre[i:]) and type('M',(),{'start':lambda s,i=i:i})() for i in range(len(pre))] if m)
        n+=1; bad+= (not ok)
print("HM-1 words",n,"without a Phi at >= y-1:",bad)
# HM-R: 0 1111 D^r 0 1 000 has no Theta occurrence (r <= 12, all digit strings)
n=0; bad=0
for r in range(0,13):
  for ds in itertools.product(['1111','1101'],repeat=r):
    w='0'+'1111'+''.join(ds)+'01'+'0000000'
    n+=1
    if any(re.match(THETA.pattern,w[i:]) for i in range(len(w))): bad+=1
print("HM-R right sides",n,"with a Theta:",bad)
# L side: words of digits {0101,1111} with at most one marker 0 1101, then the pivot and R: the only Theta is the marker
n=0; bad=0
for l in range(0,9):
  for ds in itertools.product(['0101','1111'],repeat=l):
    for mk in range(-1,l+1):
      parts=list(ds); 
      if mk>=0: parts.insert(mk,'01101')
      w='1'+''.join(parts)+'0'+'1111'+'1101'+'1111'+'01'+'000'
      occ=[i for i in range(len(w)) if re.match(THETA.pattern,w[i:])]
      exp=[] if mk<0 else [1+sum(len(p) for p in parts[:mk])]
      n+=1; bad+= (occ!=exp)
print("L-digit tapes",n,"with a Theta other than the marker:",bad)
# with junctions J = 0 11111 0 1 as extra tokens (CKH levels) and the marker
n=0; bad=0
for l in range(0,8):
  for ds in itertools.product(['0101','1111','0111110'+'1'],repeat=l):
    w='1'+''.join(ds)+'0'+'1111'+'1101'+'01'+'000'
    occ=[i for i in range(len(w)) if re.match(THETA.pattern,w[i:])]
    n+=1; bad+= (occ!=[])
print("L tapes with junctions (no marker)",n,"with a Theta:",bad)
