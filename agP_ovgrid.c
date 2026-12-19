/* agP_ovgrid.c (agent P, 2026-12-19): candidate 1.  Overflow homes with a clean, fully aligned right:
 *   $ 11 (11)^N z 1011 [A0] (y_j 0 0)^D $     (X = 2^N - 1, Y = any D-digit number, beyond: blank)
 * for every Y in [0, 2^D), run at most S steps and report, per (z, t1(Y)), how many halt and the largest halting
 * time.  Prediction (AGP): z = 0 halts iff t1(Y) >= N+2;  z = 1 halts iff t1(Y) == N  (within the chain).
 *   ./agP_ovgrid NMAX DEXTRA S */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
int main(int c, char **v) {
  int NMAX = atoi(v[1]), DX = atoi(v[2]); long long S = atoll(v[3]);
  int W[6][2], M[6][2], St[6][2], H[6][2];
  for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = SP + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; M[s][k] = f[1] == 'R' ? 1 : -1; St[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
  long span = 1L << 22; unsigned char *t = malloc(2 * span);
  for (int N = 1; N <= NMAX; N++) for (int z = 0; z < 2; z++) {
    int D = N + DX; long cntH[64] = {0}, cnt[64] = {0}; long long mx[64] = {0};
    for (long Y = 0; Y < (1L << D); Y++) {
      memset(t, 0, 2 * span); long q = span; t[q++] = 1; t[q++] = 1;
      for (int i = 0; i < N; i++) { t[q++] = 1; t[q++] = 1; }
      t[q++] = z; t[q++] = 1; t[q++] = 0; t[q++] = 1; t[q++] = 1;
      long p = q; for (int j = 0; j < D; j++) t[p + 1 + 3 * j] = (Y >> j) & 1;
      int st = 0, tl = 0; while (tl < D && ((Y >> tl) & 1)) tl++;
      long long i; int halted = 0;
      for (i = 0; i < S; i++) { int b = t[p]; if (H[st][b]) { halted = 1; break; } t[p] = W[st][b]; p += M[st][b]; st = St[st][b]; if (p < 2 || p > 2 * span - 3) break; }
      cnt[tl]++; if (halted) { cntH[tl]++; if (i > mx[tl]) mx[tl] = i; }
    }
    for (int k = 0; k <= D; k++) if (cnt[k]) printf("N=%d z=%d t1(Y)=%d: %ld/%ld halt (max time %lld)%s\n", N, z, k, cntH[k], cnt[k], mx[k],
        ((z == 0 && k >= N + 2) || (z == 1 && k == N)) ? "  [predicted halt]" : "");
  }
}
