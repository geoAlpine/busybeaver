# agEH_seg.py (agent EH) -- summarizer only: parses agEE_fast/agEH_fast MODE 1 output (no machine loop).
# Checks the consequences of AGEH Lemma EH-5 (segment lemma) at every post-INIT root return:
#   Phi* := Phi - 2*[W in E_a family];  a_W := 1 if the W at the start of the current segment (the W right after the
#   last CUT/D'1 call) is E_b or 11 (absorbs one carry), else 0
#   (i) Phi* <= a_W at every return;  (ii) Phi = 2 only with W = A(E_a);  (iii) no call has both EXT and CUT/D'1;
#   (iv) after a call with CUT/D'1: Phi <= -3;  (v) EXT-only calls start at Phi <= -1;  (vi) calls starting at
#   Phi* >= 1, or Phi* = 0 with a_W = 0, contain a CUT/D'1.
import sys,re,collections
WT={'|':'0','|b':'0','| a2':'11','|b a1':'11','|b a1 .1 a2':'Eb','|b .2 a2':'AEb','| a1 .2 a2':'AEb',
    '|b a1 .1 a1 .1 a2':'Ea','|b .2 a1 .1 a2':'AEa','| a2 .1 a1 .1 a2':'Ea'}
def kap(d): return sum(2 if p=='3' else 2-(p-1)//3 for p in d)
for fn,init in zip(sys.argv[1::2],map(int,sys.argv[2::2])):
    rets=[]; ev=[]; viol=collections.Counter(); cnt=collections.Counter()
    for L in open(fn):
        if L.startswith('RA '): ev.append(L.split()[1]+('0' if ' r=0 ' in L else ''))
        if not L.startswith('RET #'): continue
        m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n,toks=int(m.group(1)),int(m.group(2)),m.group(3).split()
        d=[]; ok=True
        for i,t in enumerate(toks):
            if t in('|','|b','$'): w=' '.join(toks[i:-1]) if toks[-1]=='$' else ' '.join(toks[i:]); break
            if re.match(r'^3\.[0-3]$',t): d.append('3')
            elif re.match(r'^D\d+\.[01]$',t): d.append(int(t[1:].split('.')[0]))
            else: ok=False; break
        W=WT.get(w.strip(),None) if ok else None
        phi=(n-1)//3-1-kap(d) if (ok and W and n>=4) else None
        rets.append((k,phi,W,ev)); ev=[]
    segW=None
    for (k0,p0,W0,_),(k1,p1,W1,e1) in zip(rets,rets[1:]):
        if segW is None or any(x in('CUT','DP1') for x in e1): segW=W1     # W at the start of the current segment
        if k1<=init or p1 is None: continue
        ps=p1-2*(W1 in('Ea','AEa')); aw=1 if segW in('Eb','11') else 0
        cnt['returns']+=1
        if ps>aw: viol['(i)']+=1
        if p1==2 and W1!='AEa': viol['(ii)']+=1
        if p1==2: cnt['Phi=2 (all A(E_a))']+=1
    for (k0,p0,W0,_),(k1,p1,W1,e1) in zip(rets,rets[1:]):
        if k0<init or p0 is None or p1 is None: continue
        hasRA=any(x in('CUT','DP1') for x in e1); hasEXT='EXT' in e1
        cnt['calls']+=1
        if hasRA and hasEXT: viol['(iii)']+=1
        if hasRA and p1>-3: viol['(iv)']+=1
        if hasEXT and not hasRA and p0>-1: viol['(v)']+=1
        ps0=p0-2*(W0 in('Ea','AEa')); aw0=1 if W0 in('Eb','11') else 0
        if (ps0>=1 or (ps0==0 and aw0==0)) : 
            cnt['forced calls']+=1
            if not hasRA: viol['(vi)']+=1
        if hasRA: cnt['RA calls']+=1; cnt['RA call start Phi*=%d aW=%d'%(ps0,aw0)]+=1
    print(fn.split('/')[-1],dict(cnt),'violations',dict(viol) or 'none')
