# agHO_qstat.py (agent HO, 2027-01-02): reads the Q lines of agHO_trace (text only) and summarizes HO-1 / (W2) after root 1002.
import sys
for fn in sys.argv[1:]:
    n=0; nf=0; viol=0; minmarg=None; maxq=0; minmp=None; maxA=0; mind=None; byH={}
    for l in open(fn):
        if not l.startswith('Q'): continue
        f=l.split(); r=int(f[1])
        if r<=1002: continue
        d=dict(x.split('=') for x in f[2:]); H=int(d['H']); h2=int(d['h2']); mp=int(d['mprime']); pred=int(d['pred'])
        n+=1; maxq=max(maxq,int(d['dbits'])); maxA=max(maxA,int(d['A']))
        minmp=mp if minmp is None else min(minmp,mp)
        if h2<0: nf+=1; continue
        if mp<pred: viol+=1
        # margin: how far below eV-59 the second 0110 sits = pred-61 ... use pred (= eV-h2-2) - 57
        mg=pred-57; minmarg=mg if minmarg is None else min(minmarg,mg)
        byH[H]=byH.get(H,0)+1
    print(fn,'root exits after 1002:',n,'no two 0110:',nf,'m\' < pred:',viol,'min (pred-57):',minmarg,'max delta bits:',maxq,'max A:',maxA,'min m\':',minmp,'by H:',sorted(byH.items()))
