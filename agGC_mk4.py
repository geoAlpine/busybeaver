# agGC_mk4.py (agent GC): text only. sigma12 = last 12 tokens of the predicted W_206 (n_Z = 7) behind many left contexts.
import sys, random
random.seed(int(sys.argv[1]))
W8 = open('W206_800.txt').read().split(); sig = W8[-12:]
W = {}
for ln in open('w_k300.txt'):
    p = ln.split(); W[int(p[0][2:])] = p[1:]
def rnd(n, mode):
    out = []
    for _ in range(n):
        r = random.random()
        if mode == 'orb': w = 4 if r < .8 else (6 if r < .95 else random.choice([8, 10, 12]))
        else: w = 4 if r < .4 else 6
        out.append('%d%s' % (w, random.choice('LH')))
    return out
L = [('real800_288', W8[-300:-12]), ('real800_788', W8[:-12])]
for b in [215, 250, 300, 350, 400]: L.append(('real%d_288' % b, W[b][-300:][:288]))
for ln in [40, 100, 288]:
    for k in range(2): L.append(('orb%d_%d' % (ln, k), rnd(ln, 'orb')))
L.append(('six288', rnd(288, 'six')))
for t in ['4H', '4L', '6H', '6L']: L.append(('all%s_288' % t, [t] * 288))
for nm, X in L:
    print(7, ' '.join(X + sig)); sys.stderr.write('206 12 %s\n' % nm)
