# agFT_mkrules.py (agent FT): random small root words with one birth in the call; the map vs a plain TM root call; agreeing ones are written as STEP rules.
import sys,random,re
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import agFT_bmap as bmap, agFT_inst as inst
from agFT_bmap import fmt
def rl(cells):
    out=[];i=0
    while i<len(cells):
        j=i
        while j<len(cells) and cells[j]==cells[i]: j+=1
        out.append('%s^%d'%(cells[i],j-i) if j-i>1 else cells[i]); i=j
    return ' '.join(out)
random.seed(7); got={}; tries=0
want=['CUT f=#','D1 S0 b=# L=#','S@# f=#','C@# S#@# b=# L=#','C@# S@# f=#','C@# C@# S@# f=#','C@# C@# S#@# b=# L=#']
while tries<40000 and len(got)<40:
    tries+=1
    H=random.choice([0,1,1,2,2,3]); pre=[]
    for h in range(H):
        for _ in range(random.choice([0,0,1])): pre.append(('3',0,random.randint(0,3)))
        pre.append(('D',random.choice([4,4,7,7,10,13]),random.randint(0,1)))
    nu=random.randint(1,3); Wc=random.choice(['one','AEb','AEa','Eb','Ea','11'])
    V=[random.randint(0,3) for _ in range(nu)]
    m=random.randint(2,6); n=3*m+1
    a=dict(n=n,pre=pre,V=V,nu=nu,val=sum(s*4**i for i,s in enumerate(V)),Wc=Wc)
    w=bmap.walk(pre,m)
    if w is None or w[1]<0: continue
    c,_=bmap.cap(Wc,nu,a['val'])
    if not (1<=c<=2**w[1]): continue
    cells=inst.root_cells(n,pre+[('3',0,s) for s in V],Wc)
    if cells is None: continue
    pr,err=bmap.birth_all(a)
    if err: continue
    n2,digs,W2,desc=pr
    key=re.sub(r'\d+','#',desc)+(' K0' if re.search(r'S@\d+ f=3$',desc) or desc=='CUT f=3' else '')+(' root' if not pre else '')+' W='+Wc
    if key in got: continue
    st,out=inst.tm(cells,10**7)
    if st is None: continue
    pc=inst.root_cells(n2,digs,W2)
    if pc is None: continue
    pc=pc.rstrip('0'); out=out.rstrip('0'); cells=cells.rstrip('0')
    got[key]=(pc==out,n,fmt(pre),V,Wc,desc,st,cells,out,n2,fmt(digs),W2)
bad=[k for k,v in got.items() if not v[0]]
print('instances',len(got),'mismatch',len(bad),bad)
with open(sys.argv[1],'w') as f:
    f.write('# agFT_inst.rule (agent FT, 2027-01-01): whole root calls of F15 that contain one birth (CUT or D\'1 with its cascade),\n')
    f.write('# on small concrete root words.  P is the root return before the call, Q the one the birth maps FT-1/2/3 predict\n')
    f.write('# (AGFT_2027-01-01.md).  Each proof is plain machine steps (STEP), so rule_check runs the TM itself.  Both sides\n')
    f.write('# are $-sides (blank beyond), as at a root return.  rule_check unmodified (coordinator build rc3).\n')
    f.write('SPEC 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF\n')
    for idx,(k,v) in enumerate(sorted(got.items())):
        ok,n,pre,V,Wc,desc,st,cells,out,n2,digs,W2=v
        if not ok: continue
        f.write('# %s :  n=%d  %s | V(lsd first)=%s  W=%s   ->  n=%d  %s  W=%s\n'%(desc,n,pre,V,Wc,n2,digs,W2))
        f.write('RULE FT%02d DIRECT\nP A $ | %s $\nQ A $ | %s $\nSTEP %d\nEND\n'%(idx,rl(cells),rl(out),st))
for k in bad: print(k, got[k][1:7], '\n  tm ',got[k][8],'\n  map',inst.root_cells(got[k][9],[],'blank') if False else got[k][9], got[k][10], got[k][11])
