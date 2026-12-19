/* agAA_ctrace.c (agent AA, 2026-12-19): machine #1 from HOME(a,k,r) (HOMEA env, default 0); at every head turn with
 * excursion >= MINSPAN (or, with ONLYD=1, only at D turns), print the tape in RUN form: every maximal run of 0s between
 * 1s is printed as its length g; every run of 1s of length h >= 2 as #h (a single 1 is implicit); a 0-run of length 1
 * between two #-runs is dropped (so a complemented segment (011)^k 0111 prints as #2*k #3).  Runs of equal tokens: x*n.
 * The head: [Sc] inserted before the token containing its cell (with the offset @j inside that token).
 *   ./_build/agAA_ctrace MAXSTEPS MINSPAN r k_1 ... k_m */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t;
typedef struct { int bit; long len, start; } Run;
static Run runs[1 << 20]; static char tok[1 << 20][24]; static int keep[1 << 20];
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long MS = atol(v[2]); long R0 = atol(v[3]); long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0; int onlyd = getenv("ONLYD") != 0;
    long span = 1L << 22; t = calloc(2 * span, 1); long j = span;
    t[j++] = 1; for (long i = 0; i < A0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
    for (int i = 4; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    long lo = span, p = j + 1, hi = p, lastp = p; int st = 3, dir = 1;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (d != dir && labs(p - lastp) >= MS && (!onlyd || st == 3)) {
            lastp = p; long f = lo - 1, l = hi + 1; while (f < p && !t[f]) f++; while (l > p && !t[l]) l--; if (f > p) f = p; if (l < p) l = p;
            int nr = 0; for (long q = f; q <= l;) { long e = q; while (e <= l && t[e] == t[q]) e++; runs[nr].bit = t[q]; runs[nr].len = e - q; runs[nr].start = q; nr++; q = e; }
            int hr = -1; for (int u = 0; u < nr; u++) if (p >= runs[u].start && p < runs[u].start + runs[u].len) hr = u;
            for (int u = 0; u < nr; u++) { keep[u] = 1; if (runs[u].bit) { if (runs[u].len == 1) keep[u] = 0; else sprintf(tok[u], "#%ld", runs[u].len); } else sprintf(tok[u], "%ld", runs[u].len); }
            for (int u = 1; u + 1 < nr; u++) if (!runs[u].bit && runs[u].len == 1 && runs[u - 1].len >= 2 && runs[u + 1].len >= 2 && runs[u-1].bit && runs[u+1].bit && u != hr) keep[u] = 0;
            printf("%8lld ", i);
            int u = 0; while (u < nr) {
                if (u == hr) { printf(" [%c%d@%ld:%s%ld]", 'A' + st, x, p - runs[u].start, runs[u].bit ? "#" : "", runs[u].len); u++; continue; }
                if (!keep[u]) { u++; continue; }
                int w = u + 1, n = 1; for (;;) { while (w < nr && !keep[w] && w != hr) w++; if (w < nr && w != hr && !strcmp(tok[w], tok[u])) { n++; w++; } else break; }
                if (n > 1) printf(" %s*%d", tok[u], n); else printf(" %s", tok[u]);
                u = w;
            }
            printf(" |\n");
        }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
