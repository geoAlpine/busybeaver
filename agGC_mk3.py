# agGC_mk3.py (agent GC): text only. Single-token perturbations of real (iterated) words at input position s+j (j = 0..3):
# flip the state, or change the width 4<->6 (state kept). Reference = the unperturbed word.
import sys
wf, itf, eps, ss = sys.argv[1:5]
W = {}; NZ = {}
for ln in open(wf):
    p = ln.split(); W[int(p[0][2:])] = p[1:]
for ln in open(itf):
    if ln.strip().startswith('W_'):
        p = ln.split(); NZ[int(p[0][2:])] = int(p[1][3:])
for a in [int(x) for x in eps.split(',')]:
    B = W[a][-300:]
    for s in [int(x) for x in ss.split(',')]:
        print(NZ[a], ' '.join(B)); sys.stderr.write('%d %d real\n' % (a, s))
        for j in range(4):
            i = len(B) - 1 - (s + j)
            for kind in ('flip', 'width'):
                C = list(B); t = C[i]; w, st = int(t[:-1]), t[-1]
                if kind == 'flip': C[i] = '%d%s' % (w, 'L' if st == 'H' else 'H')
                else: C[i] = '%d%s' % (6 if w == 4 else 4, st)
                print(NZ[a], ' '.join(C)); sys.stderr.write('%d %d %s%d:%s>%s\n' % (a, s, kind, j, t, C[i]))
