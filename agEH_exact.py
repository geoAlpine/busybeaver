# agEH_exact.py (agent EH) -- summarizer only: parses agEE_fast / agEH_fast MODE 1 output; no machine loop
# summarizer: slack (log2 ticks into digit - required) for pre-V digits; histogram of min slack and where
import sys,re,collections
for fn,init in ((sys.argv[1],32),(sys.argv[2],27)):
  H=collections.Counter(); ex=[]
  for L in open(fn):
    if not L.startswith('RET #'): continue
    m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n,toks=int(m.group(1)),int(m.group(2)),m.group(3).split()
    if k<init or n<4: continue
    d=[]
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): d.append(('3',0,t))
        elif re.match(r'^D\d+\.[01]$',t): d.append(('D',(int(t[1:].split('.')[0])-1)//3,t))
        else: d=None; break
    if d is None: continue
    i=len(d)
    while i>0 and d[i-1][0]=='3': i-=1
    a=(n-1)//3-1; mn=(99,None)
    for idx,(ty,jp,t) in enumerate(d[:i]):
        s=a-(2 if ty=='3' else 1)
        if s<mn[0]: mn=(s,idx,t,i)
        a+= -2 if ty=='3' else jp-2
    if mn[1] is None: H['noPreV']+=1; continue
    H[mn[0] if mn[0]<12 else '>=12']+=1
    if mn[0]<=1 and len(ex)<6: ex.append((k,n,mn,' '.join(x[2] for x in d[:i+1])))
  print(fn.split('/')[-1],sorted(H.items(),key=str))
  for e in ex: print('  ',e)
