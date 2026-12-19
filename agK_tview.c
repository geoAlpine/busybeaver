/* agK_tview.c (agent K): from TAPE (as agK_run), print the tape as runs at every step where state Q reads 0
 * ('*' = every step), from step T0 to T1, at most MAXL lines.  ./agK_tview TAPE T0 T1 Q MAXL */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
int main(int c, char **v) { const char *T = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]); char Q = v[4][0]; long ML = atol(v[5]);
  int W[6][2], M[6][2], S[6][2], H[6][2];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; M[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  long span = 1L << 24; unsigned char *t = calloc(2 * span, 1); long p = span; int st = 0; long L = strlen(T); while (L && (T[L-1]=='\n')) L--;
  for (long i = 0; i < L; i++) { char ch = T[i]; if (ch == '0' || ch == '1') t[span + i] = ch - '0'; else if (ch >= 'a' && ch <= 'f') { p = span + i; st = ch - 'a'; } else { p = span + i; st = ch - 'A'; t[span + i] = 1; } }
  long lo = span, hi = span + L - 1, nl = 0;
  for (long long i = 0; i < T1; i++) { int b = t[p];
    if (i >= T0 && (Q == '*' || (st == Q - 'A' && b == 0))) { printf("%lld %c %ld: ", i, 'A' + st, p - lo);
      if (getenv("RAW")) { long a = p - atol(getenv("RAW")); if (a < lo) a = lo; for (long q = a; q <= hi; q++) putchar(q == p ? (char)('a' + st) : (char)('0' + t[q])); printf("\n"); if (++nl >= ML) return 0; goto stepit; }
      for (long q = lo; q <= hi;) { if (q == p) { printf("[%c%d] ", 'A' + st, t[q]); q++; continue; } long r = q; while (r <= hi && r != p && t[r] == t[q]) r++; printf("%d^%ld ", t[q], r - q); q = r; } printf("\n"); if (++nl >= ML) return 0; }
    stepit:
    if (H[st][b]) { printf("HALT %lld\n", i); return 0; }
    t[p] = W[st][b]; p += M[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p; }
}
