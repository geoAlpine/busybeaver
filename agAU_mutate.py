# agAU_mutate.py (agent AU, 2026-12-19): input generator for the fuzz search (no machine loops here).
# usage: python3 agAU_mutate.py SEEDFILE N RANDSEED [INV]
#   seed lines "a r k1 .. km" or "RAREx a r k1 .. km" (a trailing "# ..." is ignored)
#   output lines "a r k1 .. km" inside INV: I3 (default) = I''' = {k1 >= 1, at most one odd, k1 odd => a >= 2}
#                                             I2 = I'' (k1 >= 2 in addition)
# Mutations (1..4 per output): +-2/+-4 on an element, insert an even element, delete an element, a +-1/+-2, r +-1/+-2,
# make one element odd (+1) if none is odd, move the odd value, set k1 to 1 or 2, set a to 2 or 3 (k1 odd focus),
# duplicate a block of the list.
import random, sys
seeds = []
for l in open(sys.argv[1]):
    l = l.split('#')[0].split()
    if not l: continue
    if l[0].startswith('RARE'): l = l[1:]
    try: seeds.append(list(map(int, l)))
    except ValueError: pass
N = int(sys.argv[2]); random.seed(int(sys.argv[3])); inv = sys.argv[4] if len(sys.argv) > 4 else 'I3'
def ok(a, r, k):
    if not k or k[0] < (2 if inv == 'I2' else 1): return False
    od = [x for x in k if x % 2]
    if len(od) > 1: return False
    if k[0] % 2 and a < 2: return False
    return a >= 0 and r >= 0 and all(x >= 0 for x in k) and len(k) < 300
out = 0; tries = 0
while out < N and tries < 50 * N:
    tries += 1
    s = random.choice(seeds); a, r, k = s[0], s[1], list(s[2:])
    for _ in range(random.randint(1, 4)):
        t = random.random()
        if t < 0.30 and k: i = random.randrange(len(k)); k[i] = max(0, k[i] + random.choice([-4, -2, 2, 4]))
        elif t < 0.40: k.insert(random.randrange(len(k) + 1), random.choice([0, 0, 2, 4, 6]))
        elif t < 0.50 and len(k) > 1: del k[random.randrange(len(k))]
        elif t < 0.58: a = max(0, a + random.choice([-2, -1, 1, 2]))
        elif t < 0.66: r = max(0, r + random.choice([-2, -1, 1, 2]))
        elif t < 0.74:
            if k and not any(x % 2 for x in k): i = random.randrange(len(k)); k[i] += 1
        elif t < 0.80:
            o = [i for i, x in enumerate(k) if x % 2]
            if o: i = o[0]; k[i] -= 1; j = random.randrange(len(k)); k[j] += 1
        elif t < 0.86 and k: k[0] = random.choice([1, 2]) if not any(x % 2 for x in k[1:]) else 2
        elif t < 0.92: a = random.choice([2, 3])
        elif k:
            i = random.randrange(len(k)); j = min(len(k), i + random.randint(1, 4)); k[j:j] = k[i:j]
    if ok(a, r, k): print(a, r, *k); out += 1
