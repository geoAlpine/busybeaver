/* agEV_halt.c: plain TM run, prints the halting step or -1 within N steps. */
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) { const char *p = argv[1]; long N = atol(argv[2]); int tw[8][2], td[8][2], tt[8][2], s = 0;
  while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tt[s][r] = -1; else { tw[s][r] = p[0] - '0'; td[s][r] = p[1] == 'R' ? 1 : -1; tt[s][r] = p[2] - 'A'; } p += 3; } s++; if (*p == '_') p++; }
  static unsigned char tp[1 << 20]; int h = 1 << 19, st = 0;
  for (long t = 0; t < N; t++) { int c = tp[h]; if (tt[st][c] < 0) { printf("%ld\n", t); return 0; } tp[h] = tw[st][c]; h += td[st][c]; st = tt[st][c]; if (h < 1 || h >= (1 << 20) - 1) { printf("-2\n"); return 0; } }
  printf("-1\n"); return 0; }
