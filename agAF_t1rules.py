#!/usr/bin/env python3
"""agAF_t1rules.py (agent AF, 2026-12-19): writes rule_check certificates (RULES only, no CYCLE) that tie every rule
of the T1 system (REDUCED_TARGETS_2026-12-19.md 2.1, AGAC_2026-12-19.md 2) to the real machines #1 and #2.
No machine is run here: this only prints text. #2 is the mirror image of #1 with states A->B, B->C, C->D, D->A
(checked by hand in AGAF_2026-12-19.md 1), so its file is the mechanical mirror of #1's.
  python3 agAF_t1rules.py      -> writes agAF_t1_m1.rule and agAF_t1_m2.rule
Encoding (AB): left digit z <-> 0^z 1 (head outward), right entry c <-> (10)^c 1. CR = state C on the first cell of the
right word, DL = state D on the first cell of the left word.  A form is (state, Lbnd, Ltoks far-first, head cell, Rtoks
after the head, Rbnd).  The head cell is always written as a literal cell so that the mirror is exact."""
import re
M1 = "1RB0LC_1RC0RC_1LD0RB_1LA0LE_1LD1LF_1LD---"
M2 = "1RB0RE_1LC0RD_1LD0LD_1RA0LC_1RA1RF_1RA---"
RELAB = {'A': 'B', 'B': 'C', 'C': 'D', 'D': 'A', 'E': 'E', 'F': 'F'}

def F(st, L, h, R, lb=False, rb=False):
    return (st, lb, L.split(), h, R.split(), rb)

# (name, kind, P, Q, proof lines, comment)
RULES = [
 ("BW", "INDUCTION n", F('B', '0', '1', '01^n'), F('B', '10^n 0', '1', ''),
  ["BASE", "INDSTEP", "STEP 6", "APPLY BW", "END"], "B walks right over (10)^n before the 1 that ends a right entry, writing (10)^n 0"),
 ("INIT", "DIRECT", F('A', '', '0', '', True, True), F('C', '1 1', '0', '', True, True),
  ["STEP 2", "END"], "blank tape -> CR([0,0], [])"),
 ("C1a", "DIRECT", F('C', '0', '0', '', False, True), F('D', '', '0', '1', False, True), ["STEP 1", "END"], "CR(L,[]) -> DL(L,[0]), L's first cell 0"),
 ("C1b", "DIRECT", F('C', '1', '0', '', False, True), F('D', '', '1', '1', False, True), ["STEP 1", "END"], "CR(L,[]) -> DL(L,[0]), L's first cell 1"),
 ("C2a", "DIRECT", F('C', '0', '1', '', False, True), F('D', '', '0', '101', False, True), ["STEP 5", "END"], "CR(L,[0]) -> DL(L,[1])"),
 ("C2b", "DIRECT", F('C', '1', '1', '', False, True), F('D', '', '1', '101', False, True), ["STEP 5", "END"], "CR(L,[0]) -> DL(L,[1])"),
 ("C3a", "DIRECT", F('C', '', '1', '1 01^n 1'), F('C', '10^n 0 0', '1', ''),
  ["STEP 1", "APPLY BW", "STEP 1", "END"], "CR(L, 0::n::R) -> CR(up up (1^n L), R), R nonempty"),
 ("C3b", "DIRECT", F('C', '', '1', '1 01^n', False, True), F('C', '10^n 0 0', '0', '', False, True),
  ["STEP 1", "APPLY BW", "STEP 1", "END"], "CR(L, [0,n]) -> CR(up up (1^n L), [])"),
 ("C4", "DIRECT", F('C', '', '1', '0 1'), F('C', '0 1', '1', ''), ["STEP 2", "END"], "CR(L, (d+1)::R) -> CR(0::up L, d::R)"),
 ("D0", "DIRECT", F('D', '', '0', '1', True, False), F('C', '1 0', '1', '', True, False), ["STEP 3", "END"],
  "DL([], R) -> CR([1], R) (R nonempty: its first cell is 1)"),
 ("D1", "DIRECT", F('D', '0', '0', '1'), F('C', '1 0', '1', ''), ["STEP 3", "END"],
  "DL((z+2)::L, R) -> CR(1::z::L, R) (R nonempty)"),
 ("D2a", "DIRECT", F('D', '', '1', '', True, False), F('D', '', '0', '1 0', True, False), ["STEP 2", "END"], "DL([0], R) -> DL([], R+)"),
 ("D2b", "DIRECT", F('D', '1', '1', '', True, False), F('D', '', '0', '1 1 0', True, False), ["STEP 3", "END"], "DL([0,0], R) -> DL([], 0::R+)"),
 ("D2c0", "DIRECT", F('D', '0 0 1', '1', ''), F('D', '', '0', '1 1 0'), ["STEP 3", "END"], "DL(0::0::(z+1)::L, R) -> DL(z::L, 0::R+), z>=1"),
 ("D2c1", "DIRECT", F('D', '1 0 1', '1', ''), F('D', '', '1', '1 1 0'), ["STEP 3", "END"], "same, z=0"),
 ("D2d0", "DIRECT", F('D', '0 0', '1', ''), F('D', '', '0', '1 0'), ["STEP 2", "END"], "DL(0::(z+1)::L, R) -> DL(z::L, R+), z>=1"),
 ("D2d1", "DIRECT", F('D', '1 0', '1', ''), F('D', '', '1', '1 0'), ["STEP 2", "END"], "same, z=0"),
 ("D3a", "DIRECT", F('D', '1', '0', '', True, False), F('D', '', '0', '1 0 1', True, False), ["STEP 3", "END"], "DL([1], R) -> DL([], 1::R)"),
 ("D3b0", "DIRECT", F('D', '0 0 1', '0', ''), F('D', '', '0', '1 0 1'), ["STEP 3", "END"], "DL(1::(z+1)::L, R) -> DL(z::L, 1::R), z>=1"),
 ("D3b1", "DIRECT", F('D', '1 0 1', '0', ''), F('D', '', '1', '1 0 1'), ["STEP 3", "END"], "same, z=0"),
 ("D4a", "DIRECT", F('D', '1 1', '0', '1 01^n 1'), F('C', '0 1 10^n 0 0', '1', ''),
  ["STEP 5", "APPLY BW", "STEP 1", "END"], "DL(1::0::L, n::R) -> CR(up up (1^n (0::up L)), R), R nonempty after"),
 ("D4b", "DIRECT", F('D', '1 1', '0', '1 01^n', False, True), F('C', '0 1 10^n 0 0', '0', '', False, True),
  ["STEP 5", "APPLY BW", "STEP 1", "END"], "DL(1::0::L, [n]) -> CR(up up (1^n (0::up L)), [])"),
 ("D4e", "DIRECT", F('D', '1 1', '0', '', False, True), F('D', '0', '1', '1 0 1', False, True), ["STEP 9", "END"],
  "DL(1::0::L, []) -> DL(0::up L, [1]) (never used: Lemma A)"),
]

def rev_tok(t):
    m = re.fullmatch(r'([01]+)(\^.*)?', t)
    return m.group(1)[::-1] + (m.group(2) or '')

def mirror(f):
    st, lb, L, h, R, rb = f
    return (RELAB[st], rb, [rev_tok(t) for t in reversed(R)], h, [rev_tok(t) for t in reversed(L)], lb)

def fmt(tag, f):
    st, lb, L, h, R, rb = f
    return f"{tag} {st} {'$ ' if lb else ''}{' '.join(L)}{' ' if L else ''}| {h}{' ' if R else ''}{' '.join(R)}{' $' if rb else ''}"

def write(fn, spec, mir, head):
    out = [head, f"SPEC {spec}"]
    for name, kind, P, Q, proof, com in RULES:
        if mir:
            P, Q = mirror(P), mirror(Q)
        if mir and name == "INIT":
            continue
        out.append(f"# {name}: {com}")
        out.append(f"RULE {name} {kind}")
        out.append(fmt('P', P)); out.append(fmt('Q', Q))
        out += proof
    if mir:   # #2 starts in its state A = #1's state D; blank -> mirrored CR([1],[]) after 3 steps
        out.append("# INIT2: blank tape -> (mirrored) CR([1],[]): state D on a blank cell, 0 1 to its right")
        out += ["RULE INIT2 DIRECT", "P A $ | 0 $", "Q D $ | 0 0 1 $", "STEP 3", "END"]
    open(fn, 'w').write('\n'.join(out) + '\n')

write("agAF_t1_m1.rule", M1, False, "# agAF_t1_m1.rule (agent AF, 2026-12-19, generated by agAF_t1rules.py): every T1 rule on machine #1")
write("agAF_t1_m2.rule", M2, True, "# agAF_t1_m2.rule (agent AF, 2026-12-19, generated by agAF_t1rules.py): mirror of agAF_t1_m1.rule, states A->B B->C C->D D->A, on machine #2")
