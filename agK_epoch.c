/* agK_epoch.c (agent K): candidate 1.  Run from a tape (blank, or TAPE string as in agK_run) and parse every home
 * moment: state A reads 0 at h, cells h-5..h-1 = 0 1 0 1 1, cells lo..lo+1 = 1 1, cells lo+2..h-6 = 2-cell digits
 * (01 = 0, 11 = 1; the digit next to the middle is the lowest), cells h+1.. = 3-cell digits (000 = 0, 100 = 1,
 * lowest next to the head).  X = left digits, Y = right digits (strings, low digit first).
 * Checks that consecutive valid homes satisfy X' = X+1, Y' = Y+1 (same lengths for X; Y may grow by one digit);
 * prints every other case ("JUMP") with both parses, plus homes that do not parse when PRINTBAD is set.
 *   ./agK_epoch T [TAPE] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
#define SPAN (1L << 27)
static unsigned char *t; static long lo, hi;
static char X[4096], Y[4096], PX[4096], PY[4096]; static int nX, nY, pnX = -1, pnY;
static long long cost[40][40][2], costbad, lasth;
static int FR, PFX; static char PFS[16]; static int pFR = -1;
static int parse(long h) {   /* home: A reads 0 at h, cells h-4..h-1 = 1 0 1 1; frame 0: h-5 = 0, digits end at h-6; frame 1: digits end at h-5 */
  static const int mid[4] = {1, 0, 1, 1};
  for (int i = 0; i < 4; i++) if (t[h - 4 + i] != mid[i]) return 0;
  long q = h - 7; FR = t[h - 5];
  nX = 0; while (q >= lo && q + 1 <= h && t[q + 1] == 1 && q - 2 >= lo - 1) { if (q < lo) break; X[nX++] = '0' + t[q]; q -= 2; if (nX > 4000) return 0; }
  /* the leftover prefix lo..q+1 */
  PFX = (int)(q + 1 - lo + 1); if (PFX < 0) PFX = 0; if (PFX > 12) return 0;
  for (int i = 0; i < PFX; i++) PFS[i] = '0' + t[lo + i]; PFS[PFX] = 0;
  nY = 0; long e = hi; while (e > h && !t[e]) e--;
  for (long r = h + 1; r <= e; r += 3) { if (t[r + 1] || t[r + 2]) return 0; Y[nY++] = '0' + t[r]; if (nY > 4000) return 0; }
  return 1;
}
static int isinc(const char *a, int na, const char *b, int nb, int grow) {  /* b == a+1 ? */
  int c = 1, i;
  for (i = 0; i < na; i++) { int d = a[i] - '0' + c; c = d >> 1; if ((d & 1) != b[i] - '0') return 0; }
  if (c) { if (!grow) return 0; return nb == na + 1 && b[na] == '1'; }
  return nb == na;
}
static void pr(const char *tag, long long i, const char *x, int nx, const char *y, int ny) {
  printf("%s %lld fr=%d pfx=%s N=%d X=", tag, i, FR, PFS, nx); for (int k = nx - 1; k >= 0; k--) putchar(x[k]);
  printf(" ny=%d Y=", ny); for (int k = ny - 1; k >= 0; k--) putchar(y[k]); printf("  (high digit first)\n");
}
int main(int c, char **v) {
  long long T = atoll(v[1]);
  int W[6][2], M[6][2], S[6][2], H[6][2];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; M[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  t = calloc(SPAN, 1); long p = SPAN / 2; int st = 0; lo = hi = p;
  if (c > 2) { const char *s = v[2]; long L = strlen(s);
    for (long i = 0; i < L; i++) { char ch = s[i]; long q = SPAN / 2 + i; if (ch == '0' || ch == '1') t[q] = ch - '0'; else if (ch >= 'a' && ch <= 'f') { p = q; st = ch - 'a'; } else { p = q; st = ch - 'A'; t[q] = 1; } }
    hi = SPAN / 2 + L - 1; }
  long long homes = 0, jumps = 0, bad = 0; int pb = getenv("PRINTBAD") != 0;
  for (long long i = 0; i < T; i++) {
    int b = t[p];
    if (st == 0 && b == 0) {
      if (parse(p)) { homes++;
        if (pnX >= 0 && !(isinc(PX, pnX, X, nX, 0) && isinc(PY, pnY, Y, nY, 1))) { jumps++; pr("JUMP from", i, PX, pnX, PY, pnY); pr("     to  ", i, X, nX, Y, nY); }
        if (getenv("COST") && pnX >= 0 && isinc(PX, pnX, X, nX, 0) && isinc(PY, pnY, Y, nY, 1)) {
          int l = 0, r = 0; while (l < pnX && PX[l] == '1') l++; while (r < pnY && PY[r] == '1') r++;
          int r2 = (r == pnY);   /* right carry runs off the end (Y grows) */
          long long d = i - lasth; if (l < 40 && r < 40) { long long *e = &cost[l][r][r2]; if (*e == 0) *e = d; else if (*e != d) costbad++; } }
        lasth = i;
        memcpy(PX, X, nX); pnX = nX; memcpy(PY, Y, nY); pnY = nY;
      } else if (pb) { bad++; }
    }
    if (H[st][b]) { printf("HALT at step %lld\n", i); pr("last home", i, PX, pnX, PY, pnY); return 1; }
    t[p] = W[st][b]; p += M[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
    if (p < 2 || p > SPAN - 3) { printf("tape\n"); return 2; }
  }
  if (getenv("COST")) { for (int l = 0; l < 40; l++) for (int r = 0; r < 40; r++) for (int g = 0; g < 2; g++) if (cost[l][r][g]) printf("cost l=%d r=%d grow=%d steps=%lld\n", l, r, g, cost[l][r][g]); printf("cost conflicts %lld\n", costbad); }
  printf("end: homes %lld jumps %lld\n", homes, jumps); pr("last home", T, PX, pnX, PY, pnY);
}
