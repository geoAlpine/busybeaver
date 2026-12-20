/* agCJ_epoch.c (agent CJ, 2026-12-20): the epoch map of F09-like machines on bit strings.
 * A CANONICAL configuration is: state C, every cell left of the head is 0, and the tape from the head is
 *     0 0 (1 b_1)(1 b_2)...(1 b_m)   then blank,   with b_m = 1.
 * We write it as the bit string W = b_1 ... b_{m-1} (b_m = 1 is the end marker), '.' for 0 and '1' for 1.
 *   ./_build/agCJ_epoch SPEC N MAXOUT [W]     from W (or from the blank tape if W is absent), run at most N steps and
 *                                             print every canonical configuration met:  "step W"  (at most MAXOUT lines).
 *   ./_build/agCJ_epoch SPEC N K -            read W strings from stdin; for each print the next K canonical
 *                                             configurations after the start ("<k> <step> W"), or HALT / LIMIT.
 * A canonical configuration can only occur with the head at the leftmost nonzero region, so the pattern is tested only
 * when the state is C and no 1 lies left of the head (a running count).
 * env START_STATE=X: start the blank tape in state X (used for F02/F03/F11 = F09's table mirrored, other start states). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2], D[6][2], S[6][2], H[6][2];
static long span = 1L << 24;
static unsigned char *t;
static char out[1 << 22];
static char buf[1 << 22];
/* returns 1 and fills out if canonical. lo1 = leftmost 1 cell (>= p), hi = rightmost visited */
static int canon(long p, long hi) {
    if (t[p] != 0 || t[p + 1] != 0) return 0;
    long r = hi; while (r > p && t[r] == 0) r--;          /* last 1 */
    long len = r - (p + 2) + 1; if (len < 2 || len % 2) return 0;
    long m = 0;
    for (long x = p + 2; x <= r; x += 2) { if (t[x] != 1) return 0; out[m++] = t[x + 1] ? '1' : '.'; }
    if (out[m - 1] != '1') return 0;
    out[m - 1] = 0; return 1;
}
static int build;
static long long run(long long N, long long maxout, int mode, long kk) {
    long p = span, lo = p, hi = p; int q = getenv("START_STATE") ? getenv("START_STATE")[0] - 'A' : 0;   /* blank-tape start state (default A) */
    (void)lo;
    memset(t, 0, 2 * span);
    if (build) { /* build from W */
        memset(t, 0, 2 * span); long x = span; t[x++] = 0; t[x++] = 0;
        for (char *c = buf; *c && *c != '\n'; c++) { t[x++] = 1; t[x++] = *c == '1'; }
        t[x++] = 1; t[x++] = 1; hi = x - 1; q = 2; /* state C */
    }
    long nleft = 0; /* number of 1 cells left of the head */
    long long np = 0;
    for (long long i = 1; i <= N; i++) {
        int x = t[p]; if (H[q][x]) { printf(mode ? "HALT %lld\n" : "HALT %lld\n", i); return -1; }
        int w = W[q][x]; t[p] = w;
        if (D[q][x] > 0) nleft += w; else nleft -= t[p - 1];
        p += D[q][x]; q = S[q][x]; if (p > hi) hi = p;
        if (p < 4 || p > 2 * span - 4) { printf("OVF %lld\n", i); return -1; }
        if (q == 2 && nleft == 0) {
            if (canon(p, hi)) {
                if (mode) printf("%lld %lld %s\n", ++np, i, out); else { printf("%lld %s\n", i, out); ++np; }
                fflush(stdout);
                if (np >= (mode ? kk : maxout)) return i;
            }
        }
    }
    if (mode) printf("LIMIT %lld\n", N);
    return 0;
}
int main(int c, char **v) {
    if (c < 4) { fprintf(stderr, "usage\n"); return 2; }
    const char *s = v[1]; long long N = atoll(v[2]); long long K = atoll(v[3]);
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    t = calloc(2 * span, 1);
    if (c > 4 && !strcmp(v[4], "-")) {
        build = 1;
        while (fgets(buf, sizeof buf, stdin)) { buf[strcspn(buf, "\n")] = 0; if (!buf[0]) strcpy(buf, ""); printf("# %s\n", buf); run(N, 0, 1, K); }
        return 0;
    }
    buf[0] = 0; if (c > 4) { strcpy(buf, v[4]); build = 1; }
    run(N, K, 0, 0);
    return 0;
}
