/* agK_hgrid.c (agent K): candidate 1.  Home configurations  $ 11 (11)^n 01011 [A0] R $  (left counter all ones,
 * so it overflows in this cycle) with every right counter R of k words (100 = digit 1, 000 = digit 0, lowest digit
 * next to the head), k <= KMAX.  Prints the right values (as k-bit numbers, low digit first) that halt within N steps.
 *   ./agK_hgrid NMAX KMAX N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
int main(int c, char **v) {
  int NMAX = atoi(v[1]), KMAX = atoi(v[2]); long long N = atoll(v[3]);
  int W[6][2], M[6][2], S[6][2], H[6][2];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = SP + st * 7 + 3 * k; H[st][k] = f[0] == '-'; W[st][k] = H[st][k] ? 0 : f[0] - '0'; M[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  long span = 1L << 22; unsigned char *t = malloc(2 * span);
  for (int n = 0; n <= NMAX; n++) for (int k = 0; k <= KMAX; k++) {
    int nh = 0; printf("n=%d k=%d halting:", n, k);
    for (long x = 0; x < (1L << k); x++) {
      if (k && !((x >> (k - 1)) & 1)) continue;   /* top digit 1 (else it is a shorter counter) */
      memset(t, 0, 2 * span); long p = span; int q = 0;
      t[p + q++] = 1; t[p + q++] = 1; for (int i = 0; i < n; i++) { t[p + q++] = 1; t[p + q++] = 1; }
      const char *mid = "01011"; for (int i = 0; i < 5; i++) t[p + q++] = mid[i] - '0';
      long h = p + q; q++;
      for (int i = 0; i < k; i++) { t[p + q] = (x >> i) & 1; q += 3; }
      long pos = h; int st = 0; long long i; int halted = 0;
      for (i = 0; i < N; i++) { int b = t[pos]; if (H[st][b]) { halted = 1; break; } t[pos] = W[st][b]; pos += M[st][b]; st = S[st][b]; if (pos < 1 || pos > 2 * span - 2) break; }
      if (halted) { nh++; if (nh <= 12) { printf(" "); for (int j = 0; j < k; j++) putchar('0' + ((x >> j) & 1)); printf("(%lld)", i); } }
    }
    printf("  total %d\n", nh);
  }
}
