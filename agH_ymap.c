/* agH_ymap.c (agent H, round 7): candidate 3, the chain of right-counter overflows.
 * At a home moment the tape is  [X as words v0000, MSB first] 1 0101 [Y as pairs v1, LSB first] [tail]  (agH_xy.c).
 * Between homes X and Y both go up by 1 (observed exactly; one of them carries).  So the next event is when Y
 * reaches 2^W - 1 (W = number of right pairs).  This tool jumps there with exact binary arithmetic:
 *   X_pre = X + (2^W - 2 - Y),  Y_pre = 2^W - 2,
 * builds that home tape, runs the real machine (step by step) until the second home after it (the first one has
 * Y = 2^W - 1), decodes the new (X, Y, W, tail) and repeats.  An event that does not reach a normal home within CAP
 * steps is reported (it is a different frame) and the chain stops.
 *   ./agH_ymap SPEC X Y TAIL EVENTS CAP        (X, Y binary MSB first; Y padded to W digits) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MB 1000000
static int W[6][2], M[6][2], S[6][2], H[6][2];
/* little-endian bit arrays */
typedef struct { int n; unsigned char *b; } Big;
static void bset(Big *x, const char *s) { int n = strlen(s); x->n = n; for (int i = 0; i < n; i++) x->b[i] = s[n - 1 - i] - '0'; }
static void bnorm(Big *x) { while (x->n > 0 && !x->b[x->n - 1]) x->n--; }
static void badd(Big *x, const Big *y) { int n = (x->n > y->n ? x->n : y->n) + 1, c = 0; for (int i = 0; i < n; i++) { int s = (i < x->n ? x->b[i] : 0) + (i < y->n ? y->b[i] : 0) + c; x->b[i] = s & 1; c = s >> 1; } x->n = n; bnorm(x); }
static void bprint(const char *lab, const Big *x) { printf("%s", lab); if (!x->n) putchar('0'); for (int i = x->n - 1; i >= 0; i--) putchar('0' + x->b[i]); }
int main(int c, char **v) {
    const char *s = v[1];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; M[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    Big X = {0, calloc(MB, 1)}, Y = {0, calloc(MB, 1)}, T = {0, calloc(MB, 1)};
    bset(&X, v[2]); bnorm(&X); int w = strlen(v[3]); bset(&Y, v[3]); char tail[64]; strcpy(tail, v[4]);
    int EV = atoi(v[5]); long long CAP = atoll(v[6]);
    long span = 1L << 22; unsigned char *t = malloc(2 * span);
    for (int e = 1; e <= EV; e++) {
        /* T = 2^w - 2 - Y : the number of homes to the one before the overflow */
        Big D = {0, calloc(MB, 1)}; D.n = w; for (int i = 0; i < w; i++) D.b[i] = (i < Y.n ? Y.b[i] : 0) ^ 1;   /* 2^w - 1 - Y */
        bnorm(&D);
        { Big m1 = {0, calloc(MB, 1)}; /* subtract 1: add 2^n - 1 then drop the top bit is awkward; do it directly */
          int i = 0; while (i < D.n && !D.b[i]) { D.b[i] = 1; i++; } if (i < D.n) D.b[i] = 0; bnorm(&D); free(m1.b); }
        T.n = D.n; memcpy(T.b, D.b, D.n);
        Big Xp = {X.n, calloc(MB, 1)}; memcpy(Xp.b, X.b, X.n); badd(&Xp, &T);
        printf("event %d: W=%d ", e, w); bprint("homes_to_go=", &T); printf(" (bits %d)\n  ", T.n); bprint("X_pre=", &Xp); printf("\n");
        /* build the tape: X_pre, Y_pre = 2^w - 2 */
        memset(t, 0, 2 * span); long p = span, lo, hi, q = span - 5L * Xp.n; lo = q;
        if (Xp.n == 0) lo = span;
        for (int i = Xp.n - 1; i >= 0; i--) { t[q] = Xp.b[i]; q += 5; }
        t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; q = p + 5;
        for (int i = 0; i < w; i++) { t[q] = i ? 1 : 0; t[q + 1] = 1; q += 2; }
        for (int i = 0; tail[i]; i++) t[q++] = tail[i] - '0';
        hi = q - 1; int st = 0, homes = 0; long long i;
        for (i = 0; i < CAP; i++) {
            int x = t[p];
            if (H[st][x]) { printf("  HALT after %lld steps of the event\n", i); return 1; }
            if (i > 0 && st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
                int ok = 1; long r = p - 5; while (r >= lo) { if (t[r + 1] | t[r + 2] | t[r + 3] | t[r + 4]) ok = 0; r -= 5; }
                for (long z = lo; z < r + 5; z++) if (t[z]) ok = 0;
                long z = p + 5; while (z + 1 <= hi && t[z + 1] == 1) z += 2;
                if (hi - z + 1 > 8) ok = 0;
                if (ok && ++homes == 2) {
                    X.n = 0; for (long u = r + 5; u < p; u += 5) X.b[X.n++] = 0;  /* fill below */
                    { int k = 0; for (long u = p - 5; u >= r + 5; u -= 5) X.b[k++] = t[u]; X.n = k; bnorm(&X); }
                    z = p + 5; w = 0; while (z + 1 <= hi && t[z + 1] == 1) { Y.b[w++] = t[z]; z += 2; } Y.n = w; bnorm(&Y);
                    int tl = 0; for (; z <= hi; z++) tail[tl++] = '0' + t[z]; tail[tl] = 0;
                    printf("  after %lld steps: ", i); bprint("X=", &X); printf(" (bits %d) W=%d ", X.n, w); bprint("Y=", &Y); printf(" (bits %d) tail=%s\n", Y.n, tail);
                    fflush(stdout); break;
                }
            }
            t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
            if (p < 3 || p > 2 * span - 3) { printf("  tape limit\n"); return 2; }
        }
        if (i >= CAP) { printf("  no normal home within %lld steps: a different frame; stop\n", CAP); return 3; }
        free(D.b); free(Xp.b);
    }
    return 0;
}
