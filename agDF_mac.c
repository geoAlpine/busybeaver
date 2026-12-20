/* agDF_mac.c (agent DF, 2026-12-20): F15 (or F14 with start B) A0-event macro classification.
 * Usage: agDF_mac STEPS START [PRINTRARE]
 * At every A0 event (state A reads 0 at y; then c(y+1) = 0 by Fact 1, checked here) classify the macro rule of agDF_macro.rule:
 *   I (R starts 0 1), II1 (R starts 1, L ends 1 0 1^j), II0 (R starts 1, L ends 0 0 0 1^j; its next A0 event is an I event, together = MAC_II0), RA (R starts 0 0), RB (R starts 1, L ends 1 0 0 1^j).
 * For I, II1, II0 the predicted next A0 event (position and the cells it rewrote) is checked against the machine.
 * Also reports right-end extensions.  Rare events are printed with L tail / R head (run lengths) when PRINTRARE is given. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 22)
static const char *M15 = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t *tp; static int64_t lo, hi;
static void runsL(int64_t e, int k) { /* print up to k runs ending at e, far first */ int64_t i = e; int64_t len[64]; int s[64]; int n = 0;
    while (n < k && i >= lo) { int c = tp[i]; int64_t j = i; while (j >= lo && tp[j] == c) j--; len[n] = i - j; s[n] = c; n++; i = j; }
    if (i < lo) printf("^ "); for (int a = n - 1; a >= 0; a--) printf("%c%lld ", s[a] ? 'a' : '.', (long long)len[a]); }
static void runsR(int64_t b, int k) { int64_t i = b; int n = 0;
    while (n < k && i <= hi) { int c = tp[i]; int64_t j = i; while (j <= hi && tp[j] == c) j++; printf("%c%lld ", c ? 'a' : '.', (long long)(j - i)); n++; i = j; }
    if (i > hi) printf("$"); }
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    uint64_t steps = strtoull(argv[1], 0, 10); int q = argv[2][0] - 'A'; int pr = argc > 3;
    tp = calloc(TAPE, 1); int64_t h = TAPE / 2; lo = hi = h;
    uint64_t cnt[5] = {0}, bad = 0, nonzero1 = 0; uint64_t lastext = 0;
    /* pending prediction */
    int pend = 0; int64_t py = 0, pa = 0, pb = 0; uint8_t pw[1 << 12]; int64_t pwl = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tp[h];
        if (nx[q][r] < 0) { printf("HALT t=%llu\n", (unsigned long long)t); break; }
        if (q == 0 && r == 0 && t > 0) {
            int64_t y = h;
            if (pend) { /* check prediction */
                int ok = (y == py); for (int64_t i = 0; ok && i < pwl; i++) if (tp[pa + i] != pw[i]) ok = 0;
                if (!ok) { bad++; if (bad < 10) printf("MISMATCH t=%llu\n", (unsigned long long)t); }
                pend = 0;
            }
            if (tp[y + 1] != 0) nonzero1++;
            int cls; int64_t j = 0, k = 0;
            if (tp[y + 2] == 0 && tp[y + 3] == 1) { cls = 0; k = 0; while (tp[y + 3 + k]) k++;
                /* predict: cells y..y+k+3 -> 1 1 1 0^(k-1) 0 0, next A0 at y+k+2 */
                pa = y; pwl = k + 4; for (int64_t i = 0; i < pwl; i++) pw[i] = i < 3 ? 1 : 0; py = y + k + 2; pend = pwl < 4000; }
            else if (tp[y + 2] == 0) cls = 3;
            else { j = 0; while (tp[y - 1 - j]) j++; int64_t p = y - 1 - j; /* c(p) = 0 */
                if (tp[p - 1] == 1) { cls = 1; /* cells p-1 .. y+2 : 1 0 1^j 0 0 1 -> 0 0 1^(j+2) 0, next A0 at p-1 */
                    pa = p - 1; pwl = j + 5; for (int64_t i = 0; i < pwl; i++) pw[i] = (i >= 2 && i < j + 4) ? 1 : 0; py = p - 1; pend = pwl < 4000; }
                else if (tp[p - 2] == 0) { cls = 2; /* cells p-2 .. y+2 : 0 0 0 1^j 0 0 1 -> 0 0 0 1^(j+2) 0 with the next A0 event at p-2,
                    which is then an I event (together: MAC_II0) */
                    pa = p - 2; pwl = j + 6; for (int64_t i = 0; i < pwl; i++) pw[i] = (i >= 3 && i < j + 5) ? 1 : 0; py = p - 2; pend = pwl < 4000; }
                else cls = 4; }
            cnt[cls]++;
            if (pr && cls >= 3) { printf("t=%llu %s dtext=%llu y-lo=%lld hi-y=%lld  L: ", (unsigned long long)t, cls == 3 ? "RA" : "RB",
                                      (unsigned long long)(t - lastext), (long long)(y - lo), (long long)(hi - y)); runsL(y - 1, 8); printf("| "); runsR(y + 2, 8); printf("\n"); }
        }
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h;
        if (h > hi) { hi = h; lastext = t + 1; if (pr) printf("t=%llu right extension\n", (unsigned long long)t + 1); }
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("I %llu  II1 %llu  II0 %llu  RA %llu  RB %llu  prediction mismatches %llu  A0 with c(y+1)=1: %llu\n", (unsigned long long)cnt[0], (unsigned long long)cnt[1],
           (unsigned long long)cnt[2], (unsigned long long)cnt[3], (unsigned long long)cnt[4], (unsigned long long)bad, (unsigned long long)nonzero1);
    return 0;
}
