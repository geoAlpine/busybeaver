# text only: test the right-end regular language on full words (real W_2..W_28, K300 words W_210..W_412)
from agHZ_load import *
import re,sys
from collections import Counter
F=int(sys.argv[1]) if len(sys.argv)>1 else 120
r=real(); w=w300(); it,E=it300()
allw=[(a,r[a][0],r[a][1],'R') for a in sorted(r)]+[(a,it[a][0],w[a],'I') for a in sorted(w) if a in it]
CL={6:r'4H 4L 6H(?: 4L 4H 6H)*',7:r'(?:4H 4H 4L 4L )?6L 4H(?: 4L 6H 4H)*',8:r'4H 4L 4H 4L 8L 4L 4H 6L(?: 4L 4L 6L)*',5:r'4H 4L 6H 4H(?: 4L){0,3}'}
UNIT=r'4H 4L 6H 4H(?: 4L)*'
JUNK=Counter(); fails=[]; okc=0
for a,nz,t,src in allw:
    if len(t)<F+5: continue
    s=' '.join(t[-F:])
    m=re.search(r'(?:^| )('+CL[nz]+r')$',s) if nz in CL else None
    if not m: fails.append((src,a,nz,'cluster',' '.join(t[-12:]))); continue
    rest=s[:m.start(1)].strip()
    # strip conveyor units from the right
    m2=re.search(r'((?:(?:^| )'+UNIT+r')*)( 4L)*$',' '+rest)
    core=(' '+rest)[:m2.start()].strip() if m2 else rest
    # what remains at the left (beyond the frozen zone) is not tested; record the junk between cluster and first unit
    tail=re.sub(r'^(?:'+UNIT+r' ?)+','',(' '+rest)[m2.start():].strip()) if m2 else ''
    # depth reached by the grammar (in tokens from the right)
    depth=F-len(core.split()) if core else F
    JUNK[(nz,depth>=F-1)]+=1
    if depth<F-40: fails.append((src,a,nz,'grammar depth %d'%depth, core.split()[-8:]))
    else: okc+=1
print('F=',F,'ok',okc,'fail',len(fails))
for x in fails[:40]: print('  ',x)
print(JUNK)
