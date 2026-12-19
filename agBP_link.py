#!/usr/bin/env python3
"""agBP_link.py (2026-12-20, agent BP): reads the output of agBP_rctrace (TRACE_ALL=1) and, for every whole-life rule
NLIFE* (or a given name prefix), lists every machine step at or next to c+5 that can occur during the life, as alternatives
over the BASE / INDSTEP cases of the induction rules met on the way.  No machine stepping here: it only composes the
traced STEP lines of rule_check.

Rules used (from rule_check.c, see AGBI and AGBP):
 - an APPLY of a rule whose P.L has no $ keeps the head >= the start of its P.L window, so an APPLY whose window starts at
   >= c+6 (all values of the variables) cannot visit c+5 and is skipped;
 - every other APPLY is opened (its own trace, shifted by its window start), BASE and INDSTEP both kept as alternatives;
 - a self-APPLY or an APPLY / STEP whose position is symbolic with constant part <= 6 is reported as a PROBLEM.
Positions are relative to c (the pair cell; life rule frame: c = cell 1, since P.L = '1' is c-1).
usage: agBP_link.py TRACEFILE [PREFIX]
"""
import sys, itertools

def pe(s): return tuple(int(x) for x in s.split(','))
def sub(a, b): return tuple(x - y for x, y in zip(a, b))

def parse(fn):
    R = {}; cur = None; part = None
    for line in open(fn):
        t = line.split()
        if not t: continue
        if t[0] == 'TR':
            cur = {'kind': t[2], 'parts': [[]]}; R[t[1]] = cur; part = cur['parts'][0]
        elif t[0] == 'TBASE': part = cur['parts'][0]
        elif t[0] == 'TINDSTEP': cur['parts'].append([]); part = cur['parts'][1]
        elif t[0] == 'TEND': cur = None
        elif t[0] == 'TS':
            kv = dict(x.split('=', 1) for x in t[3:] if '=' in x)
            part.append(('S', t[1][0], int(t[1][1]), t[2], pe(t[3].split('=')[1]), t[5], kv.get('W', ''), int(kv['B'])))
        elif t[0] == 'TA':
            kv = dict(x.split('=', 1) for x in t[2:])
            part.append(('A', t[1], pe(kv['H']), pe(kv['PL']), int(kv['PLB'])))
    return R

PROB = []
def flatten(R, name, off, path, depth=0):
    """list of alternative event lists; events: (st, rd, dir, pos_before(int), nst, W, B, path)"""
    if depth > 60: PROB.append(('DEPTH', path)); return [[]]
    rule = R[name]; alts_all = []
    for pi, part in enumerate(rule['parts']):
        alts = [[]]
        for ev in part:
            if ev[0] == 'S':
                _, st, rd, d, L, nst, W, B = ev
                if B: PROB.append(('LDOLLAR', path + [name]))
                if any(L[:3]):
                    if off + L[3] <= 6:
                        pr = ('SYMSTEP', '/'.join(path + [name]), L, off); alts = [a + [('P', pr)] for a in alts]
                    continue          # position >= c+7: irrelevant
                pos = off + L[3]
                if pos >= 7: continue
                e = (st, rd, d, pos, nst, W, B, '/'.join(path + [name + ('.B' if pi == 0 and len(rule['parts']) == 2 else '.I' if pi == 1 else '')]))
                alts = [a + [e] for a in alts]
            else:
                _, rn, H, PL, PLB = ev
                ws = sub(H, PL)
                if PLB: PROB.append(('PLDOLLAR', path + [name], rn)); continue
                if any(x < 0 for x in ws[:3]): PROB.append(('NEGWS', path + [name], rn, ws)); continue
                if off + ws[3] >= 6: continue          # window starts at >= c+6
                if any(ws[:3]) or rn == name:
                    pr = ('SYMWS' if any(ws[:3]) else 'SELFLOW', '/'.join(path + [name]), rn, ws, off); alts = [a + [('P', pr)] for a in alts]; continue
                sub_alts = flatten(R, rn, off + ws[3], path + [name], depth + 1)
                alts = [a + b for a in alts for b in sub_alts]
        alts_all += alts
    return alts_all

def analyse(seq):
    """departures from c+5 before / after the first arrival at c, with returns"""
    out = []; first_c = None; i = 0; probs = []
    for k, e in enumerate(seq):
        if e[0] == 'P':
            probs.append((e[1], first_c is not None)); continue
        st, rd, d, pos, nst, W, B, p = e
        after = pos + (1 if d == 'R' else -1)
        if first_c is None and after == 0 and k > 0: first_c = k
    for k, e in enumerate(seq):
        if e[0] == 'P': continue
        st, rd, d, pos, nst, W, B, p = e
        if pos == 5 and d == 'R':
            # W is L after the step, far end first, starting at the frame start; c+5 is its last cell
            win = W[-5:-1] if len(W) >= 5 and 'V' not in W[-5:] else '????'
            ret = None
            for e2 in seq[k + 1:]:
                if e2[0] == 'P': ret = 'UNSURE'; break
                if e2[3] == 6 and e2[2] == 'L': ret = e2[4]; break
                if e2[3] <= 5: ret = 'NORET'; break
            out.append(('%s%d:%s>%s' % (st, rd, win, ret)) + ('*' if first_c is not None and k > first_c else ''))
    return out, first_c, probs

if __name__ == '__main__':
    R = parse(sys.argv[1]); pre = sys.argv[2] if len(sys.argv) > 2 else 'NLIFE'
    allbad = 0
    for name in R:
        if not name.startswith(pre): continue
        PROB.clear()
        alts = flatten(R, name, -1, [])
        sigs = {}; postp = set()
        for a in alts:
            ev, fc, probs = analyse(a)
            for pr, post in probs:
                if post: postp.add(pr[0] + ' ' + pr[1])
                else: allbad += 1; print('PROBLEM-IN-LIFE', name, pr)
            rs = [x for x in a if x[0] != 'P']
            fc = rs.index(a[fc]) if fc is not None else None; a = rs
            fcs = a[fc][4] + '@' + a[fc][7] if fc is not None else 'NONE'
            sig = ','.join(ev)
            sigs.setdefault(sig, []).append(fcs)
            # end: last step must arrive at c-1
            last = a[-1] if a else None
            end = 'END(c-1,%s)' % last[4] if last and last[3] + (1 if last[2] == 'R' else -1) == -1 else 'END?'
            sigs[sig].append(end)
            for x in ev:
                if x.endswith('*'): continue
                body = x.split(':')[1]
                win, ret = body.split('>')
                if x.startswith('E0') and win in ('0000', '0100') and ret != 'A': allbad += 1; print('BAD', name, x)
                if win == '????': allbad += 1; print('UNKNOWN WINDOW', name, x)
        print('LIFE %s alts=%d problems=%d post-life-symbolic=%s' % (name, len(alts), len(PROB), sorted(postp)))
        for p in PROB: print('  PROBLEM', p)
        for s, f in sigs.items(): print('   ', s, '| firstc/end:', sorted(set(f)))
    print('TOTAL BAD', allbad)
