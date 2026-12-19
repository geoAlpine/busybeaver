/* agT_trace.c (agent T, 2026-12-19): candidate 1.  Run from a tape string (0/1; the head cell as a..f on a 0,
 * A..F on a 1) and print every step (state, read cell, tape with the head as a letter), until the next home
 * (state A reads 0 with 1011 just left; not counting step 0) or MAX steps.   ./agT_trace TAPE [MAX] [QUIET] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
int main(int c, char **v) {
  int W[6][2], M[6][2], S[6][2], H[6][2];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; M[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  const char *T = v[1]; long long MX = c > 2 ? atoll(v[2]) : 100000; int quiet = c > 3;
  long span = 1L << 20, L = strlen(T); unsigned char *t = calloc(2 * span, 1); long p = span; int st = 0;
  for (long i = 0; i < L; i++) { char ch = T[i]; if (ch == '0' || ch == '1') t[span + i] = ch - '0'; else if (ch >= 'a' && ch <= 'f') { p = span + i; st = ch - 'a'; } else { p = span + i; st = ch - 'A'; t[span + i] = 1; } }
  long lo = span - 2, hi = span + L + 2, p0 = p;
  for (long long i = 0; i <= MX; i++) {
    int x = t[p];
    if (!quiet || i == 0) { printf("%6lld %c%d %+5ld ", i, 'A' + st, x, p - p0); for (long q = lo; q <= hi; q++) putchar(q == p ? (x ? 'A' : 'a') + st : '0' + t[q]); putchar('\n'); }
    if (i > 0 && st == 0 && x == 0 && t[p-4] == 1 && t[p-3] == 0 && t[p-2] == 1 && t[p-1] == 1) {
      printf("HOME after %lld steps, dh=%ld: ", i, p - p0); for (long q = lo; q <= hi; q++) putchar(q == p ? 'a' : '0' + t[q]); putchar('\n'); return 0; }
    if (H[st][x]) { printf("HALT after %lld steps\n", i); return 1; }
    t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
  }
  printf("MAX\n"); return 2;
}
