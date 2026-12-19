"""agBN_link.py TRACEFILE PAIRNAMES (agent BN): reads agBN_rctrace output and checks AGBI's link conditions.
PAIR rules (CONT: P.L = 6 cells, head at c+6; life_1: P.L empty, head at c): every right move from c+5 before the first
arrival at c is followed at once by an APPLY at c+6 of a rule with an EMPTY left window (PL=0, no $), and the next step is a
left move from c+6 (the return); its state is computed from the table.  Other APPLYs before the arrival must have their window
right of c+5 (pre - PL >= 6) or be the zero-step KROT* rules.  Y'/LIFE rules: every APPLY is at c+6 with PL=0 (inner level),
at c+6 with PL=6 (a CONT at c: must be a PAIR rule), or at c (pre = 0 / 1 for lives) with PL=0 (same level); STEP moves only right
from c..c+5 (Y') or the final step from c (LIFE).  Prints per rule: verdict and the c+5 events."""
import sys, collections
NX = {('A',0):'B',('A',1):'C',('B',0):'A',('B',1):'D',('C',0):'B',('C',1):'F',('D',0):'A',('D',1):'E',('E',0):'D',('E',1):'A',('F',0):'D'}
pairs = set(sys.argv[2].split(','))
rules = collections.OrderedDict(); cur = None
for ln in open(sys.argv[1]):
    f = ln.split()
    if not f: continue
    if f[0] == 'TR': cur = f[1]; rules[cur] = []
    elif cur and f[0] in ('TS', 'TA', 'TINDSTEP'): rules[cur].append(f)
def kv(f): return dict(x.split('=', 1) for x in f if '=' in x)
res = {}
for nm, L in rules.items():
    probs = []; ev = []
    if nm in pairs:
        arrived = False; first = True; i = 0
        while i < len(L):
            f = L[i]
            if f[0] == 'TINDSTEP': i += 1; continue
            d = kv(f)
            if f[0] == 'TS':
                pre, ex = int(d['pre']), d['exact'] == '1'
                if not first and ex and pre == 0: arrived = True
                first = False
                if not arrived and not ex: probs.append('inexact position before the arrival')
                if not arrived and ex and pre == 5 and f[3] == 'R':
                    st, rd = f[2][0], int(f[2][1]); w = d['L8'][1:5]
                    nxt = L[i + 1] if i + 1 < len(L) else None
                    if not nxt or nxt[0] != 'TA' or kv(nxt)['pre'] != '6' or kv(nxt)['PL'] != '0' or kv(nxt)['PLbnd'] != '0':
                        # inline excursion: allowed only if it returns at once (next step is a left move from c+6)
                        if nxt and nxt[0] == 'TS' and kv(nxt)['pre'] == '6' and nxt[3] == 'L':
                            ev.append('%s%d:%s>%s' % (st, rd, w, NX[(nxt[2][0], int(nxt[2][1]))])); i += 1; continue
                        probs.append('departure at step %s not wrapped' % f[1]); i += 1; continue
                    ret = L[i + 2] if i + 2 < len(L) else None
                    if not ret or ret[0] != 'TS' or kv(ret)['pre'] != '6' or ret[3] != 'L':
                        probs.append('no return step after %s' % nxt[1]); i += 2; continue
                    ev.append('%s%d:%s>%s' % (st, rd, w, NX[(ret[2][0], int(ret[2][1]))])); i += 2; continue
            else:
                pre, pl = int(d['pre']), int(d['PL'])
                if not arrived and not f[1].startswith('KROT') and (d['exact'] != '1' or pl < 0 or pre - pl < 6):
                    probs.append('APPLY %s window may reach c+5 (pre=%d PL=%d)' % (f[1], pre, pl))
            i += 1
        bad = [e for e in ev if e[:2] == 'E0' and e[3:7] in ('0000', '0100') and e[-1] not in 'ACF']
        res[nm] = ('OK' if not probs and not bad else 'PROBLEM', probs + bad, ev)
    else:
        life = nm.startswith('NLIFE') or nm.startswith('KLIFE')
        c0 = 1 if life else 0
        for f in L:
            if f[0] == 'TINDSTEP': continue
            d = kv(f)
            if f[0] == 'TS':
                pre = int(d['pre'])
                if d['exact'] != '1': probs.append('inexact step')
                elif life and not (pre == c0 and f[3] == 'L'): probs.append('life step at %d' % pre)
                elif not life and not (c0 <= pre <= c0 + 5 and f[3] == 'R'): probs.append('step at %d %s' % (pre, f[3]))
                if not life and pre == 5 and f[3] == 'R': ev.append('%s:dep' % f[2])
            else:
                pre, pl = int(d['pre']), int(d['PL'])
                if pre == c0 + 6 and pl == 0: ev.append('inner:' + f[1])
                elif pre == c0 + 6 and pl == 6:
                    ev.append('CONT:' + f[1])
                    if f[1] not in pairs: probs.append('CONT %s not a checked PAIR rule' % f[1])
                elif pre == c0 and pl == 0: ev.append('same:' + f[1])
                else: probs.append('APPLY %s at pre=%d PL=%d' % (f[1], pre, pl))
        res[nm] = ('OK' if not probs else 'PROBLEM', probs, ev)
for nm, (v, p, e) in res.items(): print(v, nm, ';'.join(p), '|', ','.join(e))
