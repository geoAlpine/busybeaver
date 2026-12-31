/* agEP_hstar.c (agent EP, 2026-12-31): cell-level random test of the one-step table for the strengthened property H*
 * (AGEP Lemma EP-3), written from the rule windows of AGEJ 1.1 / case split 1.2, independent of agEJ_rules.c.
 *   H*: (S1) no 1-run of L at depth >= 1 has length = 1 (mod 3);
 *       (S2) every 1-run of L at depth >= 1 with length = 2 (mod 3) lies directly under a 0-run whose length is
 *            = 0 (mod 3) and >= 3.
 *   Premise P0 (Lemma EP-1): at a MAC_I event a top 1-run of L has length = 0 (mod 3).
 * Predicted exceptions (H* before, H* fails after):
 *   (beta*)  MAC_II0 with z = 3 (finite), the 1-run c under the 0^3 has c = 2 (mod 3), and j != 2 (mod 3);
 *   (gamma*) CUT or RB3SS whose frame (the 0-run that loses two zeros) lies directly on a 1-run = 2 (mod 3).
 * Also checked: no X1 from an H* configuration; every face read by D1EP/RB4/RB3C4S is = 0 (mod 3) and >= 6.
 * L = cells a[0..n-1], a[0] bottom, blank (0) below a[0]; top = a[n-1].
 * usage: agEP_hstar NTRIALS SEED                                                                                  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXC 8192
#define INF 1000000000L
static unsigned long long rs;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int rr(int a, int b) { return a + (int)(rnd() % (unsigned)(b - a + 1)); }
static char a[MAXC]; static int n;
static int rb[MAXC], nr; static long rl[MAXC];     /* runs from the top: rb[0], rl[0] is the top run */
static void runs(void) {
    nr = 0; int i = n - 1;
    while (i >= 0) { int b = a[i], c = 0; while (i >= 0 && a[i] == b) { c++; i--; } rb[nr] = b; rl[nr] = (b == 0 && i < 0) ? INF : c; nr++; }
    if (nr == 0 || rb[nr - 1] == 1) { rb[nr] = 0; rl[nr] = INF; nr++; }
}
static int Hstar(void) {
    runs();
    for (int d = 1; d < nr; d++) if (rb[d] == 1) {
        if (rl[d] % 3 == 1) return 0;
        if (rl[d] % 3 == 2 && !(rl[d - 1] < INF && rl[d - 1] % 3 == 0 && rl[d - 1] >= 3)) return 0;
    }
    return 1;
}
static void push(int b, int k) { for (int i = 0; i < k; i++) a[n++] = (char)b; }
static void pop(int k) { n -= k; if (n < 0) { fprintf(stderr, "pop below bottom\n"); exit(1); } }
static int topbit(void) { return n ? a[n - 1] : 0; }
static int run1(int p) { int c = 0; while (p - 1 - c >= 0 && a[p - 1 - c] == 1) c++; return c; }     /* 1-run ending at p-1 */
static long run0(int p) { int c = 0; while (p - 1 - c >= 0 && a[p - 1 - c] == 0) c++; return (p - c == 0) ? INF : c; }
/* strip blocks (0^1 over 1^3, with the 1^3 a full run) from boundary p; returns new p */
static int strip(int p, int *s) { *s = 0;
    while (p >= 4 && a[p - 1] == 0 && (p - 2 < 0 || a[p - 2] == 1) && run1(p - 1) == 3 && (p - 5 < 0 || a[p - 5] == 0)) { p -= 4; (*s)++; }
    return p; }
enum { MI, MII1, MII0, EXT, CUT, D1EP, RB4, RB3SS, RB3C4S, X1, X2, NRULE };
static const char *nm[] = {"MAC_I", "MAC_II1", "MAC_II0", "EXT", "CUT", "D1EP", "RB4", "RB3SS", "RB3C4S", "X1", "X2"};
static long cnt[NRULE], brk[NRULE], pred[NRULE], mis[NRULE], badface, x1fromH;
/* random L satisfying H* (by rejection on a biased generator) */
static void genL(void) {
    for (;;) {
        n = 0; int m = rr(0, 14); int bit = rr(0, 1);
        for (int i = 0; i < m && n < MAXC - 64; i++) {
            int len;
            if (bit == 1) { int t = rr(0, 9); len = t < 5 ? 3 * rr(1, 4) : t < 9 ? 3 * rr(0, 3) + 2 : rr(1, 12); }
            else { int t = rr(0, 9); len = t < 4 ? 1 : t < 5 ? 2 : t < 8 ? 3 * rr(1, 3) : rr(1, 10); }
            push(bit, len); bit ^= 1;
        }
        if (Hstar()) return;
    }
}
int main(int argc, char **argv) {
    long T = argc > 1 ? atol(argv[1]) : 1000000; rs = argc > 2 ? strtoull(argv[2], 0, 10) : 88172645463325252ULL; if (!rs) rs = 1;
    for (long t = 0; t < T; t++) {
        genL();
        int ev = rr(0, 2);   /* 0: MAC_I event (R = 0 1^k 0 ..), 1: RA (R = 0 0 ..), 2: R starts with 1 */
        int rule = -1, predicted = 0;
        if (ev == 0) {
            int j = topbit() ? run1(n) : 0;
            if (j % 3 != 0) { t--; continue; }          /* premise P0 */
            int k = rr(1, 10); push(1, 3); push(0, k - 1); rule = MI;
        } else if (ev == 1) {
            if (topbit() == 1) {
                /* EXT: L ends 1 0 111 (R blank assumed) */
                if (run1(n) == 3 && n >= 5 && a[n - 4] == 0 && a[n - 5] == 1 && (n - 6 < 0 || a[n - 6] == 1 || 1)) {
                    if (run0(n - 3) == 1) { pop(5); rule = EXT; }
                }
                if (rule < 0) { cnt[X2]++; continue; }
            } else {
                int s; int p = strip(n, &s); long z = run0(p);
                if (z >= 2) {
                    int c = (z < INF) ? run1(p - (int)z) : 0;
                    predicted = (z < INF && c % 3 == 2 && c > 0);
                    n = p; if (z < INF) pop(2); else n = 0; rule = CUT;
                } else {
                    int e = run1(p - 1);
                    if (e >= 4) { if (e % 3 != 0 || e < 6) badface++; n = p; pop(1); pop(4); push(0, 3); rule = D1EP; }
                    else { cnt[X1]++; x1fromH++; continue; }
                }
            }
        } else {
            int j = topbit() ? run1(n) : 0; int p = n - j; long z = run0(p);
            if (z == 1) { pop(j); pop(1); pop(1); rule = MII1; }
            else if (z >= 3) {
                int c = (z < INF) ? run1(p - (int)z) : 0;
                predicted = (z == 3 && c % 3 == 2 && c > 0 && j % 3 != 2);
                pop(j); if (z < INF) pop(3); else n = 0;
                push(1, 3); push(0, j + 1); rule = MII0;
            } else {   /* z = 2: RB */
                int q = p - 2; int f = run1(q);
                if (f >= 4) { if (f % 3 != 0 || f < 6) badface++; n = q - 4; push(0, 3); rule = RB4; }
                else if (f == 3) {
                    int s; int p2 = strip(q - 3, &s); long z2 = run0(p2);
                    if (z2 >= 2) {
                        int c = (z2 < INF) ? run1(p2 - (int)z2) : 0;
                        predicted = (z2 < INF && c % 3 == 2 && c > 0);
                        n = p2; if (z2 < INF) pop(2); else n = 0; rule = RB3SS;
                    } else {
                        int e = run1(p2 - 1);
                        if (e >= 4) { if (e % 3 != 0 || e < 6) badface++; n = p2 - 1 - 4; push(0, 3); rule = RB3C4S; }
                        else { cnt[X1]++; x1fromH++; continue; }
                    }
                } else { cnt[X1]++; x1fromH++; continue; }
            }
        }
        cnt[rule]++;
        int ok = Hstar();
        if (!ok) brk[rule]++;
        if (predicted) pred[rule]++;
        if (ok == predicted) { mis[rule]++; if (mis[rule] <= 3) { printf("MISMATCH %s ok=%d predicted=%d L:", nm[rule], ok, predicted); runs(); for (int d = nr - 1; d >= 0; d--) printf(" %c%ld", rb[d] ? 'a' : '.', rl[d] >= INF ? -1 : rl[d]); printf("\n"); } }
    }
    long tm = 0;
    for (int r = 0; r < NRULE; r++) { printf("%-8s applied %9ld  H* broken %8ld  predicted %8ld  mismatches %ld\n", nm[r], cnt[r], brk[r], pred[r], mis[r]); tm += mis[r]; }
    printf("X1 from an H* configuration: %ld   bad faces: %ld   total mismatches: %ld\n", x1fromH, badface, tm);
    return 0;
}
