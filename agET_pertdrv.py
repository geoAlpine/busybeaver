# agET_pertdrv.py (agent ET): orchestrates agET_pert runs (no machine steps here): random perturbations of gaps AND defect bits of an orbit snapshot.
# Run in a directory holding ./pert (agET_pert), r22.txt/l22.txt (agCZ_rwin R/L 22 at 1e9 steps) and cfg0.txt (snapshot: STATE HEADINDEX TAPE). Usage: SEED NRUN STEPS [MINGAP]
import re,random,subprocess,sys
random.seed(int(sys.argv[1])); NRUN=int(sys.argv[2]); STEPS=sys.argv[3]; LO=int(sys.argv[4]) if len(sys.argv)>4 else 11
M='1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC'
q,hidx,s=open('cfg0.txt').read().split(); hidx=int(hidx)
head=s[:hidx+1]; rest=s[hidx+1:]
toks=re.findall(r'(?:10)+|.',rest)
runs=[i for i,t in enumerate(toks) if t.startswith('10')]
defs=[i for i in range(len(toks)) if toks[i] in '01' and 0<i<runs[-1]]
for it in range(NRUN):
    tk=list(toks); desc=[]
    for _ in range(random.randint(1,4)):
        if random.random()<0.5:
            i=random.choice(runs[1:]); n=len(tk[i])//2
            n2=max(LO,n+random.randint(-200,200)); tk[i]='10'*n2; desc.append(('g',runs.index(i),n,n2))
        else:
            i=random.choice(defs); tk[i]='1' if tk[i]=='0' else '0'; desc.append(('d',i))
    open('cfgp%s.txt'%sys.argv[1],'w').write('%s %d %s\n'%(q,hidx,head+''.join(tk)))
    out=subprocess.run(['./pert',M,STEPS,'22','r22.txt','l22.txt','cfgp%s.txt'%sys.argv[1],'0110001','00001','00011','001011001','0011001','0001011'],capture_output=True,text=True).stdout
    lines=[l for l in out.splitlines() if l!='done']
    print(it,desc,' | '.join(lines)); sys.stdout.flush()
