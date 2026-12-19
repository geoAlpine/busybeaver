/* agP_homes.c (agent P, 2026-12-19): candidate 1.  From a tape (as agK_run: 0/1, head cell as a..f / A..F),
 * run T steps and print every home moment (state A reads 0, cells h-4..h-1 = 1011): step, absolute head offset
 * from the start of the tape string, z = cell h-5, the left cells h-6, h-7, ... down to the left end grouped in
 * pairs read away from the head (pair "x1" printed as the digit; anything else printed as [ab]),
 * and the right cells h+1 .. last 1 grouped in triples (y00 printed as the digit y; anything else as [abc]).
 *   ./agP_homes TAPE T [MAXLINES] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
int main(int c, char **v) {
  const char *T = v[1]; long long N = atoll(v[2]); long ML = c > 3 ? atol(v[3]) : 1000000;
  int W[6][2], M[6][2], S[6][2], H[6][2];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; M[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  long span = 1L << 26; unsigned char *t = calloc(2 * span, 1); long p = span; int st = 0; long L = strlen(T);
  for (long i = 0; i < L; i++) { char ch = T[i]; if (ch == '0' || ch == '1') t[span + i] = ch - '0'; else if (ch >= 'a' && ch <= 'f') { p = span + i; st = ch - 'a'; } else { p = span + i; st = ch - 'A'; t[span + i] = 1; } }
  long lo = span, hi = span + L - 1, nl = 0;
  for (long long i = 0; i < N; i++) { int b = t[p];
    if (st == 0 && b == 0 && t[p-4] == 1 && t[p-3] == 0 && t[p-2] == 1 && t[p-1] == 1) {
      printf("%lld h=%ld z=%d L:", i, p - span, t[p-5]);
      for (long q = p - 6; q >= lo; q -= 2) { if (q - 1 >= lo && t[q] == 1) printf("%d", t[q-1]); else if (q - 1 >= lo) printf("[%d%d]", t[q-1], t[q]); else printf("[%d]", t[q]); }
      long e = hi; while (e > p && !t[e]) e--;
      printf(" R:");
      for (long q = p + 1; q <= e; q += 3) { if (!t[q+1] && !t[q+2]) printf("%d", t[q]); else printf("[%d%d%d]", t[q], t[q+1], t[q+2]); }
      printf("\n"); if (++nl >= ML) return 0; }
    if (H[st][b]) { printf("HALT %lld\n", i); return 1; }
    t[p] = W[st][b]; p += M[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
    if (p < 3 || p > 2 * span - 3) { printf("tape\n"); return 2; } }
  return 0;
}
