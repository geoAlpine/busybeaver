/* agDD_chk.c (agent DD, 2026-12-20): computational cross-check of the hand lemmas of AGDD_2026-12-20.md for F15
 * (1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF; F14 = F15 started in B).  Names: L0 = length of the 1-run ending at h-1.
 *   N1: no closed 1-run of length = 1 (mod 3) strictly left of the head (both bounding 0s at cells < h), checked at every
 *       step except "exempt" steps (a D0 step right after a D1 step).  Kept incrementally, recounted every RECOUNT steps.
 *   Classifies every A0 / C0 / A1 / F0 step by its source (from the history) and records residues, and counts the
 *   event classes G1 (Z1 approach), G2 (chain approach), Z2 approaches and the cascade context of G3.
 * Modes:  agDD_chk orbit START STEPS RECOUNT          (F15 from the blank tape, START = A or B)
 *         agDD_chk random SEED TRIALS STEPS           (random 0/1 tape of width 200, random state; claims are only
 *                                                      checked when the needed history was observed, t >= 40)
 * Output: tables and "VIOLATION" lines for any claim that fails. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TAPE (1u << 20)
#define HS 64
static const char *M15 = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t *tp; static int64_t lo, hi;
enum { A, B, C, D, E, F };
typedef struct { int q, r; int64_t h; } ev;
static ev hist[HS]; static uint64_t T;
#define HIST(k) hist[(T - (k)) % HS]          /* k steps ago (1 = previous step) */
static int runleft(int64_t i) { int L = 0; while (i >= lo && tp[i]) { L++; i--; } return L; }
static uint64_t nviol, A0tab[8][3], C0tab[8][3], A1tab[4][3], A1run[4][32], nG1, nG2, nZ2, nZ2w1, nZ2bad, nbeta, ncre[3];
static uint64_t Z2walk[16], Z2ctx[64], Z2w2ctx[4];
static int lastA0class = -1; static int64_t lastA0pos;
static int checkok; /* history complete enough */
static void viol(const char *s) { nviol++; if (nviol <= 30) printf("VIOLATION t=%llu %s\n", (unsigned long long)T, s); }
/* A0 classes: 0 sweep(len>=2) 1 type1 (C0 at h-1, D1 at h) 2 F0-route 3 type2F (F0 at h+2, D'0) 4 type2B (B1 at h+2) 5 unknown */
static int64_t Fw = -1; /* position of the C1 that started the current F walk, -1 unknown */
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    int rnd = !strcmp(argv[1], "random") || !strcmp(argv[1], "struct");
    int strct = !strcmp(argv[1], "struct");
    uint64_t trials = 1, steps, recount = 0, seed = 1;
    int start = 0;
    if (rnd) { seed = strtoull(argv[2], 0, 10); trials = strtoull(argv[3], 0, 10); steps = strtoull(argv[4], 0, 10); }
    else { start = argv[2][0] - 'A'; steps = strtoull(argv[3], 0, 10); recount = strtoull(argv[4], 0, 10); }
    tp = calloc(TAPE, 1);
    srand48(seed);
    uint64_t halts = 0, nrecount = 0;
    for (uint64_t tr = 0; tr < trials; tr++) {
        memset(tp, 0, TAPE);
        int64_t h = TAPE / 2; lo = h - 100; hi = h + 100;
        int q = start;
        if (rnd && !strct) { for (int64_t i = lo; i <= hi; i++) tp[i] = lrand48() & 1; q = lrand48() % 4; /* A..D: an initial F or E walk would have no observed start */ lo -= 2; hi += 2; }
        if (strct) { /* left side built from the candidate invariant: 1-runs 3,6,9 (or rarely 2,5,8 = odd) and 0-runs 1,3,6 (0-runs after an odd run: 3,6);
                        open run left of the head: 0 or 2 mod 3; head in state A on a 0; right side random */
            int64_t i = h - 1; int L0 = 3 * (lrand48() % 3) + ((lrand48() & 1) ? 2 : 0);
            for (int k = 0; k < L0; k++) tp[i--] = 1;
            while (i > lo + 20) {
                int odd = (lrand48() % 8) == 0;
                int z = odd ? 3 * (1 + lrand48() % 2) : (int[]){1, 3, 6}[lrand48() % 3];
                for (int k = 0; k < z; k++) tp[i--] = 0;
                int L = 3 * (1 + lrand48() % 3) - (odd ? 1 : 0);
                for (int k = 0; k < L; k++) tp[i--] = 1;
            }
            for (; i >= lo - 2; i--) tp[i] = 0;
            tp[h] = 0; for (int64_t j = h + 1; j <= hi; j++) tp[j] = lrand48() & 1;
            q = A; lo -= 2; hi += 2;
        }
        else { lo = hi = h; }
        Fw = -1; lastA0class = -1;
        int64_t cnt = 0; /* closed runs = 1 mod 3 left of head */
        if (rnd) { /* initial count */
            int64_t i = h - 1; while (i >= lo && tp[i]) i--;
            while (i >= lo) { i--; int L = 0; while (i >= lo && tp[i]) { L++; i--; } if (i < lo) break; if (L % 3 == 1) cnt++; }
        }
        int cnt_at_start = cnt > 0;
        int lastD1 = 0;
        for (T = 0; T < steps; T++) {
            int r = tp[h];
            checkok = rnd ? (T >= 40) : (T >= 4);
            int exempt = (q == D && r == 0 && lastD1);
            if (!rnd && !exempt && cnt) viol("N1 fails at a non-exempt step");
            /* ---- classify the step ---- */
            if (checkok && q == A && r == 0) {
                int L = runleft(h - 1), cl = 5;
                ev p1 = HIST(1), p2 = HIST(2), p3 = HIST(3);
                if (p1.q == D && p1.r == 0 && p1.h == h + 1) {
                    if (p2.q == D && p2.r == 1 && p2.h == h) {
                        if (p3.q == D && p3.r == 1 && p3.h == h - 1) cl = 0;
                        else if (p3.q == C && p3.r == 0 && p3.h == h - 1) cl = 1;
                        else if (p3.q == F && p3.r == 0 && p3.h == h + 1) cl = 2;
                    } else if (p2.q == F && p2.r == 0 && p2.h == h + 2) cl = 3;
                    else if (p2.q == B && p2.r == 1 && p2.h == h + 2) cl = 4;
                }
                if (cl == 5) viol("A0 with unknown source");
                if (cl == 0 && L) viol("sweep A0 with L0 != 0");
                A0tab[cl][L % 3]++; lastA0class = cl; lastA0pos = h;
            }
            if (checkok && T >= 44 && q == C && r == 0) {
                int L = runleft(h - 1);
                ev p1 = HIST(1), p2 = HIST(2);
                int cl = 5;
                if (p1.q == B && p1.r == 0 && p1.h == h - 1 && p2.q == A && p2.r == 0 && p2.h == h - 2 && lastA0pos == h - 2) cl = lastA0class;
                else viol("C0 not preceded by A0 B0");
                C0tab[cl][L % 3]++;
                if (L % 3 == 0 && !rnd) viol("C0 with L0 = 0 mod 3");  /* uses N1 and history: orbit only */
                if (L % 3 == 1 && cl != 1 && cl != 3) viol("C0 with L0 = 1 mod 3 not from type1/type2F");
            }
            if (checkok && q == C && r == 1) { /* after an F0-route A0 the C must read 1 */ }
            if (checkok && q == B && r == 0 && HIST(1).q == A && HIST(1).r == 0 && lastA0pos == h - 1 && (lastA0class == 2 || lastA0class == 4)) {
                if (tp[h + 1] != 1) viol("F0-route/type2B A0 followed by C0");
            }
            if (checkok && q == A && r == 1) {
                int L = runleft(h - 1), cl = 3;
                ev p1 = HIST(1), p2 = HIST(2);
                if (p1.q == D && p1.r == 0 && p1.h == h + 1) {
                    if (p2.q == C && p2.r == 0 && p2.h == h) cl = 0;
                    else if (p2.q == F && p2.r == 0 && p2.h == h + 2) cl = 1;
                    else if (p2.q == B && p2.r == 1 && p2.h == h + 2) cl = 2;
                }
                if (cl == 3) { char b[200]; snprintf(b, 200, "A1 with unknown source (prev %c%d@%lld, prev2 %c%d@%lld, h=%lld)", "ABCDEF"[p1.q], p1.r, (long long)(p1.h - h), "ABCDEF"[p2.q], p2.r, (long long)(p2.h - h), (long long)h); viol(b); }
                A1tab[cl][L % 3]++; A1run[cl][L > 31 ? 31 : L]++;
                /* G2: left side ends 0 1^L' 0 1 1 with L' = 2 mod 3 */
                if (L == 2 && tp[h - 3] == 0) { int L2 = runleft(h - 4); if (L2 % 3 == 2) nG2++; }
                if (L % 3 == 1 && cl == 0) { /* (a): C0 with L0 = 1 followed by D0 */ }
            }
            if (q == C && r == 1) Fw = h;
            if (checkok && q == F && r == 0) {
                int L0 = runleft(h - 1);
                if (L0 % 3 == 2) nbeta++;
                if (L0 == 0) {
                    int64_t i = h - 1; int Z = 0; while (i >= lo && !tp[i]) { Z++; i--; }
                    if (i >= lo) {
                        int L1 = runleft(i);
                        if (Z == 1 && L1 % 3 == 2) nG1++;
                        if (Z == 2 && L1 % 3 == 2) {
                            nZ2++;
                            if (Fw >= 0) {
                                int64_t wl = Fw - 1 - h; Z2walk[wl > 15 ? 15 : wl]++;
                                if (Fw == h + 3) Z2w2ctx[tp[Fw + 1] * 2 + tp[Fw + 2]]++;
                                if (Fw == h + 2) {
                                    nZ2w1++;
                                    /* right context from Fw+1: does it begin with (010)^k 00 ? */
                                    int64_t j = Fw + 1; int bad = 0;
                                    for (int k = 0; k < 40; k++, j += 3) {
                                        if (tp[j] == 0 && tp[j + 1] == 0) { bad = 1; break; }
                                        if (!(tp[j] == 0 && tp[j + 1] == 1 && tp[j + 2] == 0)) break;
                                    }
                                    if (bad) nZ2bad++;
                                    int c6 = 0; for (int k = 0; k < 6; k++) c6 = c6 * 2 + tp[Fw + 1 + k];
                                    Z2ctx[c6]++;
                                }
                            }
                        }
                    }
                }
            }
            if (q == F && r == 0) Fw = -1;
            /* ---- N1 bookkeeping ---- */
            if (nx[q][r] < 0) { halts++; if (!rnd) printf("HALT t=%llu\n", (unsigned long long)T); break; }
            if (mv[q][r] > 0 && wr[q][r] == 0) { /* D1: the run ending at h-1 becomes counted */
                int L = runleft(h - 1);
                if (L % 3 == 1) {
                    cnt++;
                    ev p1 = HIST(1);
                    int persistent = tp[h + 1] == 1;
                    if (persistent && checkok) {
                        if (p1.q == B && p1.r == 1 && p1.h == h + 1) ncre[0]++;
                        else if (p1.q == C && p1.r == 0 && p1.h == h - 1) ncre[1]++;
                        else { ncre[2]++; viol("persistent N1 creation of unknown type"); }
                    }
                }
            } else if (mv[q][r] < 0) {
                if (tp[h - 1] == 0) { int L = runleft(h - 2); if (L % 3 == 1) cnt--; }
            }
            lastD1 = (q == D && r == 1);
            HIST(0) = (ev){ q, r, h };
            tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
            if (h < lo) lo = h; if (h > hi) hi = h;
            if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
            if (!rnd && recount && T % recount == 0) {
                int64_t c2 = 0, i = h - 1; while (i >= lo && tp[i]) i--;
                while (i >= lo) { i--; int L = 0; while (i >= lo && tp[i]) { L++; i--; } if (i < lo) break; if (L % 3 == 1) c2++; }
                nrecount++;
                if (c2 != cnt) { printf("RECOUNT MISMATCH t=%llu %lld %lld\n", (unsigned long long)T, (long long)c2, (long long)cnt); return 1; }
            }
        }
        (void)cnt_at_start;
    }
    const char *a0n[] = { "sweep", "type1(C0,D1,D0)", "F0-route", "type2F(F0,D'0)", "type2B(B1,D'0)", "unknown" };
    printf("steps/trial=%llu trials=%llu halts=%llu recounts=%llu\n", (unsigned long long)steps, (unsigned long long)trials, (unsigned long long)halts, (unsigned long long)nrecount);
    for (int c = 0; c < 6; c++) printf("A0 %-18s L0 mod3: %llu %llu %llu\n", a0n[c], (unsigned long long)A0tab[c][0], (unsigned long long)A0tab[c][1], (unsigned long long)A0tab[c][2]);
    for (int c = 0; c < 6; c++) printf("C0 after A0 %-18s L0 mod3: %llu %llu %llu\n", a0n[c], (unsigned long long)C0tab[c][0], (unsigned long long)C0tab[c][1], (unsigned long long)C0tab[c][2]);
    const char *a1n[] = { "(a) C0,D0", "(b) F0,D'0", "(c) B1,D'0", "unknown" };
    for (int c = 0; c < 4; c++) {
        printf("A1 %-12s run mod3: %llu %llu %llu  runs:", a1n[c], (unsigned long long)A1tab[c][0], (unsigned long long)A1tab[c][1], (unsigned long long)A1tab[c][2]);
        for (int k = 0; k < 32; k++) if (A1run[c][k]) printf(" %d:%llu", k, (unsigned long long)A1run[c][k]);
        putchar('\n');
    }
    printf("persistent N1 creations: chain-end %llu, C0-type %llu, other %llu\n", (unsigned long long)ncre[0], (unsigned long long)ncre[1], (unsigned long long)ncre[2]);
    printf("F0 beta (L0=2 mod 3) %llu | G1 Z1-approach %llu | G2 chain-approach %llu | Z2-approach %llu (walk 1: %llu, fatal context: %llu)\n",
           (unsigned long long)nbeta, (unsigned long long)nG1, (unsigned long long)nG2, (unsigned long long)nZ2, (unsigned long long)nZ2w1, (unsigned long long)nZ2bad);
    printf("Z2 walk lengths:"); for (int k = 0; k < 16; k++) if (Z2walk[k]) printf(" %d:%llu", k, (unsigned long long)Z2walk[k]); putchar('\n');
    printf("Z2 walk-1 right context (6 cells from w+1):"); for (int k = 0; k < 64; k++) if (Z2ctx[k]) { printf(" "); for (int b = 5; b >= 0; b--) putchar('0' + ((k >> b) & 1)); printf(":%llu", (unsigned long long)Z2ctx[k]); } putchar('\n');
    printf("Z2 walk-2 right context c(w+1)c(w+2): 00:%llu 01:%llu 10:%llu 11:%llu  (00 is the fatal route of rule FATAL2)\n", (unsigned long long)Z2w2ctx[0], (unsigned long long)Z2w2ctx[1], (unsigned long long)Z2w2ctx[2], (unsigned long long)Z2w2ctx[3]);
    printf("VIOLATIONS %llu\n", (unsigned long long)nviol);
    return 0;
}
