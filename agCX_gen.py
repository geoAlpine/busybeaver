# agCX_gen.py (agent CX, 2026-12-20): writes random C-configurations for agCX_lstar (string generation only, no simulation).
# usage: python3 agCX_gen.py SEED COUNT  -> lines "W TAPE"
# random C-configurations: left = 11 + blocks 0^(4i+3) 1^(4j+1) + final 0^(4i+3 or 4i) ; head C on 0 ; optional Z ; right = (1 b)* 11 with W in E
import random,sys
random.seed(int(sys.argv[1])); n=int(sys.argv[2])
def W():
    s=''
    while len(s)<random.randint(0,20):
        s+=random.choice(['.','11','.','1111'])
    return s
for _ in range(n):
    L='11'
    for b in range(random.randint(0,4)):
        L+='0'*(4*random.randint(0,2)+3)+'1'*(4*random.randint(0,2)+1)
    L+='0'*random.choice([3,4,7,8])
    w=W(); R=''.join('1'+('1' if c=='1' else '0') for c in w)+'11'
    Z='0' if random.random()<0.5 else ''
    print(w if w else '-', L+'[0]'+Z+R)
