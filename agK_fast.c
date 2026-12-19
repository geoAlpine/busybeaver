/* agK_fast.c (agent K): candidate 1, the fast model.
 * State at a home moment: N (left digits), X (left value), Y (right value), T (step).  [OBSERVED rules]
 *   one home cycle: X+1, Y+1 (Y may grow a digit), cost 30 + 8*t1(X) + 6*t1(Y), t1 = trailing ones;
 *   an epoch: K = 2^N - X cycles; the last home before the overflow has X = 2^N - 1, Y_last = Y + K - 1, and
 *   sum of t1 over a..b-1 = (b-a) + pc(a) - pc(b).
 *   the reorganization (overflow) is NOT a formula here: the machine itself is run (C) from the tape of the last
 *   home  11 (11)^N 01011 [A0] Y-words  until the next home moment that parses; that gives N', X', Y'.
 * Numbers are bit arrays (low bit first).  ./agK_fast EPOCHS [T0]   (T0: start at the first parsed home >= T0) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
static int W[6][2], MV[6][2], S[6][2], H[6][2];
typedef struct { int n, cap; unsigned char *b; } Big;   /* bits, low first; n = length (no leading zeros required) */
static void bset(Big *x, int n) { if (n > x->cap) { x->cap = n + 64; x->b = realloc(x->b, x->cap); } for (int i = x->n; i < n; i++) x->b[i] = 0; x->n = n; }
static void bnorm(Big *x) { while (x->n && !x->b[x->n - 1]) x->n--; }
static int pc(const Big *x) { int c = 0; for (int i = 0; i < x->n; i++) c += x->b[i]; return c; }
static void badd(Big *x, const Big *y) { int n = (x->n > y->n ? x->n : y->n) + 1, c = 0; int xn = x->n; bset(x, n); for (int i = 0; i < n; i++) { int d = (i < xn ? x->b[i] : 0) + (i < y->n ? y->b[i] : 0) + c; x->b[i] = d & 1; c = d >> 1; } bnorm(x); }
static void baddsmall(Big *x, long v) {  /* v may be negative; result must stay >= 0 */
  if (v >= 0) { Big y = {0}; bset(&y, 64); for (int i = 0; i < 64; i++) y.b[i] = (v >> i) & 1; bnorm(&y); badd(x, &y); free(y.b); return; }
  long u = -v; int br = 0; for (int i = 0; i < x->n; i++) { int d = x->b[i] - ((i < 63) ? (u >> i) & 1 : 0) - br; br = d < 0; x->b[i] = d & 1; } bnorm(x); if (br) { fprintf(stderr, "negative\n"); exit(3); } }
static void bsub(Big *x, const Big *y) { int br = 0; for (int i = 0; i < x->n; i++) { int d = x->b[i] - (i < y->n ? y->b[i] : 0) - br; br = d < 0; x->b[i] = d & 1; } bnorm(x); if (br) { fprintf(stderr, "negative\n"); exit(3); } }
static void bmulsmall(Big *x, int m) { Big acc = {0}; Big t = {0}; bset(&t, x->n); memcpy(t.b, x->b, x->n); for (int k = 0; (m >> k); k++) { if ((m >> k) & 1) badd(&acc, &t); bset(&t, t.n + 1); memmove(t.b + 1, t.b, t.n - 1); t.b[0] = 0; } free(t.b); free(x->b); *x = acc; }
static void bcpy(Big *x, const Big *y) { bset(x, y->n); memcpy(x->b, y->b, y->n); x->n = y->n; }
static double blog10(const Big *x) { double v = 0; for (int i = x->n - 1; i >= 0 && i >= x->n - 60; i--) v = v * 2 + x->b[i]; int sh = x->n > 60 ? x->n - 60 : 0; return (v > 0 ? __builtin_log10(v) : -1) + sh * 0.30102999566; }
static void bprint(const Big *x) { /* decimal for small, else 10^ */ if (x->n <= 62) { long v = 0; for (int i = x->n - 1; i >= 0; i--) v = v * 2 + x->b[i]; printf("%ld", v); } else printf("~10^%.3f", blog10(x)); }

/* run the machine from a tape; stop at the first home moment that parses (after >= 1 step); return steps or -1 halt */
#define SPAN (1L << 24)
static int ZB;
static unsigned char *tp;
static long runtohome(long p, long lo, long hi, int st, long long cap, int *N, Big *X, Big *Y, long *hlo, long *hhi, long *hp) {
  static const int mid[5] = {0, 1, 0, 1, 1};   /* mid[0] (the lone cell h-5) may be 0 or 1: the frame bit z */
  for (long long i = 0; i < cap; i++) {
    int b = tp[p];
    if (i > 0 && st == 0 && b == 0) {
      int ok = 1; for (int k = 1; k < 5; k++) if (tp[p - 5 + k] != mid[k]) ok = 0;
      if (ok && tp[lo] == 1 && tp[lo + 1] == 1 && (p - 6 - (lo + 2) + 1) % 2 == 0) {
        int n = 0; for (long q = p - 7; q >= lo + 2; q -= 2) { if (tp[q + 1] != 1) { ok = 0; break; } n++; }
        long e = hi; while (e > p && !tp[e]) e--;
        for (long q = p + 1; q <= e && ok; q += 3) if (tp[q + 1] || tp[q + 2]) ok = 0;
        if (ok) {
          *N = n; bset(X, n); X->n = n; int k = 0; for (long q = p - 7; q >= lo + 2; q -= 2) X->b[k++] = tp[q]; bnorm(X);
          int m = 0; for (long q = p + 1; q <= e; q += 3) m++; bset(Y, m); Y->n = m; k = 0; for (long q = p + 1; q <= e; q += 3) Y->b[k++] = tp[q]; bnorm(Y);
          *hlo = lo; *hhi = hi; *hp = p; ZB = tp[p - 5]; return (long)i;
        }
      }
    }
    if (H[st][b]) return -1;
    tp[p] = W[st][b]; p += MV[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
    if (p < 2 || p > SPAN - 3) { fprintf(stderr, "tape\n"); exit(2); }
  }
  return -2;
}
static void buildhome(int N, const Big *X, const Big *Y, int ny, long *p, long *lo, long *hi) {
  memset(tp, 0, SPAN); long q = SPAN / 4; *lo = q;
  tp[q++] = 1; tp[q++] = 1;
  for (int i = N - 1; i >= 0; i--) { tp[q++] = i < X->n ? X->b[i] : 0; tp[q++] = 1; }
  const int mid[5] = {ZB, 1, 0, 1, 1}; for (int k = 0; k < 5; k++) tp[q++] = mid[k];
  *p = q; q++;
  for (int i = 0; i < ny; i++) { tp[q] = i < Y->n ? Y->b[i] : 0; q += 3; }
  *hi = q;
}
int main(int c, char **v) {
  int E = atoi(v[1]); long long T0 = c > 2 ? atoll(v[2]) : 700;
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; MV[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  tp = calloc(SPAN, 1);
  /* start: run from blank T0 steps, then to the next parsed home */
  long p = SPAN / 2, lo = p, hi = p; int st = 0;
  for (long long i = 0; i < T0; i++) { int b = tp[p]; tp[p] = W[st][b]; p += MV[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p; }
  int N; Big X = {0}, Y = {0}, T = {0}; long hlo, hhi, hp;
  long s = runtohome(p, lo, hi, st, 100000000, &N, &X, &Y, &hlo, &hhi, &hp);
  baddsmall(&T, T0 + s);
  printf("start home at T="); bprint(&T); printf(" N=%d |X|=%d |Y|=%d\n", N, X.n, Y.n);
  for (int ep = 1; ep <= E; ep++) {
    /* K = 2^N - X */
    Big K = {0}; bset(&K, N + 1); K.b[N] = 1; bnorm(&K); bsub(&K, &X);
    Big Kc = {0}; bcpy(&Kc, &K); baddsmall(&Kc, -1);        /* cycles up to the last home */
    Big Yl = {0}; bcpy(&Yl, &Y); badd(&Yl, &Kc);
    long smallterm = 8L * (pc(&X) - N) + 6L * (pc(&Y) - pc(&Yl));
    Big add = {0}; bcpy(&add, &Kc); bmulsmall(&add, 44); badd(&T, &add); baddsmall(&T, smallterm);
    int t1 = 0; while (t1 < Yl.n && Yl.b[t1]) t1++;
    printf("epoch %d: z=%d N=%d  overflow-home T=", ep, ZB, N); bprint(&T); printf("  |Y_last|=%d  t1(Y_last)=%d  (halt pattern needs >= N+2=%d)", Yl.n, t1, N + 2);
    if (t1 >= N + 2) printf("  <== HALT PATTERN");
    printf("\n");
    /* reorganization by the machine */
    Big Xl = {0}; bset(&Xl, N); for (int i = 0; i < N; i++) Xl.b[i] = 1;
    buildhome(N, &Xl, &Yl, Yl.n, &p, &lo, &hi);
    if (getenv("DUMP") && atoi(getenv("DUMP")) == ep) { FILE *df = fopen("/tmp/claude-1000/s/355325255920/k/dump.txt", "w"); for (long q = lo; q <= hi; q++) fputc(q == p ? 'a' : '0' + tp[q], df); fputc('\n', df); fclose(df); }
    int N2; Big X2 = {0}, Y2 = {0};
    s = runtohome(p, lo, hi, 0, (getenv("CAP")?atoll(getenv("CAP")):2000000000LL), &N2, &X2, &Y2, &hlo, &hhi, &hp);
    if (s == -1) { printf("  HALT during the reorganization\n"); return 0; }
    if (s == -2) { printf("  no home within the cap\n"); return 0; }
    baddsmall(&T, s);
    printf("   reorg %ld steps -> N=%d  home T=", s, N2); bprint(&T); printf("  |Y|=%d  low X: ", Y2.n);
    for (int i = (X2.n < 12 ? X2.n : 12) - 1; i >= 0; i--) putchar('0' + X2.b[i]); printf("  X bits=%d\n", X2.n);
    N = N2; bcpy(&X, &X2); bcpy(&Y, &Y2);
    free(K.b); free(Kc.b); free(Yl.b); free(add.b); free(Xl.b); free(X2.b); free(Y2.b);
  }
}
