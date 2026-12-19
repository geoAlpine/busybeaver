# PROOF1_STATUS 2026-12-20: machine #1 `1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---`. The non-halting argument as one dependency graph, its open leaves, and a judgement on the leaf (T)

Agent BM. This file consolidates AGAX §1, AGAY, AGAZ, AGBA, AGBC, AGBE, AGBG, AGBI, AGBH, AGBJ, AGBL and AGBK. **Labels are taken from the coordinator
sections (取りまとめ役の確認) at the end of each of those files.** Where the coordinator said nothing about an item, the label is the
agent's own and the row says so. Part 2 (§5–§7) is my own work on the leaf (T).

- rule_check.c and cert_check.c are unchanged. I re-ran `./_build/rule_check agBK_rules.rule` → `RULES OK … 279`.
- New tool: `agBM_pi.c` (C, own simulator written from the table; binary in `_build/`). Python only generated HOME lists and
  tabulated C output. Runs used `nice -n 19` and at most 2 cores. Outputs are in `/tmp/claude-1000/s/446330069410/scratchpad/bm/`.

Rules: A0 1RB, A1 0LC, B0 1LA, B1 0RD, C0 1LB, C1 1LF, D0 0LA, D1 0RE, E0 1RD, E1 0RA, F0 1LD, F1 halt.

Terms (as in the source files):
- Lt = the cells left of the head. A **pair** is `11` in Lt at cells c−1, c. "Cell j" means c+j.
- **Z-event**: B or D reads 0 with T[h−3] = T[h−2] = 1. **P1, P3**: AGAY §2.
- A **birth** (Lemma C type (ii)) is A0 at c with T[c−1] = 1 and T[c+1..c+3] = `110`. w = T[c+4..].
  w = (110)^m S_eff with m maximal, n = m+1.
- **Life** of a pair: from the birth until the head first reaches c (AGBA; AGBI Issue 1).
- An **excursion point** is a right move from c+5. **P7** / **P9** = E0 at c+5 with c+1..c+4 = `0000` / `0100`.
- **(H_E0)**: in every life, the excursions started at P7 and P9 do not return to c+5 in B or D.
- Tokens (AGAD greedy): C(y) = (011)^y 0111, C(−1) = `1`, H(x) = (011)^x 0, E1(x) = (011)^x 01 then blank, E0(x) = (011)^x then blank.
- **(Π) birth** (AGBJ): n odd and S_eff starts `10`. Then R = H(n−2) C(−1) Z (n ≥ 3) or w = C(−1) Z (n = 1); **Z** is the token word after that `1`.
- **M2 birth**: n even and S_eff starts `111` (R starts with C(even ≥ 0)).

---

## §1 The graph

Arrows point from a node to what it needs. "coord." = the coordinator section of the file named.

```
                         NON-HALTING of #1 from the blank tape
                                        |
                       N7  first-event reduction:  (H_E0) on the blank run  ==>  no halt
                         /          |             \                    \
                 N1 halt=>Z    N2 Lemmas F,E,N,T   N4 Lemma C         N6 Lemma L'  (needs N5 abstraction)
                                        |
                       (H_E0) at every type-(ii) birth on the blank run
                                        |
          +-----------------------------+-------------------------------+
          |                             |                               |
   non-(Pi), non-M2 births        M2 births                         (Pi) births
   N10 shape classification       LEAF O2 [OPEN]                  N12 covered Z families (rules + link)
   N11 rule families + N13 link                                      |
                                                                LEAF O1 = (T) [OPEN]
                                                                "at every (Pi) birth on the blank run,
                                                                 Z lies in a covered (or proved-safe) family"
                                                                     |
                                                     route of AGBL: N15 (A, C) + N16 (B, B', D) + N17 (W)
                                                                    + O1a (U1) + O1b (W at nests) + O1c (a1: no H H)
                                                                    + O1d (all-even HOME/G records on the blank orbit)
                                                                    + O1e (T1) for whatever Z (U1)+(W) allow
```

Type (i) births (D0@c+1 before the A0) are popped two steps later with no excursion (Lemma C (i)), so they need nothing.

### 1.1 The nodes

| Id | Statement (exact) | Label (source of the label) | Backed by | Depends on |
|---|---|---|---|---|
| N0 | The blank tape reaches HOME(6,[2],0) = `1 (001)^6 01 (001)^2 0001 0 D\|` at t = 346 | [PROVEN] (finite run; coord. AGAR) | agAR_first, coordinator's own simulator | table |
| N1 | **halt ⇒ Z-event.** The machine halts iff some step has B or D reading 0 with `111` at h−3..h−1. In particular every halt is preceded by a Z-event | [PROVEN] (coord. AGAX) | AGAX §1, case check of the 12 rules | table |
| N2 | **Lemma F**: right moves write the complement of what they read, so Lt is a stack (push ¬read / pop). **Lemma E**: E always has T[h−1] = 0. **Lemma N**: one run of right moves never pushes `11`. **Lemma T**: a new `11` in Lt needs A0 with T[h−1] = 1 entered from B0/D0 at h+1; a new `111` in Lt needs such an A0 right after a Z-event | [PROVEN] (coord. AGAY) | AGAY §2 | table |
| N3 | **Lemma Z, Theorem R**: a first Z-event needs an earlier P1 or P3 | [PROVEN] (coord. AGAY; Lemma Z re-run by the coordinator) | agAY_zpre | N2. **Not used by the current chain** (AGAZ §2 does without it) |
| N4 | **Lemma C**: if A0 at c has T[c−1] = 1, either (i) it came from D0@c+1 and the next steps are B0@c+1, A1@c (pair popped), or (ii) the three steps before were A1@c+3, C0@c+2, B0@c+1 and the next three are B1@c+1, D1@c+2, E0@c+3, leaving Lt ending in `11001`, head at c+4 in D | [PROVEN] (coord. AGAZ) | AGAZ §1 | table |
| N5 | **Abstraction of a life**: during an excursion cells ≤ c+5 are fixed; the return is a left move 6→5 reading what was written at 5; the return state is not E; unknown cells branch soundly; start D@4 with cells 1..5 = `001UU`; danger offsets Z at h = c+2, P3 at c+3, P1 at c+4 with cells 2,3 = `00` | [PROVEN] (AGBA §1.1–1.2, coord. AGBA read the code) | agBA_lifeaut.c, agAZ_lifeaut.c | N2, N4 |
| N6 | **Lemma L′**: in the life automaton, with every return allowed at every excursion point except P7 and P9, where the return must be in {A, C, F}: 82 configurations, 0 Z, 0 P1, 0 P3 (6 halts in the window, each needing an earlier Z-event) | [PROVEN] (finite enumeration; coord. AGBA) | `agBA_lifeaut ALLOWED=ABCDF OVR="E0:00001:ACF;E0:01001:ACF"` | N5 |
| N7 | **First-event reduction**: if (H_E0) holds in every life on the blank run, the machine never halts. (Take the first Z/P1/P3 event; it belongs to one pair; its life starts at a birth (N2, N4); lives on the same cells do not overlap; L′ excludes the event; a halt needs a Z-event, N1) | [PROVEN] (coord. AGBA: 「#1 の非停止は (H_E0) に帰着した」) | AGAZ §2, AGBA §1.3 | N1, N2, N4, N6 |
| N8 | **Predecessors of P7/P9** (agBC_pred): P7 comes only right after an A return from (A0,`0010`) or (E0,`0010`); P9 only after a C return from one of those or an A return from P7. P9 after a C return is safe (A1@6 wrote 0, D0 returns A) | [PROVEN] (coord. AGBC) | agBC_pred.c | N6 |
| N9 | **A life is a function of w alone** (after the Lemma C prelude the head stays ≥ c+1) | [PROVEN] (AGBC §4; the coordinator accepted the constructed counterexamples built on it) | AGBC §4 | N4 |
| N10 | **Shape classification of births.** Every type-(ii) birth is exactly one of: w = `0…`; (Π); M2; or w in one of the rule families of N11. (Case analysis on the left sides P of the life rules, and brute force over all w with ≤ 21 cells: 0 gaps) | [PROVEN] (AGBI table, "Exhaustiveness"; coord. AGBI accepted the link that uses it) | AGBI §1, `agBI_cover.py 21` | — (pure word analysis) |
| N11 | **Whole-life rules (BE, BG).** `agBG_rules.rule`, RULES OK 219: BELIFE00, BELIFESW, BELIFE0, BELIFEHO, BELIFEC, BELIFE1, BELIFEH0, BELIFEH, BGLIFEA0/A, BGLIFEB0/B1/B, BGLIFEM0/M. Each takes the birth `A 1 \| 0 110 w` to the first arrival at c−1, for every value of its parameters | [PROVEN] (checker; coord. AGBE, AGBG re-ran it; self-test 47/47) | agBE_rules.rule, agBG_rules.rule | rule_check soundness |
| N12 | **Whole-life rules (BK).** `agBK_rules.rule`, RULES OK 279: KLIFEA, KLIFEA1 (Z = C(2p) E1(0), every odd n), KLIFEB/B1/B0/B01 (Z = C(2p), blank end), KLIFEN0 / KLIFEN1E (n = 1, Z = blank / E1(0)) | [PROVEN] as rules (checker; coord. AGBK re-ran it) | agBK_rules.rule | rule_check soundness |
| N13 | **Link for BE/BG**: in every class covered by the 15 BE/BG life rules, every P7/P9 return in the life is A, or P7/P9 do not occur | [PROVEN] (coord. AGBI) | AGBI §1–§3 (empty-window excursion rules; rule_check.c step() lines 230–247) | N11 |
| N14 | **Link for BK**: the same for KCP, KCV, KL1A, KL1B, KL1B0 and the literal KLIFEN0 | **[PROVEN?]** (coord. AGBK: the coordinator has not yet traced the new rule lines) | AGBK §2–§3 | N12, AGBI's argument |
| N15 | **AGBL Lemma A (right sweep)**: A over `011` writes `100` and ends in E; E over `011` writes `100` and ends in A. An A-sweep entering C(y) at its first cell passes it iff y is even; for odd y ≥ 1 it stops on the trailing `1` with the c1 start E0, D1, E1; C(−1) after a C(even) gives the c2 start. **AGBL Lemma C (suffix)**: a suffix starting with 0 of a word in C(≥0)* E1(0) is again in C(≥0)* E1(0) | [PROVEN] (coord. AGBL) | AGBL §1.1, §2 | table |
| N16 | **AGBH (L1)**: every birth ends an LW chain of n ≥ 1 blocks started at x = c+3n; w = (110)^(n−1) S with S = T[x+1..] unchanged since the chain started | [PROVEN] (coord. AGBH) | AGBH §1 | N4 |
| N16′ | **AGBH (L2)**: the step before the chain is a1, b, c1, c2 or c3 (a2 impossible); c1 ⇒ n ≥ 2, c2 ⇒ n = 1. **(L3)**: at b/c3 births S starts with 0, so M1–M3 hold | **[PROVEN?]** (coord. AGBH: not yet traced line by line) | AGBH §1–§2 | N16 |
| N16″ | **AGBL B, B′, D**: c1 (Π) birth = A-sweep stopping at C(z), z odd, followed by C(−1); a1 (Π) with Z non-blank needs `000` right of the sweep; and (U1) + (W) ⇒ Z ∈ C(≥0)* E1(0) ∪ {blank} | **[PROVEN?]** (coord. AGBL: rests on L1/L2) | AGBL §1.2, §1.3, §2 | N15, N16, N16′ |
| N17 | **(W)**: if the last D-record before the birth is HOME(a,k,r) or G with every k_i even and k_1 ≥ 2, the first left pass writes the segment region as C(k_1)…C(k_m) C(0)^(r′) E1(0) | **[PROVEN?]** (AGBL's own label; the rules are RULES OK, the junctions are read by hand as in AGAA/AGAD; the coordinator did not comment) | AGY HS/Z0/SW/SZ, AGAA SWL/W0 | AGAA §3 [PROVEN?] |

### 1.2 Which Z the rules cover at (Π) births (N11–N14)

| Z at the (Π) birth | n | Rule | Link label |
|---|---|---|---|
| blank | n ≥ 3 (R = E1(n−2), n−2 odd) | BELIFE1 | [PROVEN] (N13) |
| E1(0) | n ≥ 3 | BELIFEH0 | [PROVEN] |
| C(0)^j E1(0), j ≥ 1 | n = 2k+3: j ≥ k+3 BELIFEH; 1 ≤ j ≤ k+2 BGLIFE* (case B) | BELIFEH, BGLIFE* | [PROVEN] |
| C(2p) E1(0), p ≥ 0 | every odd n (n = 1: KLIFEA1) | KLIFEA, KLIFEA1 | [PROVEN?] (N14) |
| C(2p), blank end | every odd n | KLIFEB, KLIFEB1, KLIFEB0, KLIFEB01 | [PROVEN?] |
| blank, E1(0) | n = 1 | KLIFEN0, KLIFEN1E | [PROVEN?] |
| C(0)^j E1(0), j ≥ 2 | n = 1 | none | not covered |
| anything else | | none | not covered |

Call **COV** the set of (n, Z) in the first three rows (link [PROVEN]) and **COV?** the union of all rows with a rule.

---

## §2 The open leaves

| Leaf | Exact statement | Label | Evidence | Difficulty (my judgement, §7) |
|---|---|---|---|---|
| **O1 = (T)** | At every (Π) birth on the blank run, (n, Z) ∈ COV? (or Z lies in another family whose lives are proved safe) | **[OPEN]** (coord. AGBJ, AGBL, AGBK) | Blank run: every (Π) birth has Z = blank (a1), E1(0), or C(0)^j E1(0) (c1), n ∈ {3, 7}, i.e. (n, Z) ∈ COV. AGBL 2·10¹⁰ steps (67 births); my rerun 3·10¹¹ steps (§5) | Hard: needs a closed invariant (§7) |
| O2 = (M2) | At every M2 birth on the blank run (n even, R = C(even ≥ 0)…), the P7/P9 returns are not B or D. (Or: there are no M2 births on the blank run) | **[OPEN]**. Not listed by the coordinator; it is needed because N10 leaves the M2 class out of the rule families and AGBJ's "only (Π) can be bad" is finite (30 cells past the prefix, n ≤ 10) | 0 M2 births in 10¹¹ steps (AGBE census, AGBH) and in my 3·10¹¹-step rerun; no bad leaf to depth 30 (AGBJ §2.1); off-orbit M2 births all safe (AGBJ §3) | Same nature as O1 (a statement about which R occur at births) |
| O3 = N14 | The BK link | [PROVEN?] | AGBK §3; AGBI's argument | A coordinator check, as for AGBI |
| O4 = N16′, N16″, N17 | AGBH L2/L3; AGBL B, B′, D; (W) | [PROVEN?] | hand arguments | Coordinator checks. They are needed only on the AGBL route to O1, not in the chain N7–N13 itself |

So the chain **N0–N13 is [PROVEN]**, and non-halting of #1 now needs exactly: **O1 for the (Π) births, O2 for the M2 births** (and, if O1 is
proved using the BK families, O3).

What the current chain does **not** need: Theorem R (N3); AGBJ's parity law (only finite anyway); (N1), (N2), (M1), (M3) of AGBC/AGBE
as separate statements (they are absorbed into O1, O2 by N10); I''' (no step of N0–N13 uses it).

### 2.1 Sub-leaves of O1 on the AGBL route

| Sub-leaf | Statement | Label | Note |
|---|---|---|---|
| O1a = (U1) | At a c1/c2 (Π) birth, no cell ≥ x+1 was written after t_LP (the end of the first left pass after the last D-record) | [OPEN] | Holds at all 54 c1 births of the blank run (AGBL). Fails at 1.6–2.8 % of c1 (Π) births from I''' HOMEs |
| O1b | (W) also when the last D-record is a HOME-shaped tape with an inner nest counter | [OPEN] | 4 of 54 blank-run c1 births |
| O1c | At a1 (Π) births on the blank run, Z is blank (no adjacent H H right of the sweep) | [OPEN] | 13/13 on the blank run (AGBL), all of my rerun (§5) |
| O1d | Every HOME and every G on the blank orbit has all k_i even and k_1 ≥ 2 | [OPEN] (AGBL lists it as the input of (W), [OBSERVED]) | This is a **closed-invariant statement about the orbit**; "all even, k_1 ≥ 2" is not closed (AGAA §4, and §6 below) |
| O1e | (T1) for the Z that (U1)+(W) allow: N16″ D gives only Z ∈ C(≥0)* E1(0), which is **larger** than COV? (it contains C(odd) tokens and several C(even) tokens) | [OPEN] (AGBK §4: needs an induction over token words outside rule_check) | On the blank run only C(0)^j E1(0) occurs, so the route really needs the sharper "Z ∈ C(0)* E1(0)" |

---

## §3 How the leaves were reached (history, one line each)

AGAX: halt ⇔ B0/D0 below `111`. AGAY: Lemmas F/E/N/T, Theorem R. AGAZ: Lemma C, the life automaton, reduction to (H_BD). AGBA: L′, reduction to
(H_E0); (H_BD) false from a HOME outside I'''. AGBC: predecessors of P7/P9; (H_E0) is a statement about w at births; bad w exist. AGBE: whole-life
rules, reduction to M1–M4. AGBG: M4 by rules. AGBI: the link [PROVEN]. AGBH: births are LW-chain ends; M1–M3 fail from I''' orbits. AGBJ: only
(Π) births are bad (finite), target (T)+(T1). AGBL: where (Π) births are, reduction of (T) to (U1)+(W); (U1) fragile. AGBK: (Π) lives for
Z = C(2p) E1(0), C(2p), blank, E1(0), the level structure, (T1+) bad family.

---

## §5–§7 Part 2 (the leaf (T))

In progress; added in the next commit.


No machine decided
