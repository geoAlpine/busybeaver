# agGC_an.py (agent GC): text only. For each (a, s) group: longest common suffix (tokens) of W_{a+1} over all left contexts,
# relative to the 'real' context; prints s - lcs (the loss), nz agreement, failures.
import sys
meta = [l.split() for l in open(sys.argv[2])]
outs = []
for l in open(sys.argv[1]):
    h, _, w = l.partition('|'); p = h.split()
    outs.append((p[2][3:], h.split('curk=')[1].split(']')[0].strip(), w.split()))
def lcs(x, y):
    n = 0
    while n < len(x) and n < len(y) and x[-1-n] == y[-1-n]: n += 1
    return n
grp = {}
for (a, s, nm), o in zip(meta, outs): grp.setdefault((int(a), int(s)), []).append((nm, o))
for (a, s), L in sorted(grp.items()):
    ref = [o for nm, o in L if nm == 'real'][0]
    worst = None; bad = []
    for nm, (nz, ck, w) in L:
        if not w: bad.append('%s:FAIL(curk %s)' % (nm, ck)); continue
        c = lcs(w, ref[2]); d = s - c
        if nz != ref[0]: bad.append('%s:nz%s' % (nm, nz))
        if worst is None or d > worst[0]: worst = (d, nm)
        if d > 1: bad.append('%s:loss%d' % (nm, d))
    print('a=%d s=%d ref nz=%s curk=%s ntok=%d  worst loss=%s  %s' % (a, s, ref[0], ref[1], len(ref[2]), worst, ' '.join(bad)))
if len(sys.argv) > 3:
    # detail: widths-only lcs and the first 16 differing tokens from the right
    for (a, s), L in sorted(grp.items()):
        ref = [o for nm, o in L if nm == 'real'][0][2]
        for nm, (nz, ck, w) in L:
            if not w: continue
            c = lcs(w, ref); cw = lcs([t[:-1] for t in w], [t[:-1] for t in ref])
            print(' a=%d s=%d %-12s nz=%s loss=%d widthloss=%d  out[%d..%d]: %s | ref: %s' % (a, s, nm, nz, s-c, s-cw, c, c+7,
                  ' '.join(w[-c-8:len(w)-c][::-1]), ' '.join(ref[-c-8:len(ref)-c][::-1])))
