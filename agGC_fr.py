# agGC_fr.py (agent GC): text only. Tests on the outputs of agGC_lc.sh: for each group (same sigma), over the last s-1 output
# tokens: (1) widths equal to the reference; (2) states of tokens whose LEFT neighbour has width >= 6 ("shielded") equal to the ref;
# (3) states of the other tokens (free) may differ. Prints counts.
import sys
meta = [l.split() for l in open(sys.argv[2])]
outs = []
for l in open(sys.argv[1]):
    h, _, w = l.partition('|'); outs.append((h.split()[2][3:], w.split()))
grp = {}
for (a, s, nm), o in zip(meta, outs): grp.setdefault((int(a), int(s)), []).append((nm, o))
tot = dict(wbad=0, sh=0, shbad=0, fr=0, frbad=0)
for (a, s), L in sorted(grp.items()):
    ref = [o for nm, o in L if nm == 'real'][0][1]
    for nm, (nz, w) in L:
        if not w or nm == 'real': continue
        R = s - 1 if len(sys.argv) < 4 else int(sys.argv[3])
        for p in range(0, R):            # position from the right
            t, r = w[-1-p], ref[-1-p]
            if t[:-1] != r[:-1]: tot['wbad'] += 1; print('WIDTH', a, s, nm, p, t, r); continue
            left = ref[-2-p]
            if int(left[:-1]) >= 6 and w[-2-p][:-1] == left[:-1]:
                tot['sh'] += 1
                if t != r: tot['shbad'] += 1; print('SHIELD', a, s, nm, p, t, r, 'left', left, w[-2-p])
            else:
                tot['fr'] += 1; tot['frbad'] += (t != r)
print(tot)
