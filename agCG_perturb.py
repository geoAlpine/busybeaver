# agCG_perturb.py (agent CG, 2026-12-20): builds perturbed input tapes for agCG_run (no machine steps here).
import sys,re,random
# perturb.py TAPE TOKENS N SEED : replace every maximal 1-run (bounded by single 0s on both sides, i.e. '0 1^t 0' with t in TOKENS)
# by a random token from TOKENS; head letter kept in place (runs touching the head are kept).
tape=sys.argv[1]; toks=[int(x) for x in sys.argv[2].split(',')]; N=int(sys.argv[3]); random.seed(int(sys.argv[4]))
hp=re.search('[A-F]',tape).start()
for k in range(N):
    out=[]; i=0
    # split into pieces: runs
    pieces=re.findall(r'[A-F]|1+|0+',tape)
    res=[]
    for j,pc in enumerate(pieces):
        if pc[0]=='1' and len(pc) in toks:
            prv=pieces[j-1] if j>0 else ''; nxt=pieces[j+1] if j+1<len(pieces) else ''
            if prv=='0' and nxt=='0' and not (j>=2 and pieces[j-2][0] in 'ABCDEF'):
                res.append('1'*random.choice(toks)); continue
        res.append(pc)
    print(''.join(res))
