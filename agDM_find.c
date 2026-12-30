/* agDM_find.c (agent DM, 2026-12-31): "first time a counted window appears" backward search, as agCZ_ind.c, but the
 * forbidden sets may be FAMILIES  P = pre (blk)^k suf, k >= 0 (one starred group), e.g. "0(11)*01.0" = 0 1^{2k} 0 1 ? 0.
 * '.' is a wildcard (matches any cell, also an unknown one). A family is violated at a configuration when for some k and
 * some start position every non-wildcard cell is KNOWN and equal (unknown cells are never assumed: sound).
 * Side R: no member strictly right of the head (start >= h+1). Side L: no member strictly left (end <= h-1).
 * Lower-case r/l: hypothesis (used at earlier times, not proved).
 * Start configurations: for every non-hypothesis family, every k in 0..KMAX, every state: the member written at h+1..
 * (R, created by a left move) or ending at h-1 (L, created by a right move), wildcards unknown.
 * A first violation at time t > D would give an alive branch of length D; t <= NSIM is excluded by direct simulation
 * from blank (NSIM must be >= D). Note: CLOSED covers members with k <= KMAX only; members with k > KMAX are not
 * proved by this run (they are excluded at earlier times, i.e. assumed, unless the family is checked for those k too).
 * Usage: agDM_find MACHINE D NSIM KMAX FILE [VERBOSE]   (env C0BLANK=1: also assume hypothesis (C0B) for F06:
 *   at every C0 step every cell strictly right of the head is 0; predecessor C0 steps with a known 1 to the right are pruned)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define N 512
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int nf, side[64], hyp[64]; static char pre[64][40], blk[64][40], suf[64][40]; static int lp[64], lb[64], ls[64];
static long alive, nodes; static int D, verbose, maxd, KMAX; static int c0blank; /* hypothesis (C0B): at every C0 step all cells right of the head are 0 */
static int8_t histc[128][N]; static int histq[128], histh[128];
static char member[64][N]; static int mlen;
static void build(int f, int k) { mlen = 0; for (int i = 0; i < lp[f]; i++) member[0][mlen++] = pre[f][i];
    for (int j = 0; j < k; j++) for (int i = 0; i < lb[f]; i++) member[0][mlen++] = blk[f][i];
    for (int i = 0; i < ls[f]; i++) member[0][mlen++] = suf[f][i]; }
static int matchat(const int8_t *c, int y, int f, int k) { /* member of family f with k blocks at start y, all known */
    int L = lp[f] + k * lb[f] + ls[f]; if (y < 0 || y + L > N) return 0; int p = y;
    for (int i = 0; i < lp[f]; i++, p++) { char ch = pre[f][i]; if (ch == '.') continue; if (c[p] != ch - '0') return 0; }
    for (int j = 0; j < k; j++) for (int i = 0; i < lb[f]; i++, p++) { char ch = blk[f][i]; if (ch == '.') continue; if (c[p] != ch - '0') return 0; }
    for (int i = 0; i < ls[f]; i++, p++) { char ch = suf[f][i]; if (ch == '.') continue; if (c[p] != ch - '0') return 0; }
    return 1; }
static int viol(const int8_t *c, int h) {
    for (int f = 0; f < nf; f++) for (int k = 0; ; k++) {
        int L = lp[f] + k * lb[f] + ls[f]; if (L > N) break;
        if (side[f] > 0) { for (int y = h + 1; y + L <= N; y++) if (matchat(c, y, f, k)) return 1; }
        else { for (int e = h - 1; e - L + 1 >= 0; e--) if (matchat(c, e - L + 1, f, k)) return 1; }
        if (lb[f] == 0) break;
    }
    return 0; }
static void dump(int depth) {
    for (int j = depth; j >= 0; j--) { printf("   t-%d %c: ", j, 'A' + histq[j]);
        int lo = N, hi = -1; for (int i = 0; i < N; i++) if (histc[j][i] >= 0 || i == histh[j]) { if (i < lo) lo = i; if (i > hi) hi = i; }
        for (int i = lo; i <= hi; i++) { if (i == histh[j]) putchar('['); putchar(histc[j][i] < 0 ? '.' : '0' + histc[j][i]); if (i == histh[j]) putchar(']'); }
        putchar('\n'); } }
static void dfs(int q, int h, int8_t *c, int depth, int firstdir) {
    nodes++; if (depth > maxd) maxd = depth;
    memcpy(histc[depth], c, N); histq[depth] = q; histh[depth] = h;
    if (depth == D) { if (alive < verbose) { printf("  ALIVE branch:\n"); dump(depth); } alive++; return; }
    int8_t pc[N];
    for (int q2 = 0; q2 < 6; q2++) for (int r = 0; r < 2; r++) {
        if (HL[q2][r] || NX[q2][r] != q) continue;
        int d = MV[q2][r]; if (firstdir && d != firstdir) continue;
        int h2 = h - d; if (h2 < 2 || h2 > N - 3) continue;
        if (c[h2] >= 0 && c[h2] != W[q2][r]) continue;
        memcpy(pc, c, N); pc[h2] = r;
        if (c0blank && q2 == 2 && r == 0) { int one = 0; for (int i = h2 + 1; i < N; i++) if (pc[i] == 1) one = 1; if (one) continue; }
        if (viol(pc, h2)) continue;
        dfs(q2, h2, pc, depth + 1, 0); } }
static void parse(const char *s, int f) { const char *a = strchr(s, '('), *b = strchr(s, ')');
    if (!a) { strcpy(pre[f], s); blk[f][0] = 0; suf[f][0] = 0; }
    else { memcpy(pre[f], s, a - s); pre[f][a - s] = 0; memcpy(blk[f], a + 1, b - a - 1); blk[f][b - a - 1] = 0; strcpy(suf[f], b + 2); }
    lp[f] = strlen(pre[f]); lb[f] = strlen(blk[f]); ls[f] = strlen(suf[f]); }
int main(int argc, char **argv) {
    if (argc < 6) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { HL[q][r] = 1; continue; } W[q][r] = p[0] - '0'; MV[q][r] = p[1] == 'R' ? 1 : -1; NX[q][r] = p[2] - 'A'; }
    D = atoi(argv[2]); long nsim = atol(argv[3]); KMAX = atoi(argv[4]); verbose = argc > 6 ? atoi(argv[6]) : 0; c0blank = getenv("C0BLANK") != 0;
    if (D >= 128) return 1;
    FILE *fp = fopen(argv[5], "r"); char sd[8], w[64];
    while (fscanf(fp, "%7s %63s", sd, w) == 2) { side[nf] = (sd[0] == 'R' || sd[0] == 'r') ? 1 : -1; hyp[nf] = (sd[0] == 'r' || sd[0] == 'l'); parse(w, nf); nf++; }
    { /* direct simulation from blank, windows within +-200 of the head (tape width stays far below this for t <= nsim) */
        static int8_t tp[1 << 14]; int h = 1 << 13, q = 0; long bad = -1; int8_t win[N];
        for (long t = 0; t <= nsim && bad < 0; t++) {
            for (int i = 0; i < N; i++) win[i] = tp[h - N / 2 + i];
            if (viol(win, N / 2)) { bad = t; printf("SIM: violation at t=%ld\n", t); break; }
            int r = tp[h]; if (HL[q][r]) { printf("SIM halts\n"); break; }
            tp[h] = W[q][r]; h += MV[q][r]; q = NX[q][r]; }
        if (bad < 0) printf("SIM: no violation for t <= %ld\n", nsim); }
    int8_t c[N]; long tot = 0;
    for (int f = 0; f < nf; f++) { if (hyp[f]) continue;
        for (int k = 0; k <= (lb[f] ? KMAX : 0); k++) { build(f, k);
            for (int q = 0; q < 6; q++) { memset(c, -1, N); int h = N / 2;
                for (int i = 0; i < mlen; i++) { char ch = member[0][i]; int pos = side[f] > 0 ? h + 1 + i : h - mlen + i; c[pos] = ch == '.' ? -1 : ch - '0'; }
                alive = 0; nodes = 0; maxd = 0;
                dfs(q, h, c, 0, side[f] > 0 ? -1 : 1);
                if (alive || verbose < 0) printf("%c %s%s%s%s%s k=%d state %c: alive %ld nodes %ld maxdepth %d\n", side[f] > 0 ? 'R' : 'L', pre[f], lb[f] ? "(" : "", blk[f], lb[f] ? ")*" : "", suf[f], k, 'A' + q, alive, nodes, maxd);
                tot += alive; } } }
    printf(tot ? "OPEN: %ld alive branches at depth %d\n" : "CLOSED: every branch dies within depth %ld\n", tot ? tot : (long)D, D);
    return 0; }
