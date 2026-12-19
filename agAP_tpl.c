/* agAP_tpl.c (agent AP, 2026-12-19): find the periodic template of the phase that machine #9 enters from a given tape.
 * Plain simulation.  At every left event (no 1 left of the head, after the head was away from the left end) the tape
 * (head first, trailing blanks dropped) is cut as  left | U^x | mid | V^y | tail  where U^x is the first maximal run
 * of a 20-periodic word that is not 10-periodic with at least MINRUN copies, and V^y the last maximal 10-periodic run
 * with at least MINRUN copies (U, V = the first 20 / 10 cells of the run; the rest of a run goes to mid / tail).
 * The shape (state, left, U, mid, V, tail) is hashed.  When one shape occurs 3 times at equal event distance with equal
 * changes of x and y, that is the period (dev, dx, dy).  Over the next whole period the event with the smallest shape
 * hash is chosen (a canonical point of the period, the same whatever the starting tape) and printed as
 *   TPL <hash> dev dx dy x y t
 *   REF <state> <head cell> <left cells> U^x <mid cells> V^y <tail cells>
 * (all cells as single tokens except the two runs).  OBSERVED only: the proofs are written and checked elsewhere.
 *   ./_build/agAP_tpl TAPEFILE MAXSTEPS        TAPEFILE: "<L>[S]<R>" (agAP_mktape.py)
 * env MINRUN (default 40), MINX: ignore shapes with x < MINX (the old phase). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC = "1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD";
#define SPAN (1L << 25)
static unsigned char *tape;
typedef unsigned long long u64;
typedef struct { u64 key; long ev[3], x[3], y[3]; int n; } Ent;
#define HS (1 << 20)
static Ent *ht;
static int MINRUN = 40;
/* cut the string s[0..L) ; returns 0 if no runs */
static int cut(const unsigned char *s, long L, long *u0, long *x, long *m0, long *v0, long *y, long *t0) {
    /* U: first i with s 20-periodic over [i, i + 20*MINRUN) and not 10-periodic there */
    long i = 0, ulen = 0;
    for (i = 0; i + 20L * MINRUN <= L; i++) {
        long j = i; while (j + 20 < L && s[j] == s[j + 20]) j++;   /* s[i..j+20) is 20-periodic */
        long len = j + 20 - i;
        if (len >= 20L * MINRUN) { int p10 = 1; for (long q = i; q < i + 20 && p10; q++) if (s[q] != s[q + 10]) p10 = 0;
            if (!p10) { ulen = len; break; } }
        if (j > i) i = j;   /* skip: no run can start inside a shorter periodic stretch with a longer extent */
    }
    if (!ulen) return 0;
    *u0 = i; *x = ulen / 20; *m0 = i + *x * 20;
    /* V: last maximal 10-periodic run with >= MINRUN copies, after the U run */
    long e = L, best = -1, bl = 0;
    for (long k = L - 10; k >= *m0; k--) {
        long j = k; while (j - 1 >= *m0 && s[j - 1] == s[j - 1 + 10]) j--;   /* s[j..k+10) is 10-periodic */
        long len = k + 10 - j;
        if (len >= 10L * MINRUN) { best = j; bl = len; break; }
        if (j < k) k = j;
    }
    (void)e;
    if (best < 0) return 0;
    *v0 = best; *y = bl / 10; *t0 = best + *y * 10;
    return 1;
}
static u64 fnv(u64 h, const unsigned char *s, long n) { for (long i = 0; i < n; i++) { h ^= s[i] + 1; h *= 1099511628211ull; } h ^= 77; h *= 1099511628211ull; return h; }
int main(int argc, char **argv) {
    int W[6][2], D[6][2], N[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) { const char *f = SPEC + 7 * s + 3 * b; H[s][b] = f[0] == '-'; W[s][b] = f[0] - '0'; D[s][b] = f[1] == 'R' ? 1 : -1; N[s][b] = f[2] - 'A'; }
    if (getenv("MINRUN")) MINRUN = atoi(getenv("MINRUN"));
    long minx = getenv("MINX") ? atol(getenv("MINX")) : 0;
    static char line[1 << 22];
    tape = calloc(2 * SPAN, 1); ht = calloc(HS, sizeof(Ent)); long p = SPAN, hi = SPAN; int st = 0; long left1 = 0;
    { FILE *g = fopen(argv[1], "r"); if (!g || !fgets(line, sizeof line, g)) { printf("bad tape\n"); return 2; } fclose(g);
      char *h = strchr(line, '['); long nl = h - line; long q = p - nl; for (long i = 0; i < nl; i++) { tape[q + i] = line[i] - '0'; left1 += tape[q + i]; }
      st = h[1] - 'A'; char *r = h + 3; long i = 0; for (; r[i] == '0' || r[i] == '1'; i++) tape[p + i] = r[i] - '0'; hi = p + i; }
    double maxs = atof(argv[2]);
    long long t = 0; long ev = 0; int wasl = 1;
    long pdev = 0, pdx = 0, pdy = 0, pend = -1; u64 bestk = ~0ull; long bestev = -1;
    for (; t < (long long)maxs; t++) {
        int atl = left1 == 0;
        if (atl && !wasl) {
            ev++;
            long L = hi + 1 - p; while (L > 0 && !tape[p + L - 1]) L--;
            long u0, x, m0, v0, y, t0;
            if (cut(tape + p, L, &u0, &x, &m0, &v0, &y, &t0) && x >= minx) {
                const unsigned char *s = tape + p;
                u64 k = 1469598103934665603ull; k ^= st; k *= 1099511628211ull;
                k = fnv(k, s, u0); k = fnv(k, s + u0, 20); k = fnv(k, s + m0, v0 - m0); k = fnv(k, s + v0, 10); k = fnv(k, s + t0, L - t0);
                k |= 1;
                if (pend < 0) {
                    u64 sl = k & (HS - 1); while (ht[sl].key && ht[sl].key != k) sl = (sl + 1) & (HS - 1);
                    Ent *e = &ht[sl]; e->key = k;
                    if (e->n == 3) { memmove(e->ev, e->ev + 1, 2 * sizeof(long)); memmove(e->x, e->x + 1, 2 * sizeof(long)); memmove(e->y, e->y + 1, 2 * sizeof(long)); e->n = 2; }
                    e->ev[e->n] = ev; e->x[e->n] = x; e->y[e->n] = y; e->n++;
                    if (e->n == 3 && e->ev[2] - e->ev[1] == e->ev[1] - e->ev[0] && e->x[2] - e->x[1] == e->x[1] - e->x[0] && e->y[2] - e->y[1] == e->y[1] - e->y[0] && e->x[1] < e->x[0]) {
                        pdev = e->ev[2] - e->ev[1]; pdx = e->x[2] - e->x[1]; pdy = e->y[2] - e->y[1]; pend = ev + pdev;
                        printf("PERIOD ev %ld dev %ld dx %ld dy %ld t %lld\n", ev, pdev, pdx, pdy, t); fflush(stdout);
                    }
                } else {
                    if (k < bestk) { bestk = k; bestev = ev; }
                    if (ev == pend) {   /* second pass over the period: print at the best event */
                        pend = -2 - bestev;   /* encode */
                    }
                }
                if (pend <= -2 && ev == -2 - pend + pdev) {
                    if (k != bestk) { printf("NOMATCH canonical event did not recur\n"); return 1; }
                    printf("TPL %016llx dev %ld dx %ld dy %ld x %ld y %ld t %lld\nREF %c %d", k, pdev, pdx, pdy, x, y, t, 'A' + st, s[0]);
                    for (long i = 1; i < u0; i++) printf(" %d", s[i]);
                    printf(" "); for (int i = 0; i < 20; i++) putchar('0' + s[u0 + i]); printf("^%ld", x);
                    for (long i = m0; i < v0; i++) printf(" %d", s[i]);
                    printf(" "); for (int i = 0; i < 10; i++) putchar('0' + s[v0 + i]); printf("^%ld", y);
                    for (long i = t0; i < L; i++) printf(" %d", s[i]);
                    printf("\n"); return 0;
                }
            }
        }
        wasl = atl;
        int b = tape[p]; if (H[st][b]) { printf("HALT t=%lld\n", t); return 0; }
        tape[p] = W[st][b];
        if (D[st][b] > 0) { left1 += tape[p]; p++; } else { p--; left1 -= tape[p]; }
        st = N[st][b]; if (p > hi) hi = p;
        if (p < 2 || p > 2 * SPAN - 2) { printf("SPAN\n"); return 1; }
    }
    printf("END t=%lld ev %ld\n", t, ev); return 0;
}
