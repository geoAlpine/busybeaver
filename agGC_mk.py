# agGC_mk.py (agent GC): text only. Builds test words X.sigma for the locality test.
# usage: python3 agGC_mk.py <w_file> <it_file> <epochs,comma> <s list,comma> <seed> > infile ; also writes meta to stderr
import sys, random
wf, itf, eps, ss, seed = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], int(sys.argv[5])
random.seed(seed)
W = {}; NZ = {}
for ln in open(wf):
    p = ln.split(); W[int(p[0][2:])] = p[1:]
for ln in open(itf):
    if ln.strip().startswith('W_'):
        p = ln.split(); NZ[int(p[0][2:])] = int(p[1][3:])
def rnd(n, mode):
    out = []
    for _ in range(n):
        r = random.random()
        if mode in ('orb','orb2'): w = 4 if r < .8 else (6 if r < .95 else random.choice([8,10,12]))
        elif mode == 'wide': w = random.choice([4,6,8,10,12,14,20,30,52])
        elif mode == 'six': w = 4 if r < .4 else 6
        out.append('%d%s' % (w, random.choice('LH')))
    return out
ctxs = []
allw = sorted(W)
for a in [int(x) for x in eps.split(',')]:
    if a not in W or a not in NZ: continue
    B = W[a][-300:]
    for s in [int(x) for x in ss.split(',')]:
        sig = B[-s:]; n = 300 - s
        L = [('real', B[:-s])]
        for b in random.sample(allw, 4): L.append(('real%d' % b, W[b][-300:][:n]))
        for m in ['orb','orb2','six']:
            for ln in [0, 5, 40, n]: L.append(('%s%d' % (m, ln), rnd(ln, m)))
        for t in ['4H','4L','6H','6L']:
            for ln in [40, n]: L.append(('all%s_%d' % (t, ln), [t]*ln))
        for nm, X in L:
            print(NZ[a], ' '.join(X + sig))
            sys.stderr.write('%d %d %s\n' % (a, s, nm))
