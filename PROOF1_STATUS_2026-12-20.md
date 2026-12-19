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
| **O1 = (T)** | At every (Π) birth on the blank run, (n, Z) ∈ COV? (or Z lies in another family whose lives are proved safe) | **[OPEN]** (coord. AGBJ, AGBL, AGBK) | Blank run up to 2·10¹⁰ steps (AGBL, 67 births): every (Π) birth has Z = blank (a1), E1(0) or C(0)^j E1(0) (c1), n ∈ {3, 7}, so (n, Z) ∈ COV. **My rerun to 3.3·10¹¹ steps (§5): 118 births in COV and one not: n = 5, Z = C(2)³ H(1) C(0)¹⁵ E1(0), at about 3·10¹¹ steps. Its life is safe, but no rule covers it** | Hardest leaf: needs the exhausted-transition model and a closed invariant, or the universal statement (U) (§7) |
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
| O1a = (U1) | At a c1/c2 (Π) birth, no cell ≥ x+1 was written after t_LP (the end of the first left pass after the last D-record) | [OPEN] | Holds at all 54 c1 births of the blank run up to 2·10¹⁰ steps (AGBL). Fails at 1.6–2.8 % of c1 (Π) births from I''' HOMEs. **Fails on the blank run at about 3·10¹¹ steps (§5.1)** |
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

## §5 Part 2: the blank orbit, rerun to 3.3·10¹¹ steps [OBSERVED]

`agBM_pi` (my own simulator, from the table) runs the blank orbit as a chain of HOME transitions from HOME(6,[2],0) (N0). At every
birth it classifies w. For (Π) and M2 births it runs the pair life on a copy of the right tape and tokenises Z.
Cross-check: in the first 120 transitions it finds 9 (Π) births (Z blank 2, E1(0) 1, C(0)^j E1(0) 6), the same kinds AGBL lists.

| Run | Transitions | Steps (from t = 346) | (Π) births by class of Z | bad | M2 births |
|---|---|---|---|---|---|
| chain from HOME(6,[2],0) (`PROG=1`, stopped by the time limit) | 1 796 | 3.28·10¹¹ | blank 22, E1(0) 14, C(0)^j E1(0) 82, **other 1** | 0 | 0 |

The exception (§5.1) is the first (Π) birth seen on the blank orbit whose Z is outside every rule-covered family.

### 5.1 A (Π) birth on the blank orbit with Z ∉ COV? [OBSERVED]

- Where: in the transition that starts at HOME(0, k, 49), k = [398, 400, 398, 400, 400, …] (an a = 0 transition, about 2.96·10¹¹
  steps after the blank start), 2.014·10¹⁰ steps into that transition.
- What: **n = 5, Z = C(2)³ H(1) C(0)¹⁵ E1(0)**.
- The life is safe. P7 → A and P9 → A in `agBM_pi`, and independently in BK's simulator (`agBK_life`:
  `ok end=E ev=E1:0010>A,A0:0010>A,E0:0000>A,E0:0100>A,A0:0100>A*`). The neighbouring family C(2)^i H(1) C(0)^j E1(0) with n = 5,
  i ≤ 7, j ≤ 40 (328 words) is safe too.
- Consequences:
  1. (T) **with COV or COV?** is false on the blank orbit: no life rule covers this Z.
  2. Z contains H(1), so Z ∉ C(≥0)* E1(0). By AGBL's Lemma D (N16″), (U1) or (W) fails at this birth. So **the AGBL route
     ((U1)+(W) ⇒ Z ∈ C(≥0)* E1(0)) fails on the blank orbit itself**, not only off it. AGBL saw (U1) hold at all 54 c1 births up
     to 2·10¹⁰ steps; it fails later. The shape is AGBL's P·J·U with P = C(2)³, J = H(1) C(0), U = C(0)¹⁴ E1(0). That is the most
     common failure shape off the orbit (AGBL §3.2: 41 of the SEED-3 failures).
  3. It is also an M3 violation (AGBE): R = H(3) C(−1) Z, and Z is not C(0)^m E1(0). AGBH §4 predicted that M1–M3 on the blank
     run would be fragile. This is the first violation seen.
- Independent check with AGBL's own tool (`T=310000000000 ./_build/agBL_zsrc` from the blank tape; `agBL_zsrc` does not share code
  with `agBM_pi`): the birth is at **t = 295 970 089 302**, type c1, n = 5, the same Z. **UNT = 0**: cells of Z were written after
  t_LP. The last D-record is **G** (t_D = 275 830 324 087, t_LP = 275 832 146 134). The written part is C(2)³ H(1) C(0), the rest is
  untouched C(0)^14 E1(0). So it is **(U1) that fails**, with a G record (where (W) is meant to hold). In the whole run to 3.1·10¹¹
  steps: 117 (Π) births (a1 22, all Z blank; c1 94; c2 1); (U1) with a HOME/G record at 89 + 1; Z ∈ C(≥0)* E1(0) at all but this one.

### 5.2 Where the blank-orbit (Π) births are [OBSERVED]

`TRPR=1` prints one line per transition, with k1, k2, m, r and c′ = k1 + 4k2 + 6 − 2(m+r) (AGAA's count after the bounce):

| a = 0 transitions (first 1 350 transitions of the orbit) | count | (Π) births |
|---|---|---|
| main case of AGAA (c′ ≥ 0) | 41 | **0** |
| exhausted case (c′ < 0), c′ from −116 to −2 | 61 | 92 |

Every a = 0 HOME there has all k_i even and k1 ≥ 2. The lists grow (m = 779 at transition 1 350, values ≈ 310), and c′ stays within
about 120 of 0. The a > 0 transitions HOME(a,k,r) → HOME(a−1,k,r+1) have no (Π) births.

## §6 Part 2: one HOME transition from chosen HOMEs [OBSERVED]

`agBM_pi` with one transition per input line (`TRPR=1`). Python wrote the inputs. All stepping is in C.

| Input | Transitions | (Π) births | Z outside COV? | bad lives | M2 births |
|---|---|---|---|---|---|
| hm: a = 0, all k_i even, k1 ≥ 2, m ≤ 20, mixed scales (small / band / wide), r ≤ 60 | 6 000 (main 4 707, exhausted 1 293) | main **0**; exhausted 1 224 | in at most 53 exhausted transitions (43 Z of classes 5–7, plus n = 1 with C(0)^j E1(0)) | 0 | 1 (safe) |
| hx: a = 0, all k_i even ≥ 2, 5 ≤ m ≤ 60, values in bands with minimum 2…40, r ≤ 90, only c′ < 0 | 2 400 | 1 293 | in at most 49 transitions (2.0 %); in 3 of 266 with min k ≥ 24 | 0 | — |
| hmain: a = 0, all k_i even, k1 ≥ 2 (10 % chance of a zero entry), 2 ≤ m ≤ 80, values up to 90, r ≤ 90, only c′ ≥ 0 | 3 000 | **0** | — | — | 0 |
| ex4: every HOME with a ≤ 2, m ≤ 4, k_i ≤ 11 (any parity), r ≤ 3 | 271 440 | 1 449 | 0 (all blank, E1(0), C(0)^j E1(0); n ∈ {3, 7}) | 0 | 0 |
| `agBJ_rob RAND=5000 SEED=11` (I''' HOMEs, 3·10⁷ steps each) | many | 32 562 | AGBJ flags: has C(−1) 62, H(even) 2, E1(x>0) 14, E0(n−2) 1 | 0 | 5 (safe) |
| `agBJ_rob RAND=3000 OUT=1 SEED=13 KMAX=40` (outside I''', 2·10⁷ steps each) | many | 12 737 | AGBJ flags: has C(−1) 122, H(even) 3, E1(x>0) 8, E0(n−2) 1 | 0 | 4 (safe) |

Rate of transitions with a non-COV (Π) Z among exhausted transitions (hx), by c′: −20…0: 1/241; −40…−20: 2/277; −60…−40: 5/312;
−80…−60: 4/278; −100…−80: 11/303; −120…−100: 12/267; −140…−120: 7/214; −160…−140: 4/178; −180…−160: 3/144; below −180: 0/186.

(The transition counts treat n = 1 with Z = C(0) E1(0) as non-COV although KLIFEA1 covers it, so they slightly overcount.)

Shapes of the non-COV Z (hm, hx):
- C(2)^i H(1) C(0)^j E1(0). This is the most common, and it is the shape of the blank-orbit exception.
- C(2) C(0) C(2)^i H(1) C(0)^j E1(0) (n = 17).
- C(2)^i C(−1) C(0)^j E1(0).
- C(2)^i E1(4).
- n = 1 with C(0)^j E1(0), j ≥ 2.
- When the list has interior zeros: Z = C(k_s) … C(k_t) C(0)^j E1(0), with segment values in it.

Closure of "all even" (agAY_step, one transition from a = 0 HOMEs):
- k1 ≥ 2 and all even: 11 of 20 000 next HOMEs have an odd value (all with k2 = 0).
- Adding k2 ≥ 2: 15 of 30 000.
- All k_i ≥ 2: 3 of 30 000 odd, and 329 with an interior 0.

So "all even, k1 ≥ 2" (and its variants without zeros) is not closed, as AGAA §4 found.

What these runs say:
1. **Main-case transitions have no (Π) births**: 4 707 random (hm), 3 000 more with m ≤ 80, values up to 90 and r ≤ 90 (hmain),
   and 41 on the orbit: 0 births. See the candidate lemma (T_main) below.
2. **Exhausted transitions produce non-COV Z at about 2 % per transition, from all-even HOMEs of every size tested.** This includes
   lists with no zero and all values ≥ 24. A HOME predicate made of parities and sizes cannot exclude them, even for one transition.
3. **The blank orbit is not special in this respect.** It had 1 non-COV birth in roughly 10² exhausted transitions (61 in the first
   1 350 transitions, so about 140 in the 1 796-transition run). The random all-even rate at the same c′ (−120…0) is about 2 %, so
   about 2 were expected. The orbit avoided nothing that generic all-even HOMEs produce.
4. **No bad life anywhere** (about 4.9·10⁴ (Π) births in these runs, plus AGBJ's and AGBL's). (H_E0) itself looks robust. What is
   fragile is every proposed *membership* statement for Z.

## §7 Judgement on the leaf (T), and on planning

### 7.1 The blank-orbit shortcut does not work

The candidate in the brief was this. On the blank orbit every (Π) birth has Z = C(0)^m E1(0) or blank, and BE's rules cover these.
So a HOME-level invariant that is true on the orbit (all k_i even, k1 ≥ 2, plus AGBL's G/nest shapes) might give (T) without I'''
closure. It fails for three reasons.

- The premise is false. At about 3·10¹¹ steps the orbit has Z = C(2)³ H(1) C(0)¹⁵ E1(0) (§5.1). So the covered families must be
  widened for the orbit itself. The widening needed is AGBL's P·J·U (J = H(odd) C(0) here; J = C(−1) is the off-orbit companion).
- The invariant candidate does not help. One exhausted transition from an all-even HOME already produces these Z at about 2 % (§6),
  and the orbit produces them at the same rate. An invariant that excluded them would have to exclude part of the orbit.
- "All even, k1 ≥ 2" is not closed (§6; AGAA §4). Even to keep (W) one needs a finer invariant that is true on the orbit, that is,
  a closure statement about a class of HOMEs and of the intermediate D-records (G, nest tapes).

**So, as asked: every route I found needs a closed HOME-level invariant, or else a universal statement about one transition from
every HOME (§7.3).** No proof of (T) along a "structurally described orbit" avoids closure. An induction along the orbit needs a set
of configurations that contains the orbit and is closed under the dynamics. The structure that set would have to describe (the
exhausted rounds, restarts and nests of AGAD §3.2 and §4) is exactly the open part of the token model, the same part that I'''
closure needs.

### 7.2 What any proof of (T) needs (decomposition)

1. **(T_main)** In an a = 0 transition of AGAA's main case (all k_i even, k1 ≥ 2, c′ ≥ 0) there is no (Π) birth. [OBSERVED]
   (§5.2, §6: 0 in 7 748 transitions).
   - Sketch, not checked. In AGAA §3's rule chain the right returns stop only at four kinds of place:
     (a) C(odd) followed by a whole segment token, which starts with 0 (S_eff = `0…`, not (Π));
     (b) C(−1) right after the restored C(j+1) of a dissolve at a 0-segment, followed by a token starting with 0 (c2 with S = `0…`);
     (c) H(x) followed by C(z) (a1 with T[x+2..] starting `11`);
     (d) the end.
     None of these is a (Π) start (AGBL A, B, B′).
   - To make this a proof, AGAA §3 must first be made [PROVEN] (its junctions), and then the births inside the chain must be read.
   - **Moderate**, and worth doing: it confines (T) to the exhausted transitions.
2. **(T_exh-shape)** At every (Π) birth in an exhausted transition (from the HOMEs that occur), Z lies in a family F.
   - The runs say F must contain at least: P·J·U with P ∈ {C(0), C(2)}*, J ∈ {ε, H(odd) C(0), H(odd) E1(0), C(−1)} and
     U ∈ C(≥0)* E1(0); the end E1(4); and, with zero segments, C(even)* words.
   - A proof needs the exhausted-case model (AGAD §3.2, [OBSERVED]/[PROVEN?]) and the nests (AGAD §4, AGAU, [OPEN]). It also needs
     an invariant on the starting HOMEs: at least all-even, which is not closed.
   - **Hardest leaf.** It uses the same unproven machinery as I''' closure, plus a closure of its own.
3. **(T1 on F)** Every (Π) life with Z ∈ F is safe.
   - AGBK: rule_check cannot state the induction over token words.
   - F contains BK's infinite bad family C(e) C(0) C(−1) C(u₁) C(u₂) E1(0), u₂ ∈ {n−8, n−7}. So F must be cut by a condition tied
     to n, or item 2 must show that P never ends in C(0) before J = C(−1).
   - **Hard**: a paper induction over token words whose steps are checked rules.

### 7.3 A route without closure: (H_E0) from every HOME

**Statement (U)**: for every HOME h, every type-(ii) birth in the run from h up to the next HOME (or forever, if there is none) has a
safe life.

(U) implies (H_E0) on the blank run, by N0 and induction over the HOMEs of the run. No invariant is needed, and no termination of
transitions either: births after a last HOME are births of the run from that HOME.

- Not refuted: 0 bad lives in ex4 (all parities, small), hm, hx, rob I''' and rob outside I''' (§6), and in AGBJ's and AGBL's
  off-orbit runs.
- Cost: it needs a model of one transition from an arbitrary HOME (odd segments, k1 = 0, a ≤ 1), and (T1) over a larger Z language.
- Gain: it replaces the closure problem by a "one step, all inputs" problem. AGAY's (S) tests already treat that as the natural
  target.
- My judgement: (U) is the cleaner long-term target than an orbit invariant. It is not easier than (T_exh-shape) + (T1 on F).

### 7.4 Difficulty of each open item

| Item | Difficulty | Why |
|---|---|---|
| O3 (BK link) | easy | the same reading as AGBI, for 5 continuation rules |
| O4 (AGBH L2/L3; AGBL B, B′, D; (W)) | moderate | hand arguments from the table. They are needed only on the AGBL route, and §5.1 shows that route is not sufficient |
| (T_main) | moderate | AGAA §3's junctions must be made [PROVEN] first; then the births inside the chain must be read |
| (T1 on F) | hard | token-word induction outside rule_check; F meets an infinite bad family tied to n |
| (T_exh-shape) | hardest | the exhausted/nest part of the token model, plus a closed invariant finer than "all even" |
| O2 (M2 births) | as O1 | M2 births occur off the orbit (1 in hm, 5 in rob I'''), all safe; 0 on the blank orbit to 3.3·10¹¹ steps |

**Bottom line for planning.**
- The (Π) leaf (T) is not a small leaf.
- Restricting it to the blank orbit does not make it easier: the orbit already produces the hard Z shapes, at the same rate as
  generic all-even HOMEs.
- Any proof needs the unproven exhausted-transition model, and either a closed invariant or the universal statement (U). The closed
  invariant is at least as demanding as I''' closure, because "all even" is not closed.
- The parts that can be done now:
  - O3;
  - (T_main);
  - (T1) for the next two families, C(2)^i H(1) C(0)^j E1(0) and C(2)^i C(−1) C(0)^j E1(0), for every odd n. These would cover
    every (Π) birth seen on the blank orbit so far.
    Finite check (`agBK_life`, BK's simulator): both families for every odd n ≤ 41, i ≤ 12, j ≤ 40, 22 386 lives, all `ok`
    [PROVEN] (finite). Note that BK's bad family needs P to end in C(0) before C(−1); with P = C(2)^i it does not arise.

## §8 Tools and outputs (agBM_)

- `agBM_pi.c` (`_build/agBM_pi`): reads `a r k1 .. km` from stdin. It does one transition per line, or a chain (`TR`). Env:
  - `TRPR=1`: one line per transition (k1, k2, m, r, c′, all-even flag, and the (Π) births as n/class);
  - `PROG=1`: running totals after each a = 0 transition;
  - `LISTPR=1`, `NPR`, `MAXST`.

  Z classes: 0 blank, 1 E1(0), 2 C(0)^j E1(0), 3 C(2p) E1(0), 4 C(2p) blank, 5 other C(≥0)* E1(0), 6 other L_tok, 7 outside L_tok.
- Scratchpad (not in the repo): blankLong.txt, orbTR.txt, hm.*, hx.*, hmain.*, ex4.*, fam.txt, rob_I11.txt, rob_O13.txt, zsrc_blank.txt, part2.md,
  and the Python generators and tabulators (main.py, ana.py, ana2.py, chk*.py).



No machine decided

## 取りまとめ役の確認（2026-12-20）

- 依存の図のラベルは、各文書の取りまとめ役の節と合っている（N0–N13 は [PROVEN]）。
- 空テープの軌道上の例外（t = 295 970 089 302、n = 5、Z = C(2)³ H(1) C(0)¹⁵ E1(0)）は、2 つの道具が独立に見つけた。取りまとめ役は再現していないので [OBSERVED] とする。
- 計画上の判断: (T) は I''' の閉包と同じくらい難しい。#1 の決着には、閉じた HOME の不変量か、1 遷移についての全称の主張 (U) が要る。

No machine decided.

## 追記（2026-12-20、取りまとめ役）: AGBO〜AGBZ のあと

- (U) と (S₀) は誤り（AGBO）。さらに、次の集合はどれも安全ではない。
  - I'''（AGBS。中に止まる HOME が 8 つある）
  - 「k_i がすべて偶数で k1 ≥ 2」（AGBU。中に止まる HOME が 66 個ある）
  - ここまでの止まる HOME は、すべて取りまとめ役が再現した。
- 局所的な検査、偶奇、有限の抽象で作る集合は、安全で閉じたものにならない見込みが高い（AGBU、AGBZ）。軌道と止まる道筋を分けるのは、数えている値そのものである。
- 道具立ては進んだ。
  - 模型は model11 まで進んだ。規則は agBY_rules.rule にまとめ、RULES OK 201。空テープの軌道は、最初の 1500 HOME すべてで、各枝に規則がある。
  - M2 の合成定理と Lemma E1 は [PROVEN]（AGBT、AGBV）。
- 残る葉:
  - (T) と (O2′)。どちらも「空テープの軌道に何が現れるか」についての主張。
  - 算術の関係を含む閉じた H。
- 判断: #1 の非停止の証明は、算術の不変量（Presburger 型）が要るところまで来た。cryptid 型に近い。研究は、軌道の観察（AGCA）と M2 の覆いの拡張（AGCB）を続ける。そのあとは、#1 を止めて一時停止の扱いにすることも検討する。

No machine decided

## 追記 2（2026-12-20、取りまとめ役）: #1 を一時停止する

- AGCA: 空テープの軌道を、模型で 78 938 遷移まで進めた。そこで模型の枝の表の欠け「Q0E with inner counter 0」に当たった。それまで、R0|H(1) が計数 1 で起きたことは無い。
- AGCB と AGCD: M2 の曲がり角の τ1・τ2 で、一部の V について、戻りが C または F になることを示した（規則は RULES OK 216）。ただし (H_HH) を満たしても止まる生がある。
- 判断: #1 は cryptid に近い型として、一時停止する。理由は次の 3 つ。
  - 安全な不変量には、算術の関係が要る（AGBZ）。
  - 枝の表は、軌道の上でも欠けている（AGCA）。
  - (T) と (O2′) は、軌道に何が現れるかについての主張であり、上の不変量なしには閉じない。
- 道具立て（model11、agBY_rules、agCD_m2）は残す。再開するのは、算術の不変量の見込みが立ったとき。

No machine decided
