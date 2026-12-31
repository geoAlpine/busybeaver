# agEG_phi.py — AGEG summarizer (parses agEE_fast MODE 1 output only; no machine loop)
# summarizer: Phi = (j_root-1) - kappa(root word) at every RET; kappa = 2*#D3 + sum(2-j_p)
import sys,re,collections
fn=sys.argv[1]; init=int(sys.argv[2]); WSEG=len(sys.argv)>3
prev=None; ev=[]; hist=collections.Counter(); trans=collections.Counter(); bad=0; worst=-99
for L in open(fn):
    if L.startswith('RA ') or L.startswith('RB '):
        ev.append(L.split()[1]+(L.split()[2] if L.startswith('RB') else ''))
    if not L.startswith('RET #'): continue
    m=re.match(r'RET #(\d+) n=(-?\d+) .*? : (.*)$',L.rstrip()); k,n,toks=int(m.group(1)),int(m.group(2)),m.group(3).split()
    kap=0; ok=not toks[0].startswith("|") and not any(t.startswith("...(") for t in toks); nd=0
    for t in toks:
        if t in('|','|b','$'): break
        if re.match(r'^3\.[0-3]$',t): kap+=2; nd+=1
        elif re.match(r'^D\d+\.[01]$',t): kap+=2-(int(t[1:].split('.')[0])-1)//3; nd+=1
        else: ok=False; break
    if ok:
        ii=toks.index(t) if t in ("|","|b","$") else len(toks)
        if WSEG and t in ("|","|b") and ii+1<len(toks) and toks[ii+1]!="$": kap+=2
    if n<4 or not ok: phi=None
    else: phi=(n-1)//3-1-kap
    if k>=init and phi is not None:
        hist[phi]+=1; worst=max(worst,phi)
        if prev is not None and prev[1] is not None:
            d=phi-prev[1]; key=(' '.join(ev) if ev else '-')
            dn=n-prev[0]
            trans[(('normal' if dn==3 else 'reset'), d, key[:60])]+=1
    prev=(n,phi); ev=[]
print('Phi histogram',sorted(hist.items()),' max',worst)
for kk,v in sorted(trans.items(), key=lambda a:(-a[1]))[:40]: print(v,kk)
