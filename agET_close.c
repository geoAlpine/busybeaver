/* agET_close.c (agent ET, 2026-12-31; words of length <= 63): greatest-fixed-point search for a finite set of words that is closed under the
 * first-appearance backward analysis (written from scratch; same method as agCZ_ind.c, independent code).
 *
 * Claim for a set S = S_R u S_L (words in tape order, each containing a 1 for S_R / a 0 for S_L... see below):
 *   no word of S_R is ever a window strictly right of the head (first cell >= h+1),
 *   no word of S_L is ever a window strictly left of the head (last cell <= h-1).
 * Proof scheme: let t be the first time some word of S is present on its side.  t > 0 (checked: blank tape at t = 0).
 * A window becomes strictly right only by a left move from its first cell y (the cell just written); strictly left
 * only by a right move from its last cell.  So at time t: head h, word at h+1.. (R) or ..h-1 (L), and step t-1 moved
 * left (R) / right (L).  We enumerate every backward history: predecessor (q2,r) with NX[q2][r] = q and move d, head
 * h2 = h - d, the cell h2 must currently hold W[q2][r] (or be unknown), and before the step it held r.  Cells never
 * visited by the backward history keep their (unknown) values.  At every time < t no word of S is present on its side
 * among fully known windows (minimality).  A branch dies when no predecessor survives.  If every branch dies within
 * depth D, every first violation has t <= D, and times t <= NSIM (NSIM >= D) are checked by simulating from blank.
 * Only known cells are ever matched, so the enumeration over-approximates the real history (sound).
 *
 * Fixed-point mode: words whose tree has a branch alive at depth D (or exceeds the node budget) are dropped, and
 * the remaining words are re-checked, until nothing changes.  The final set is closed (every tree dies using only
 * final-set words), so it is unconditionally never present (given the simulation for t <= D).
 *
 * Usage: agET_close MACHINE D NODEMAX NSIM WORDFILE [VERB]
 *   WORDFILE: lines "R word" / "L word"; lower-case "r"/"l" = HYPOTHESIS words (used, never checked: result conditional).  VERB>0: print first alive branch of each dropped word.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define N 640
#define MAXW 20000
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int nw, wside[MAXW], wlen[MAXW], act[MAXW], hyp[MAXW]; static char wtxt[MAXW][72]; static uint64_t wbits[MAXW];
static int D, verb; static long nodemax, nodes; static int alive, maxlen;
/* hash set of active words: key = side, len, bits */
#define HS (1 << 16)
/* key = (side, len, bits); bits of a word of length <= 63 with a leading 1 marker bit at position len */
static uint64_t hk[HS], hs2[HS]; static int hused[HS];
typedef struct { uint64_t a, b; } K2;
static K2 mk(int side, int len, uint64_t b) { K2 k; k.a = b | (1ull << len); k.b = side > 0; return k; }
static uint32_t hf(K2 k) { return (uint32_t)(((k.a ^ (k.b * 0xC2B2AE3D27D4EB4Full)) * 0x9E3779B97F4A7C15ull) >> 48); }
static void hclear(void) { memset(hused, 0, sizeof hused); }
static void hadd(K2 k) { uint32_t x = hf(k); while (hused[x] && !(hk[x] == k.a && hs2[x] == k.b)) x = (x + 1) & (HS - 1); hk[x] = k.a; hs2[x] = k.b; hused[x] = 1; }
static int hhas(K2 k) { uint32_t x = hf(k); while (hused[x]) { if (hk[x] == k.a && hs2[x] == k.b) return 1; x = (x + 1) & (HS - 1); } return 0; }
static int8_t hc[1200][N]; static int hq[400], hh[400];
/* 1 if some fully known window strictly right of h is an active R word, or strictly left an active L word */
static int bad(const int8_t *c, int h) {
    for (int y = h + 1; y < N; y++) { uint64_t b = 0; for (int L = 1; L <= maxlen && y + L - 1 < N; L++) { int v = c[y + L - 1]; if (v < 0) break; b = b << 1 | v; if (hhas(mk(1, L, b))) return 1; } }
    for (int y = 0; y <= h - 1; y++) { uint64_t b = 0; for (int L = 1; L <= maxlen && y + L - 1 <= h - 1; L++) { int v = c[y + L - 1]; if (v < 0) break; b = b << 1 | v; if (hhas(mk(-1, L, b))) return 1; } }
    return 0;
}
static void pr(const int8_t *c, int h, int q) {
    int lo = N, hi = -1; for (int i = 0; i < N; i++) if (c[i] >= 0 || i == h) { if (i < lo) lo = i; if (i > hi) hi = i; }
    printf("%c%+4d ", 'A' + q, h - N / 2);
    for (int i = lo; i <= hi; i++) { if (i == h) putchar('['); putchar(c[i] < 0 ? '.' : '0' + c[i]); if (i == h) putchar(']'); }
    putchar('\n');
}
static void dfs(int q, int h, int8_t *c, int depth, int firstdir) {
    if (alive) return;
    nodes++; if (nodes > nodemax) { alive = 2; return; }
    memcpy(hc[depth], c, N); hq[depth] = q; hh[depth] = h;
    if (depth == D) { alive = 1; return; }
    int8_t pc[N];
    for (int q2 = 0; q2 < 6 && !alive; q2++) for (int r = 0; r < 2 && !alive; r++) {
        if (HL[q2][r] || NX[q2][r] != q) continue;
        int d = MV[q2][r]; if (firstdir && d != firstdir) continue;
        int h2 = h - d;
        if (h2 < 1 || h2 > N - 2) { alive = 3; return; }   /* ran off the work array: treat as open */
        if (c[h2] >= 0 && c[h2] != W[q2][r]) continue;      /* the step would have written another value */
        memcpy(pc, c, N); pc[h2] = r;
        if (bad(pc, h2)) continue;                           /* minimality */
        dfs(q2, h2, pc, depth + 1, 0);
    }
}
int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage\n"); return 1; }
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { HL[q][r] = 1; continue; }
        W[q][r] = p[0] - '0'; MV[q][r] = p[1] == 'R' ? 1 : -1; NX[q][r] = p[2] - 'A';
    }
    D = atoi(argv[2]); nodemax = atol(argv[3]); long nsim = atol(argv[4]); verb = argc > 6 ? atoi(argv[6]) : 0;
    FILE *f = fopen(argv[5], "r"); char sd[8], w[64];
    while (nw < MAXW && fscanf(f, "%7s %63s", sd, w) == 2) {
        int L = strlen(w); if (L > 63) continue;
        wside[nw] = (sd[0] == 'R' || sd[0] == 'r') ? 1 : -1; hyp[nw] = (sd[0] == 'r' || sd[0] == 'l'); strcpy(wtxt[nw], w); wlen[nw] = L; uint64_t b = 0; for (int i = 0; i < L; i++) b = b << 1 | (w[i] - '0');
        wbits[nw] = b; act[nw] = 1; if (L > maxlen) maxlen = L; nw++;
    }
    /* blank tape at t = 0: R words need a 1 (window of blank cells is all 0); L words likewise */
    for (int k = 0; k < nw; k++) if (!strchr(wtxt[k], '1')) { act[k] = 0; printf("drop %c %s: all-zero word is present at t = 0\n", wside[k] > 0 ? 'R' : 'L', wtxt[k]); }
    int round = 0, changed = 1;
    while (changed) {
        changed = 0; round++;
        hclear(); for (int k = 0; k < nw; k++) if (act[k]) hadd(mk(wside[k], wlen[k], wbits[k]));
        int ndrop = 0;
        for (int k = 0; k < nw; k++) if (act[k] && !hyp[k]) {
            int8_t c[N]; long totn = 0; int open = 0;
            for (int q = 0; q < 6 && !open; q++) {
                memset(c, -1, N); int h = N / 2;
                for (int i = 0; i < wlen[k]; i++) c[wside[k] > 0 ? h + 1 + i : h - wlen[k] + i] = wtxt[k][i] - '0';
                alive = 0; nodes = 0;
                dfs(q, h, c, 0, wside[k] > 0 ? -1 : 1);
                totn += nodes;
                if (alive) {
                    open = alive;
                    if (verb > 0) { printf("OPEN %c %s (state %c at t, reason %d): branch, oldest first\n", wside[k] > 0 ? 'R' : 'L', wtxt[k], 'A' + q, alive);
                        if (alive == 1) for (int j = D; j >= 0; j--) { printf("   t-%-3d ", j); pr(hc[j], hh[j], hq[j]); } }
                }
            }
            if (open) { act[k] = 0; changed = 1; ndrop++; }
            else if (verb > 1) printf("closed %c %s nodes %ld\n", wside[k] > 0 ? 'R' : 'L', wtxt[k], totn);
        }
        int na = 0; for (int k = 0; k < nw; k++) na += act[k];
        printf("round %d: dropped %d, active %d\n", round, ndrop, na); fflush(stdout);
    }
    /* simulation from blank: no active word on its side for t <= nsim */
    {
        hclear(); for (int k = 0; k < nw; k++) if (act[k]) hadd(mk(wside[k], wlen[k], wbits[k]));
        static int8_t tp[1 << 20]; int h = 1 << 19, q = 0, lo = h, hi = h; long t; int viol = 0;
        for (t = 0; t <= nsim; t++) {
            /* only new windows need checking (counting principle), but check a band fully every step for safety:
               windows inside [lo - maxlen, hi + maxlen] */
            int a = lo - maxlen - 1, b = hi + maxlen + 1;
            for (int y = h + 1; y <= b && !viol; y++) { uint64_t x = 0; for (int L = 1; L <= maxlen; L++) { x = x << 1 | tp[y + L - 1]; if (hhas(mk(1, L, x))) { viol = 1; printf("SIM violation R at t=%ld\n", t); break; } } }
            for (int y = a; y <= h - 1 && !viol; y++) { uint64_t x = 0; for (int L = 1; L <= maxlen && y + L - 1 <= h - 1; L++) { x = x << 1 | tp[y + L - 1]; if (hhas(mk(-1, L, x))) { viol = 1; printf("SIM violation L at t=%ld\n", t); break; } } }
            if (viol) break;
            int r = tp[h]; if (HL[q][r]) { printf("SIM halts at %ld\n", t); break; }
            tp[h] = W[q][r]; h += MV[q][r]; q = NX[q][r]; if (h < lo) lo = h; if (h > hi) hi = h;
            if (h < 100 || h > (1 << 20) - 100) { printf("SIM tape overflow\n"); break; }
        }
        if (!viol) printf("SIM: final set absent for t <= %ld\n", nsim);
    }
    printf("FINAL SET (closed at depth %d):\n", D);
    for (int k = 0; k < nw; k++) if (act[k]) printf("%c %s\n", hyp[k] ? (wside[k] > 0 ? 'r' : 'l') : (wside[k] > 0 ? 'R' : 'L'), wtxt[k]);
    return 0;
}
