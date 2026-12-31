# Independent re-check of the greatest fixed point with agCZ_ind (agent CZ's checker) as the oracle.
# Per round: for each active word w, run agCZ_ind with w as a proved word and every other active word as a hypothesis.
# Python only orchestrates; every search runs in C.  Usage: python3 -I agET_gfp_cz.py WORDFILE D [PATH_TO_agCZ_ind]
import subprocess,sys
M='1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC'
ws=[tuple(l.split()) for l in open(sys.argv[1]) if l.strip()]
ws=[w for w in ws if '1' in w[1]]
D=sys.argv[2]; act=set(ws); rnd=0
while True:
    rnd+=1; drop=[]
    for w in sorted(act):
        with open('gfp_one.txt','w') as f:
            for x in act:
                if x!=w: f.write(x[0].lower()+' '+x[1]+'\n')
            f.write(w[0]+' '+w[1]+'\n')
        out=subprocess.run([sys.argv[3] if len(sys.argv)>3 else './czind',M,D,'0','gfp_one.txt','0'],capture_output=True,text=True).stdout
        if 'CLOSED' not in out: drop.append(w)
    for w in drop: act.discard(w)
    print('round',rnd,'dropped',len(drop),'active',len(act)); sys.stdout.flush()
    if not drop: break
for w in sorted(act,key=lambda x:(x[0],len(x[1]),x[1])): print(*w)
