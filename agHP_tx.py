# agHP_tx.py (agent HP, 2027-01-02): 64-bit examples of the br0 bulk map y = x + pi_b on 0110 occurrences (no machine loop).
# K=0 bulk map on bit strings (heights 0..n-1, little-endian): y = x + pi_b (+carry-in), pi_b = bits 1 at odd heights
import random
def add(x, p, c=0):
    y=[];
    for a,b in zip(x,p):
        s=a+b+c; y.append(s&1); c=s>>1
    return y
def sub(y,p):  # x = y - p  (mod 2^n)
    n=len(y); Y=sum(b<<i for i,b in enumerate(y)); P=sum(b<<i for i,b in enumerate(p)); X=(Y-P)%(1<<n)
    return [(X>>i)&1 for i in range(n)]
def occ(x): return [h for h in range(len(x)-3) if x[h:h+4]==[0,1,1,0]]
def s(x): return ''.join(map(str,reversed(x)))
n=64; pb=[h&1 for h in range(n)]
for name,y in [('(100)^*',[1 if h%3==0 else 0 for h in range(n)]),('(1000)^*',[1 if h%4==0 else 0 for h in range(n)]),('(110)^*',[0 if h%3==0 else 1 for h in range(n)])]:
    x=sub(y,pb); print(name,'y=',s(y),'occ(y)',len(occ(y)),'\n   x=',s(x),'occ(x)',len(occ(x)))
# random 0110-rich x whose image y is 0110-free on a long stretch: y random 0110-free by rejection
random.seed(1)
def rand_free(n):
    y=[]
    while len(y)<n:
        b=random.randint(0,1); t=y+[b]
        if len(t)>=4 and t[-4:]==[0,1,1,0]: continue
        y=t
    return y
y=rand_free(n); x=sub(y,pb); print('random 0110-free y',s(y),len(occ(y)),'\n   x=',s(x),'occ(x)',len(occ(x)))
