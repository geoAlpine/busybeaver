/* agCY_chain.c (agent CY, 2026-12-20): leftward B/F chains (maximal runs of steps B1 / F1) that reach the
 * left end of the tape.  For each, print the step at which the chain began, the transition that entered the chain,
 * the chain's first cell (offset from the left end), how it ended (B0 = B on the blank cell -> fresh E0,
 * F0 = F on the blank cell -> A/F sweep), and the tape at the chain start with the head marked.
 * Usage: agCY_chain MACHINE STEPS
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 3) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    uint8_t *tape = calloc(TAPE, 1), *snap = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    int inchain = 0; uint64_t cst = 0; int64_t ch = 0, clo = 0, chi = 0; int cq = 0, pq = -1, pr = -1;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        int isch = (q == 1 || q == 5) && r == 1;   /* B1 or F1 */
        if (isch && !inchain) {
            inchain = 1; cst = t; ch = h; clo = lo; chi = hi; cq = q;
            memcpy(snap + lo, tape + lo, hi - lo + 1);
            /* remember the transition that entered the chain */
        }
        if (!isch && inchain) {
            inchain = 0;
            if (h < clo || h == lo) {
                if (r == 0 && (q == 1 || q == 5) && h < clo) {
                    printf("%llu %c%d->%c origin=%lld end=%c0 len=%llu ", (unsigned long long)cst, 'A' + pq, pr, 'A' + cq, (long long)(ch - clo), 'A' + q, (unsigned long long)(t - cst));
                    for (int64_t j = clo; j <= chi; j++) { if (j == ch) printf("[%c1]", 'A' + cq); else putchar('0' + snap[j]); }
                    putchar('\n');
                }
            }
        }
        if (!inchain) { pq = q; pr = r; }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    return 0;
}
