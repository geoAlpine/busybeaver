# text only: tabulates rows.txt (from ana2.py) for AGIH: (T) counterexamples, Theorem IH-A premise/conclusion, Corollary IH-B, (Tw), stop signature
from collections import Counter,defaultdict
rows=[]
for l in open('rows.txt'):
    r=l.split(None,7); sig,L=r[7].rsplit(' ',1)
    rows.append((r[0].split(':')[0],r[1],*map(int,r[2:7]),sig,int(L)))
src=sorted(set(r[0] for r in rows))
def per(f): c=Counter(r[0] for r in rows if f(r)); return ' '.join('%s:%d'%(s,c[s]) for s in src)
print('epochs                           ',per(lambda r:True))
print('F_a>=76                          ',per(lambda r:r[5]>=76))
print('(T) fails: F_a>=76, q<52         ',per(lambda r:r[5]>=76 and r[3]<52))
print('(T) fails, q range:',sorted(set(r[3] for r in rows if r[5]>=76 and r[3]<52)))
prem=lambda r:r[5]>=76 and r[6]>=76 and r[4]>=76+r[2]
print('IH-A premise (F_a,F_a+1>=76, widths to 76+s)',per(prem),' min q:',min(r[3] for r in rows if prem(r)))
print('F_a>=76 and F_a+1>=76            ',per(lambda r:r[5]>=76 and r[6]>=76), ' min q:',min(r[3] for r in rows if r[5]>=76 and r[6]>=76),' min qw-s:',min(r[4]-r[2] for r in rows if r[5]>=76 and r[6]>=76))
print('(Tw): widths transported to 76+s whenever F_a>=76:',per(lambda r:r[5]>=76 and r[4]>=76+r[2]),' fails:',[(r[0],r[1],r[4]) for r in rows if r[5]>=76 and r[4]<76+r[2]])
cb=lambda r:r[5]>r[3]+3 and r[4]>r[3]+3 and 24+r[2]<=r[3]<r[8]-3
print('IH-B (first change q in a defect-free, width-kept window): F_a+1-(q-s) histogram',sorted(Counter(r[6]-(r[3]-r[2]) for r in rows if cb(r)).items()), per(cb))
print('q - F_a histogram when F_a<q+4 (change at/after a defect):',sorted(Counter(max(-10,min(10,r[3]-r[5])) for r in rows if r[5]<=r[3]+3 and r[3]<r[8]-3).items()))
print('stop signature at q (q>=22, q<len-3), by source:')
c=defaultdict(Counter)
for r in rows:
    if 22<=r[3]<r[8]-3: c[r[0]][r[7] + (' at a defect (q<=F_a+2)' if r[3]<=r[5]+2 and r[3]>=r[5]-2 else ' in L (q<F_a-2)' if r[3]<r[5]-2 else ' beyond')] +=1
for s in src: print('  ',s,dict(c[s]))
