# agEH_pred.py (agent EH) -- summarizer only: parses agEE_fast / agEH_fast MODE 1 output; no machine loop
# summarizer: predicted dPhi per root call (episode accounting, AGEH Lemma EH-K) vs observed, from trans.py output
import sys,re,collections
def wt(w):
    w=w.replace(' $','').strip()
    return {'|':'0','|b':'b0','| a2':'11','|b a1':'11','|b a1 .1 a2':'Eb','|b .2 a2':'AEb','| a1 .2 a2':'AEb','|b a1 .1 a1 .1 a2':'Ea','|b .2 a1 .1 a2':'AEa','| a2 .1 a1 .1 a2':'Ea'}.get(w,'?')
RULE={'0':'0','b0':'0','11':'0','Ea':'1011','AEa':'1011','Eb':'11','AEb':'11'}
ok=bad=skip=0; C=collections.Counter(); B=[]
for fn in sys.argv[1:]:
  for L in open(fn):
    m=re.match(r'CALL (\d+) n (\d+)->(\d+) dn=(-?\d+) Phi (-?\d+)->(-?\d+) dPhi=(-?\d+) \|V\| (\d+)->(\d+) pre (\d+)->(\d+) W \[(.*?)\]->\[(.*?)\] EV (.*)$',L)
    g=m.groups(); ev=g[13]; w0=wt(g[11]); w1=wt(g[12])
    if w0=='?' or w1=='?': skip+=1; continue
    es=[e for e in ev.split(' ; ') if e.startswith('RA:')]
    pred=1; w=w0; i=0; kinds=[]
    while i<len(es):
        e=es[i]
        if e.startswith('RA:EXT'):
            pred+=2; w='Ea'; i+=2; kinds.append('EXT'); continue   # EXT macro = 2 RAs (the 2nd is the r=0 CUT inside it)
        wr=RULE[w]
        if e.startswith('RA:CUT'):
            f=int(re.search(r' f=(\d+)',e).group(1))
            if f==3: pred-=6+(2 if wr=='11' else 0); kinds.append('CUT3/'+wr)
            else: pred-=9+(2 if wr=='1011' else 0); kinds.append('CUTf/'+wr)
        elif e.startswith('RA:DP1'):
            pred-=9+(2 if wr=='1011' else 0); kinds.append('D1/'+wr)
        i+=1
    obs=int(g[6])
    if pred==obs: ok+=1
    else: bad+=1; B.append(L[:200])
    C[(' '.join(kinds) or 'none',obs)]+=1
print('match',ok,'mismatch',bad,'skipped (Delta/Omega wall at a RET)',skip)
for b in B[:10]: print(' BAD',b)
for k,v in sorted(C.items()): print(v,k)
