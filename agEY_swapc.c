/* swapc.c (agent EY): take real F06 configurations at times t = T0 + i*DT (i < NS); parse the left side as
 * 0* (11010)^a 11 C U' where C = maximal aligned (00|11)* run after the prefix; replace (a, C) by (a', C') with
 * a' in 1..A and C' random of length d' in 1..DMAX (pairs), keep everything right of C; run N plain steps.
 * Reports halts and the first X_H (E reading 0 with next cells 1101?0).  usage: swapc T0 DT NS A DMAX N seed */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<21)
int tw[8][2], tdir[8][2], tto[8][2];
static unsigned char tp[TS], tq[TS];
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; } p += 3; } s++; if (*p == '_') p++; } }
  long T0 = atol(argv[1]), DT = atol(argv[2]); int NSMP = atoi(argv[3]), A = atoi(argv[4]), DMAX = atoi(argv[5]); long N = atol(argv[6]); srand(atoi(argv[7]));
  int h = TS / 2, st = 0, lo = h, hi = h; long t = 0; long halts = 0, xh = 0, runs = 0, skipped = 0;
  for (int i = 0; i < NSMP; i++) { long target = T0 + i * DT;
    for (; t < target; t++) { int c = tp[h]; tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; }
    /* parse */ int x = lo; while (x < h && tp[x] == 0) x++; int a = 0; while (x + 5 <= h && !memcmp((char[]){1,1,0,1,0}, tp + x, 0) && tp[x]==1&&tp[x+1]==1&&tp[x+2]==0&&tp[x+3]==1&&tp[x+4]==0) { a++; x += 5; }
    if (a == 0 || x + 2 > h || tp[x] != 1 || tp[x + 1] != 1) { skipped++; continue; } x += 2; int c0 = x;
    while (x + 2 <= h && tp[x] == tp[x + 1]) x += 2; int c1 = x; /* C = [c0,c1) ; rest from c1 */
    for (int trial = 0; trial < 4; trial++) { int a2 = 1 + rand() % A, d2 = 1 + rand() % DMAX;
      memset(tq, 0, TS); int y = TS / 2 - (c1 - lo) - 100; /* build new tape: prefix, C', then the real cells from c1 to hi */
      int base = TS / 4; int p = base; for (int k = 0; k < a2; k++) { tq[p++] = 1; tq[p++] = 1; tq[p++] = 0; tq[p++] = 1; tq[p++] = 0; } tq[p++] = 1; tq[p++] = 1;
      for (int k = 0; k < d2; k++) { int b = rand() & 1; tq[p++] = b; tq[p++] = b; }
      int off = p - c1; for (int z = c1; z <= hi; z++) tq[z + off] = tp[z]; int hh = h + off, s2 = st; (void)y;
      if (hh <= p - 1 && h < c1) { skipped++; continue; }  /* head inside C: skip */
      runs++; long u; int bad = 0;
      for (u = 0; u < N; u++) { int c = tq[hh]; if (tto[s2][c] < 0) { halts++; bad = 1; break; }
        if (s2 == 4 && c == 0 && tq[hh+1]==1 && tq[hh+2]==1 && tq[hh+3]==0 && tq[hh+4]==1 && tq[hh+6]==0) { xh++; bad = 2; break; }
        tq[hh] = tw[s2][c]; hh += tdir[s2][c]; s2 = tto[s2][c]; if (hh < 10 || hh > TS - 10) { bad = 3; break; } }
      if (bad && bad < 3 && (halts + xh) <= 10) printf("%s at t0=%ld (a=%d C=%d pairs -> a'=%d d'=%d) after %ld steps\n", bad == 1 ? "HALT" : "X_H", target, a, (c1 - c0) / 2, a2, d2, u); } }
  printf("runs=%ld skipped=%ld halts=%ld X_H=%ld\n", runs, skipped, halts, xh); return 0; }
