# BB(6) landscape check 2027-01-02: F08 and F15/F14 were decided by the community

Re-read on 2027-01-02 (read-only download; lists stored in `_bbdata/`, gitignored, sha256 appended to `_bbdata/SHA256SUMS`).

## Holdout lists `[OBSERVED]`

| Date | Count | Source |
|---|---:|---|
| 2026-11-29 | 515 | bbchallenge wiki, BB6_holdouts_515.txt (used since 2026-12-18) |
| 2026-12-25 | 465 | bbchallenge wiki, BB6_holdouts_465.txt |
| 2026-12-30 | 439 (wiki) / 436 (file as of BusyCoq commit 7aac055, 2026-12-31) | BusyCoq `verify/BB6Holdouts.v` (branch BB6), now the maintained list |

Membership of our machines (canonical = TNF + left-right reversal, `bb6_holdouts.canonical`):

| Machine | 515 (11-29) | 465 (12-25) | 436 (12-31) |
|---|:-:|:-:|:-:|
| #13 `1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC` | yes | yes | **yes (open)** |
| F06 `1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC` | yes | yes | **yes (open)** |
| F08 `1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB` | yes | yes | **no** |
| F15 `1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF` | yes | no | no |
| F14 `1RB1LC_1RC0LF_0LD0RC_1RA1LE_---1LA_0LC1LF` | yes | no | no |

## Where they were decided `[OBSERVED, not re-verified here]`

- **F15, F14:** BusyCoq BB6 branch `verify/SOC199.v`, commit eb0feec (2026-12-10), "prove four SOC holdouts nonhalting in one shared development" (#132–135). The proof uses a `wave` map on a word over three letters V = 1110, K = 000, Q3 = 111, i.e. a digit-word rewriting invariant. This was already decided when our F15 work resumed on 2026-12-31; the 515 list we used predated it.
- **F08:** BusyCoq `verify/BlockWords.v`, commit d8b70ae (2026-12-27), "prove two block-word machines never halt", following J. De Jesus's bb6-block-words; symbolic scans, a pointwise safety relation and frame exits.
- F06 appears in `verify/Eqv_v2.v` only as the target of an equivalence (TM2173 ↔ F06); it remains a holdout.

## Consequences

- Our F08 (AGFC…AGHW) and F15/F14 (AGGD…AGHX) work no longer bears on deciding those machines; it remains a record of independent methods. The agents on them (HW, HX) were told to wrap up.
- Both community proofs are of the kind AGHU called class (b): a finite word grammar on the digit record, carried by an induction. This supports AGHU's shared-structure remark and is the template to try on F06 and #13.
- Lesson: re-check the maintained list (BusyCoq `BB6Holdouts.v`) before starting work on a machine, not only the dated wiki snapshots.

No machine decided.
