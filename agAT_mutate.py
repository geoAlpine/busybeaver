# agAT_mutate.py (agent AT, 2026-12-19): input generator for the fuzz search (no machine loops here).
# usage: python3 agAT_mutate.py SEEDFILE N RANDSEED  (seed lines "RAREx a r k1 .. km"; output lines "a r k1 .. km", all in I'')
import random,sys
# mutate seed HOMEs (lines "RAREx a r k1..km"), keep I'': k1>=2, at most one odd, k1 odd => a>=2
seeds=[l.split()[1:] for l in open(sys.argv[1]) if l.startswith('RARE')]
N=int(sys.argv[2]); random.seed(int(sys.argv[3]))
def ok(a,r,k):
    if not k or k[0]<2: return False
    od=[x for x in k if x%2]
    if len(od)>1: return False
    if k[0]%2 and a<2: return False
    return a>=0 and r>=0 and all(x>=0 for x in k) and len(k)<200
out=0
while out<N:
    s=list(map(int,random.choice(seeds))); a,r,k=s[0],s[1],s[2:]
    for _ in range(random.randint(1,3)):
        t=random.random(); 
        if t<0.4 and k: i=random.randrange(len(k)); k[i]=max(0,k[i]+random.choice([-4,-2,2,4]))
        elif t<0.55: i=random.randrange(len(k)+1); k.insert(i,random.choice([0,0,2,4,6]))
        elif t<0.7 and len(k)>1: del k[random.randrange(len(k))]
        elif t<0.8: a=max(0,a+random.choice([-2,-1,1,2]))
        elif t<0.9: r=max(0,r+random.choice([-2,-1,1,2]))
        else:
            if k and not any(x%2 for x in k): i=random.randrange(len(k)); k[i]+=1
    if ok(a,r,k): print(a,r,*k); out+=1
