"""agCS_tpl.py (agent CS, 2026-12-20): agCO_tpl.py plus mode cs/csstop: the nest is kept as P^m WJ^n (carry blocks stay P,
nearer the head; older B-mode remainders with junctions J merge into WJ by rule_check's subset inclusion, 0196a50).
Original docstring of agCO_tpl.py / agCN_tpl.py follows.
agCN_tpl.py (agent CN, 2026-12-20): writes the TEMPLATE file for agCN_gen.c, machine c = 1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---.
Text only: no machine steps here (agCN_gen.c does the symbolic stepping; rule_check.c checks the result).

  python3 agCN_tpl.py stage1 OUT.tpl   record cycle + first-kind overflows; phase 2 entry (P2C) is a STOP template (frontier)
  python3 agCN_tpl.py stage2 OUT.tpl   + phase 2 (conversion, bounce carry, turn, restore); the wrap entries are left as frontier (STOPWRAP)
  python3 agCN_tpl.py full   OUT.tpl   no stop (the wrap is explored; it does not close, see AGCN_2026-12-20.md)

Design.  The counter lives in a DFA context on the LEFT (states 14..17: digit strings x11, leftmost digit 1, then blank), so the
counter needs no variable.  The right side ends in a DFA context too: state 1 = blank; states 2..13, 18 = the old tail during phase 2
(101010 (100010)+ then blank, read away from the head).  Variables: m = tail exponent (record cycle) or passed block (phase 2),
p = passed block (record cycle) or unconverted old-counter block (phase 2).
"""
import sys
DFA = """DFA 19
0 0 0
1 1 0
0 0 3
0 4 0
0 0 5
0 6 0
0 0 7
0 18 0
1 1 9
0 10 0
0 11 0
0 12 0
0 0 13
0 8 0
0 0 15
0 0 16
0 14 17
1 1 15
0 0 9"""
Z = '(100010|101010)'      # L-phase zero units (record carry passes these)
P = '(001010|101010)'      # phase-2 passed pairs
WJ = '(001010|0010110|101010)'   # agent CO: passed pairs plus the wrap junction word J = 0010110 (nested B-mode remainders merge here)
REST = '101010 100010^m+1 @1'
mode, out = sys.argv[1], sys.argv[2]
t = ['SPEC 1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---'] + DFA.split('\n')
if mode in ('co', 'costop', 'cs', 'csstop'): t.append('WIDEN 1')   # agent CO: agCO_gen widening on
def T(n, f, stop=False): t.extend(['X ' + n if stop else 'T ' + n, 'F ' + f])
# record forms (head in D on the blank right of the tape): context . b1b0 . tail . 1
T('R01', 'D @14 011111 111011^m 1 | @1')
T('R10', 'D @14 111011 011 111011^m 1 | @1')
T('R11', 'D @14 111111 111011^m+1 1 | @1')
T('R00', 'D @14 011011 011 111011^m 1 | @1')
# carry (left sweep) through the counter, two digit phases, and the right sweep
T('LSa', 'E @17 | 10 %s^p %s' % (Z, REST))
T('LSb0', 'D @14 | 00010 %s^p %s' % (Z, REST))
T('LSb1', 'D @17 | 01010 %s^p %s' % (Z, REST))
T('RS', 'B @14 01 | %s^p %s' % (Z, REST))
if mode == 'stage1':
    T('P2C', 'C @14 011 | %s^p @2' % Z, stop=True)
else:
    def p2(ctxs, xs, junc=True):
        for ctx, tag in ctxs:
            if junc:
                if tag != '8': T('P2C' + tag, 'C @14 011 | %s' % ctx)
                T('P2E' + tag, 'E @14 011 | %s' % ctx)
            for x, xt in xs:
                T('P2D%s%s' % (xt, tag), 'D @14 | 0 %s %s' % (x[1:], ctx))
                T('P2Dz%s%s' % (xt, tag), 'D @14 | 0 001010 %s^m %s %s' % (P, x[1:], ctx))
                T('P2Do%s%s' % (xt, tag), 'D @17 | 0 101010 %s^m %s %s' % (P, x[1:], ctx))
                T('P2E%s%s' % (xt, tag), 'E @17 | 1010 %s^m %s %s' % (P, x[1:], ctx))
                T('P2A%s%s' % (xt, tag), 'A @14 1 | %s^m %s %s' % (P, x[1:], ctx))
                T('P2B%s%s' % (xt, tag), 'B @14 01 | %s^m %s %s' % (P, x[1:], ctx))
                if mode in ('cs', 'csstop'):   # agent CS: P^m (fresh carry block) then WJ^n (older nest)
                    for pre, rest in (('Q', '%s^m %s^n' % (P, WJ)),):
                        T(pre + 'Dz%s%s' % (xt, tag), 'D @14 | 0 001010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'Do%s%s' % (xt, tag), 'D @17 | 0 101010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'E%s%s' % (xt, tag), 'E @17 | 1010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'A%s%s' % (xt, tag), 'A @14 1 | %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'B%s%s' % (xt, tag), 'B @14 01 | %s %s %s' % (rest, x[1:], ctx))
                    T('QW' + 'B%s%s' % (xt, tag), 'B @14 01 | %s^n %s %s' % (WJ, x[1:], ctx))
                if mode in ('co', 'costop'):   # agent CO: carries started in B mode, W^n = merged nest, P^m = first B-mode remainder
                    for pre, rest in (('N', '%s^n %s^m' % (WJ, P)), ('M', '%s^n' % WJ)):
                        T(pre + 'Dz%s%s' % (xt, tag), 'D @14 | 0 001010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'Do%s%s' % (xt, tag), 'D @17 | 0 101010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'E%s%s' % (xt, tag), 'E @17 | 1010 %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'A%s%s' % (xt, tag), 'A @14 1 | %s %s %s' % (rest, x[1:], ctx))
                        T(pre + 'B%s%s' % (xt, tag), 'B @14 01 | %s %s %s' % (rest, x[1:], ctx))
    p2([('%s^p @2' % Z, ''), ('@18', '18'), ('@8', '8')], [('000100010', 'a'), ('000101010', 'b'), ('000101', 'c')])
    p2([('@3', 'w3'), ('@9', 'w9')], [('0001', 'f')], junc=False)
    if len(sys.argv) > 3:   # agent CO: extra remnant families, lines "x ctxtag" (ctxtag: z = Z^p @2, or a DFA state such as 3)
        CT = {'z': '%s^p @2' % Z}
        for i, ln in enumerate(open(sys.argv[3]).read().split('\n')):
            if not ln.strip() or ln.startswith('#'): continue
            if ln.startswith('T '):   # a raw template: "T name form" (Z and P expand)
                _, nm, fm = ln.split(None, 2); T(nm, fm.replace('Z', Z).replace('PP', P).replace('WW', WJ)); continue
            x, ct = ln.split()
            ctx = CT.get(ct, '@' + ct)
            p2([(ctx, 'x%d' % i)], [(x, '')], junc=False)
    if mode in ('stage2', 'costop', 'csstop'): t.append('STOPWRAP')
t.append('INIT R01 START 2461 AT m=2')
open(out, 'w').write('\n'.join(t) + '\n')
