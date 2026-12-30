/* agDN_tree.c (agent DN, 2026-12-31): copy of agCZ_ind.c (agent CZ) with one change: VERBOSE = -1 prints the whole
 * backward tree (every predecessor tried, with the reason a branch dies). Logic otherwise unchanged. */
/* agCZ_ind.c (agent CZ, 2026-12-20): mechanical "first time a bad window becomes counted" check.
 * Claim checked: for every step t of a run, no window strictly right of the head (start y >= h+1) is a word of S_R,
 * and no window strictly left of the head (end <= h-1) is a word of S_L.
 * Method: suppose t is the first violating time. Then a new window was created at t: by a left move (S_R, window
 * starting at h+1) or a right move (S_L, window ending at h-1). Search backwards from the partial configuration at
 * time t, generating every predecessor step allowed by the table; at every earlier time both invariants hold on the
 * cells that are known. A branch dies when no predecessor is consistent. If every branch dies within depth D, no first
 * violation at time t > D exists; times t <= D (indeed t <= NSIM) are checked by direct simulation from blank.
 * Unknown cells are never assumed, so the search over-approximates the real history (sound).
 * Usage: agCZ_ind MACHINE D NSIM WORDFILE [VERBOSE]
 *   WORDFILE lines: "R 01100" or "L 1001"  (words in tape order, left to right).
 *   Lower-case "r"/"l": a HYPOTHESIS word: used as an invariant at earlier times but not proved (the result is then
 *   conditional: if the hypothesis words never occur, neither do the others).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define N 512
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int nw, side[256], wl[256], hyp[256], maxd; static char wd[256][40];
static long alive, nodes; static int D, verbose;
static int8_t histc[64][N]; static int histq[64], histh[64];

static int viol(const int8_t *c, int h) {  /* 1 if a fully known forbidden window exists strictly on its side */
    for (int k = 0; k < nw; k++) {
        int L = wl[k];
        if (side[k] > 0) { for (int y = h + 1; y + L <= N; y++) { int ok = 1; for (int i = 0; i < L && ok; i++) if (c[y + i] != wd[k][i] - '0') ok = 0; if (ok) return 1; } }
        else { for (int e = h - 1; e - L + 1 >= 0; e--) { int ok = 1; for (int i = 0; i < L && ok; i++) if (c[e - L + 1 + i] != wd[k][i] - '0') ok = 0; if (ok) return 1; } }
    }
    return 0;
}
static void dump(int depth) {
    for (int j = depth; j >= 0; j--) {
        printf("   t-%d %c: ", j, 'A' + histq[j]);
        int lo = N, hi = -1; for (int i = 0; i < N; i++) if (histc[j][i] >= 0 || i == histh[j]) { if (i < lo) lo = i; if (i > hi) hi = i; }
        for (int i = lo; i <= hi; i++) { if (i == histh[j]) putchar('['); putchar(histc[j][i] < 0 ? '.' : '0' + histc[j][i]); if (i == histh[j]) putchar(']'); }
        putchar('\n');
    }
}
static void show(const int8_t *c,int h,int q){int lo=N,hi=-1;for(int i=0;i<N;i++)if(c[i]>=0||i==h){if(i<lo)lo=i;if(i>hi)hi=i;}
 printf("%c ", 'A'+q); for(int i=lo;i<=hi;i++){if(i==h)putchar('[');putchar(c[i]<0?'.':'0'+c[i]);if(i==h)putchar(']');} printf("  (cells %+d..%+d)\n",lo-N/2,hi-N/2);}
static void dfs(int q, int h, int8_t *c, int depth, int firstdir) {
    nodes++; if (depth > maxd) maxd = depth;
    memcpy(histc[depth], c, N); histq[depth] = q; histh[depth] = h;
    if (depth == D) { if (alive < verbose) { printf("  ALIVE branch:\n"); dump(depth); } alive++; return; }
    int8_t pc[N];
    for (int q2 = 0; q2 < 6; q2++) for (int r = 0; r < 2; r++) {
        if (HL[q2][r] || NX[q2][r] != q) continue;
        int d = MV[q2][r]; if (firstdir && d != firstdir) continue;
        int h2 = h - d; if (h2 < 2 || h2 > N - 3) continue;
        if (verbose<0) { printf("%*s%c%d@%+d: ", 2*depth+2, "", 'A'+q2, r, h2-N/2); }
        if (c[h2] >= 0 && c[h2] != W[q2][r]) { if (verbose<0) printf("DEAD writes %d, cell must be %d\n", W[q2][r], c[h2]); continue; }
        memcpy(pc, c, N); pc[h2] = r;
        if (viol(pc, h2)) { if (verbose<0) { printf("DEAD forbidden window: "); show(pc,h2,q2);} continue; }
        if (verbose<0) show(pc,h2,q2);
        dfs(q2, h2, pc, depth + 1, 0);
    }
}
int main(int argc, char **argv) {
    if (argc < 5) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { HL[q][r] = 1; continue; }
        W[q][r] = p[0] - '0'; MV[q][r] = p[1] == 'R' ? 1 : -1; NX[q][r] = p[2] - 'A';
    }
    D = atoi(argv[2]); long nsim = atol(argv[3]); verbose = argc > 5 ? atoi(argv[5]) : 0;
    FILE *f = fopen(argv[4], "r"); char sd[8], w[64];
    while (fscanf(f, "%7s %63s", sd, w) == 2) { side[nw] = (sd[0] == 'R' || sd[0] == 'r') ? 1 : -1; hyp[nw] = (sd[0] == 'r' || sd[0] == 'l'); strcpy(wd[nw], w); wl[nw] = strlen(w); nw++; }
    /* direct simulation from blank: invariants hold for t <= nsim (windows over a 2*4096 band, blank = 0) */
    {
        static int8_t tp[1 << 16]; int h = 1 << 15, q = 0; long bad = -1;
        for (long t = 0; t <= nsim; t++) {
            for (int k = 0; k < nw && bad < 0; k++) {
                int L = wl[k];
                for (int y = h - 4096; y <= h + 4096 && bad < 0; y++) {
                    if (side[k] > 0 && y < h + 1) continue;
                    if (side[k] < 0 && y + L - 1 > h - 1) continue;
                    int ok = 1; for (int i = 0; i < L && ok; i++) if (tp[y + i] != wd[k][i] - '0') ok = 0;
                    if (ok) { bad = t; printf("SIM: violation of %c %s at t=%ld\n", side[k] > 0 ? 'R' : 'L', wd[k], t); }
                }
            }
            if (bad >= 0) break;
            int r = tp[h]; if (HL[q][r]) { printf("SIM halts\n"); break; }
            tp[h] = W[q][r]; h += MV[q][r]; q = NX[q][r];
        }
        if (bad < 0) printf("SIM: invariants hold for t <= %ld\n", nsim);
    }
    int8_t c[N]; long tot = 0;
    for (int k = 0; k < nw; k++) for (int q = 0; q < 6; q++) {
        if (hyp[k]) continue;
        memset(c, -1, N); int h = N / 2;
        if (side[k] > 0) for (int i = 0; i < wl[k]; i++) c[h + 1 + i] = wd[k][i] - '0';
        else for (int i = 0; i < wl[k]; i++) c[h - wl[k] + i] = wd[k][i] - '0';
        alive = 0; nodes = 0; maxd = 0;
        dfs(q, h, c, 0, side[k] > 0 ? -1 : 1);
        printf("%c %s state %c: alive %ld nodes %ld maxdepth %d\n", side[k] > 0 ? 'R' : 'L', wd[k], 'A' + q, alive, nodes, maxd);
        tot += alive;
    }
    printf(tot ? "OPEN: %ld alive branches at depth %d\n" : "CLOSED: every branch dies within depth %ld\n", tot ? tot : (long)D, D);
    return 0;
}
