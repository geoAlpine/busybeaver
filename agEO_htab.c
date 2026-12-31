/* EO: cell-level test of AGEK 4.3 (H preservation by M's 9 rules), written from AGEJ 1.1/1.2 windows, independent of agEJ_rules.c.
 * L = cells a[0..n-1], a[0] bottom, infinite blank (0) below; top = a[n-1].  Random L satisfying H, random event type,
 * apply the rule chosen by AGEJ 1.2 at the cell level, check H after, compare with EK's predicted exceptions (alpha,beta,gamma). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXC 4096
#define INF 1000000000L
static unsigned long long rs = 88172645463325252ULL;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int rr(int a, int b) { return a + (int)(rnd() % (unsigned)(b - a + 1)); }
static char a[MAXC]; static int n;
/* runs from top: bit[i], len[i]; the bottom 0-run that reaches index 0 (or the blank) has len INF */
static int rb[MAXC], nr; static long rl[MAXC];
static void runs(void) {
    nr = 0; int i = n - 1;
    while (i >= 0) { int b = a[i], c = 0; while (i >= 0 && a[i] == b) { c++; i--; }
        rb[nr] = b; rl[nr] = (b == 0 && i < 0) ? INF : c; nr++; }
    if (nr == 0 || rb[nr - 1] == 1) { rb[nr] = 0; rl[nr] = INF; nr++; }
}
static int H(void) { /* 1 if H holds */
    runs();
    for (int d = 1; d < nr; d++) if (rb[d] == 1) {
        if (rl[d] % 3 == 1) return 0;
        if (rl[d] % 3 == 2 && rl[d - 1] < 3) return 0;
    }
    return 1;
}
static void push(int b, int k) { for (int i = 0; i < k; i++) a[n++] = (char)b; }
static int ones_below(int p) { int c = 0; while (p - 1 - c >= 0 && a[p - 1 - c] == 1) c++; return c; }
static long zeros_below(int p) { int c = 0; while (p - 1 - c >= 0 && a[p - 1 - c] == 0) c++; return (p - c == 0) ? INF : c; }
/* strip blocks 1110 (preceded by 0 or blank) from boundary p; returns new p, s in *s */
static int strip(int p, int *s) { *s = 0;
    while (p >= 4 && a[p-4]==1 && a[p-3]==1 && a[p-2]==1 && a[p-1]==0 && (p - 5 < 0 || a[p-5]==0)) { p -= 4; (*s)++; }
    return p; }
enum { MI, MII1, MII0, EXT, CUT, D1EP, RB4, RB3SS, RB3C4S, XS, NRULE };
static const char *nm[] = {"MAC_I","MAC_II1","MAC_II0","EXT","CUT","D1EP","RB4","RB3SS","RB3C4S","X"};
static long x1; static long cnt[NRULE], brk[NRULE], pred[NRULE], mis[NRULE], cov[16];
/* frame removal used by CUT and RB3SS: from boundary p with a 0-run of length z (>=2) below, remove 2 zeros */
static int do_frame_cut(int p, long z) { if (z >= INF) return 0; return p - 2; }
int main(int argc, char **argv) {
    long T = argc > 1 ? atol(argv[1]) : 1000000; if (argc > 2) rs = strtoull(argv[2], 0, 10);
    for (long t = 0; t < T; t++) {
        /* random L from tokens */
        n = 0; int nt = rr(0, 9);
        for (int i = 0; i < nt; i++) { int ty = rr(0, 4);
            if (ty == 0) push(1, rr(1, 10)); else if (ty <= 2) push(0, rr(1, 7));
            else { int s = rr(1, 3); for (int q = 0; q < s; q++) { push(1, 3); push(0, 1); } } }
        if (!H()) { t--; continue; }
        runs(); int nr0 = nr; int b0[64]; long l0[64]; for (int i = 0; i < nr0 && i < 64; i++) { b0[i] = rb[i]; l0[i] = rl[i]; }
        int ev = rr(0, 2), rule = XS, pr = 0, k = 0, rblank = rr(0, 1), tag = -1;
        if (ev == 0) { /* MAC_I */
            k = rr(1, 8); rule = MI; long j = (b0[0] == 1) ? l0[0] : 0;
            pr = (j % 3 == 1 && k >= 2) || (j % 3 == 2 && (k == 2 || k == 3));
            if (pr) tag = (j % 3 == 1) ? 0 : 1;
            push(1, 3); push(0, k - 1);
        } else if (ev == 1) { /* RA */
            if (n > 0 && a[n - 1] == 1) {
                if (rblank && n >= 5 && a[n-5]==1 && a[n-4]==0 && a[n-3]==1 && a[n-2]==1 && a[n-1]==1) { rule = EXT; n -= 5; }
            } else {
                int s, p = strip(n, &s); long z = zeros_below(p);
                if (z >= 2) { rule = CUT; long c = (z < INF) ? ones_below(p - (int)z) : 0;
                    pr = (z == 3 || z == 4) && c % 3 == 2; if (pr) tag = 2; n = do_frame_cut(p, z); }
                else { int q = p - 1; int e = ones_below(q);
                    if (e == 3) { fprintf(stderr, "strip bug\n"); return 1; }
                    if (e >= 4) { rule = D1EP; n = q - 4; push(0, 3); } }
            }
        } else { /* R starts with 1 */
            int j = ones_below(n); long z = zeros_below(n - j);
            if (z == 1) { rule = MII1; n -= j + 2; }
            else if (z >= 3) { rule = MII0; long c = (z < INF) ? ones_below(n - j - (int)z) : 0;
                pr = c % 3 == 2 && (z == 4 || z == 5 || (z == 3 && j <= 1)); if (pr) tag = (z == 3) ? 3 : 4;
                n -= j + 3; if (n < 0) n = 0; push(1, 3); push(0, j + 1); }
            else { int b = n - j - 2; int f = ones_below(b);
                if (f >= 4) { rule = RB4; n = b - 4; push(0, 3); }
                else if (f == 3) { int s, p = strip(b - 3, &s); long z2 = zeros_below(p);
                    if (z2 >= 2) { rule = RB3SS; long c = (z2 < INF) ? ones_below(p - (int)z2) : 0;
                        pr = (z2 == 3 || z2 == 4) && c % 3 == 2; if (pr) tag = 5; n = do_frame_cut(p, z2); }
                    else { int q = p - 1; int e = ones_below(q);
                        if (e == 3) { fprintf(stderr, "strip bug2\n"); return 1; }
                        if (e >= 4) { rule = RB3C4S; n = q - 4; push(0, 3); } } }
            }
        }
        if (rule == XS) { cnt[XS]++; if (!(ev == 1 && b0[0] == 1)) x1++; continue; }
        int ok = H(); cnt[rule]++; if (!ok) brk[rule]++; if (pr) pred[rule]++; if (tag >= 0 && !ok) cov[tag]++;
        if (ok == pr) { mis[rule]++;
            if (mis[rule] <= 3) { printf("MISMATCH %s pred=%d broke=%d k=%d  before(top first):", nm[rule], pr, !ok, k);
                for (int i = 0; i < nr0 && i < 12; i++) printf(" %c%ld", b0[i] ? 'a' : '.', l0[i] >= INF ? -1 : l0[i]); printf("\n"); } }
    }
    for (int r = 0; r < NRULE; r++) printf("%-8s applied %8ld  broke %7ld  predicted %7ld  mismatch %ld\n", nm[r], cnt[r], brk[r], pred[r], mis[r]);
    printf("coverage of broken cases: alpha(j=1) %ld alpha(j=2) %ld gamma-CUT %ld beta(z=3) %ld beta(z=4,5) %ld gamma-RB3SS %ld\n", cov[0], cov[1], cov[2], cov[3], cov[4], cov[5]);
    printf("X1 under H (should be 0 by Lemma EK-1): %ld\n", x1);
    return 0;
}
