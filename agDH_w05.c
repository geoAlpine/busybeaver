/* agDH_w05.c (agent DH, 2026-12-20): F05 = 1RB0LC_1RC0RA_1LD1LA_1RE1LD_---1RF_0RD1RA, Lemma W05.
 * Trigger: C0 at z with c(z-1)=0. Walk tokens on R = c(z+1) c(z+2) ...: a = 01, b = 001, bad = 000, exit = token starting with 1.
 * Modes:
 *  agDH_w05 orbit STEPS MAXPRINT   from blank: at every trigger print t, pos-lo, hi-pos, 10 cells left, token string, end;
 *                                  totals: triggers, tokens a/b (= predicted F0 count), bad parses; actual F0 count for comparison.
 *  agDH_w05 check W MAXT           exhaustive: every state, every tape of W cells, every head position; run <= MAXT steps inside the window.
 *                                  For each halting run: let t0 = last step in state A/B/C. Claim: it exists or the run never left {D,E,F};
 *                                  if it exists, the step t0 is C0 at z with c(z-1)=0 and R (at time t0, inside window) parses as (a|b)* 000.
 *                                  Conversely every trigger inside the window whose R parses as (a|b)*000 halts. Prints counts and violations.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *M = "1RB0LC_1RC0RA_1LD1LA_1RE1LD_---1RF_0RD1RA";
static int wr[6][2], mv[6][2], nx[6][2];
static void parse(void) {
    for (int a = 0; a < 6; a++) for (int r = 0; r < 2; r++) {
        const char *p = M + a * 7 + r * 3;
        if (p[0] == '-') { nx[a][r] = -1; continue; }
        wr[a][r] = p[0] - '0'; mv[a][r] = p[1] == 'R' ? 1 : -1; nx[a][r] = p[2] - 'A';
    }
}
/* parse tokens from cell i (tape c, limit hi inclusive). returns 0 = exit on 1, 1 = bad 000, 2 = ran past hi (unknown); counts tokens */
static int toks(const uint8_t *c, long i, long hi, char *buf, int bmax, long *na, long *nb) {
    int n = 0;
    for (;;) {
        if (i > hi) { if (buf) buf[n] = 0; return 2; }
        if (c[i] == 1) { if (buf) buf[n] = 0; return 0; }
        if (i + 1 > hi) { if (buf) buf[n] = 0; return 2; }
        if (c[i + 1] == 1) { if (buf && n < bmax) buf[n++] = 'a'; (*na)++; i += 2; continue; }
        if (i + 2 > hi) { if (buf) buf[n] = 0; return 2; }
        if (c[i + 2] == 1) { if (buf && n < bmax) buf[n++] = 'b'; (*nb)++; i += 3; continue; }
        if (buf) buf[n] = 0; return 1;
    }
}
#define TAPE (1u << 24)
int main(int argc, char **argv) {
    parse();
    if (argc >= 4 && !strcmp(argv[1], "orbit")) {
        uint64_t steps = strtoull(argv[2], 0, 10); long maxp = atol(argv[3]);
        uint8_t *c = calloc(TAPE, 1); long h = TAPE / 2, lo = h, hi = h; int q = 0;
        long ntr = 0, na = 0, nb = 0, nbad = 0, nf0 = 0, np = 0, nexit1 = 0, nend = 0;
        char buf[4096]; long corig = 0; int cprev = -1, pq = -1, pr = -1, inch = 0;
        long lchainC = 0, lchainA = 0;
        for (uint64_t t = 0; t < steps; t++) {
            int r = c[h];
            int ch = (q == 0 && r == 1) || (q == 2 && r == 1);
            if (ch && !inch) { corig = h; cprev = pq * 2 + pr; }
            inch = ch;
            if (q == 0 && r == 0 && h == lo && pq == 2 && pr == 1) lchainA++;
            if (q == 2 && r == 0 && h == lo && pq == 0 && pr == 1) lchainC++;
            pq = q; pr = r;
            if (q == 5 && r == 0) nf0++;
            if (q == 2 && r == 0 && c[h - 1] == 0) {
                ntr++; long a0 = na, b0 = nb;
                /* blank beyond hi is 0 */
                int e = toks(c, h + 1, hi + 3, buf, 4000, &na, &nb);
                if (e == 1) nbad++; else if (e == 0) nexit1++; else nend++;
                if (np < maxp) {
                    np++;
                    printf("t=%llu pos-lo=%ld hi-pos=%ld ", (unsigned long long)t, h - lo, hi - h);
                    for (long i = h - 10; i < h; i++) putchar(i < lo ? '_' : '0' + c[i]);
                    printf(" orig=+%ld via %c%d c(o..o+5)=%d%d%d%d%d%d", corig - h, cprev >= 0 ? 'A' + cprev / 2 : '?', cprev & 1, c[corig], c[corig+1], c[corig+2], c[corig+3], c[corig+4], c[corig+5]);
                    printf("[C0] a=%ld b=%ld toks=%s end=%s R=", na - a0, nb - b0, buf, e == 0 ? "exit1" : e == 1 ? "BAD000" : "past");
                    for (long i = h + 1; i <= hi; i++) putchar('0' + c[i]); printf("$\n");
                }
            }
            if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
            c[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
            if (h < lo) lo = h; if (h > hi) hi = h;
            if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
        }
        printf("left-end chain ends: C0 at lo %ld, A0 at lo %ld\n", lchainC, lchainA);
        printf("triggers %ld exit1 %ld bad %ld past %ld tokens a %ld b %ld predictedF0 %ld actualF0 %ld\n", ntr, nexit1, nbad, nend, na, nb, na + nb, nf0);
        return 0;
    }
    if (argc >= 4 && !strcmp(argv[1], "check")) {
        int W = atoi(argv[2]), MAXT = atoi(argv[3]);
        long runs = 0, halts = 0, ok = 0, nost = 0, viol = 0, trig = 0, trigbad = 0, convviol = 0;
        uint8_t c[64]; int hs[4096], qs[4096]; uint8_t snap[4096 > 0 ? 1 : 1];
        (void)snap;
        static uint8_t hist[4096][64];
        for (int q0 = 0; q0 < 6; q0++) for (long m = 0; m < (1L << W); m++) for (int h0 = 0; h0 < W; h0++) {
            for (int i = 0; i < W; i++) c[i] = (m >> i) & 1;
            int h = h0, q = q0, t, halted = 0;
            runs++;
            for (t = 0; t < MAXT; t++) {
                memcpy(hist[t], c, W); hs[t] = h; qs[t] = q;
                int r = c[h];
                /* converse check for triggers fully inside the window */
                if (q == 2 && r == 0 && h >= 1 && c[h - 1] == 0) {
                    long xa = 0, xb = 0; int e = toks(c, h + 1, W - 1, 0, 0, &xa, &xb);
                    if (e == 1) { trigbad++;
                        /* simulate a copy: must halt within the window */
                        uint8_t d[64]; memcpy(d, c, W); int hh = h, qq = q, ok2 = 0;
                        for (int s = 0; s < 4 * W + 10; s++) { int rr = d[hh]; if (nx[qq][rr] < 0) { ok2 = 1; break; }
                            d[hh] = wr[qq][rr]; hh += mv[qq][rr]; qq = nx[qq][rr]; if (hh < 0 || hh >= W) break; }
                        if (!ok2) convviol++;
                    }
                    trig++;
                }
                if (nx[q][r] < 0) { halted = 1; break; }
                c[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
                if (h < 0 || h >= W) break;
            }
            if (!halted) continue;
            halts++;
            int t0 = -1;
            for (int s = t; s >= 0; s--) if (qs[s] <= 2) { t0 = s; break; }
            if (t0 < 0) { nost++; continue; }
            int z = hs[t0]; const uint8_t *cc = hist[t0];
            long xa = 0, xb = 0;
            if (qs[t0] == 2 && cc[z] == 0 && z >= 1 && cc[z - 1] == 0 && toks(cc, z + 1, W - 1, 0, 0, &xa, &xb) == 1) ok++;
            else { viol++; if (viol < 5) printf("VIOL q0=%c m=%lx h0=%d t0=%d q=%c z=%d\n", 'A' + q0, m, h0, t0, 'A' + qs[t0], z); }
        }
        printf("W=%d MAXT=%d runs %ld halting %ld trigger-confirmed %ld never-left-DEF %ld violations %ld | triggers-with-000 %ld not-halting %ld (all triggers %ld)\n",
               W, MAXT, runs, halts, ok, nost, viol, trigbad, convviol, trig);
        return 0;
    }
    return 1;
}
