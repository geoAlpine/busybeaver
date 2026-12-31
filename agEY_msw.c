/* msw.c (agent EY): random exploration of the left-DFA abstraction on concrete tapes.
 * From the real configuration at START, run F06; at a left move, with probability 1/P, replace the whole left side u
 * (cells left of the head) by a random word u' with dfa(u') = dfa(u), drawn by a backward random walk from dfa(u) to q0
 * (length cap LCAP).  Stop at halt or X_H.  usage: msw dfa MIRROR START P NSTEPS RUNS seed [LCAP] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<20)
int tw[8][2], tdir[8][2], tto[8][2];
static unsigned char base[TS], tp[TS]; static int qs[TS];
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC"; int mirror = atoi(argv[2]); long START = atol(argv[3]); long P = atol(argv[4]); long NST = atol(argv[5]); int RUNS = atoi(argv[6]); srand(atoi(argv[7])); int LCAP = argc > 8 ? atoi(argv[8]) : 4000;
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; if (mirror) tdir[s][r] = -tdir[s][r]; tto[s][r] = p[2] - 'A'; } p += 3; } s++; if (*p == '_') p++; } }
  FILE *f = fopen(argv[1], "r"); int n, q0; if (fscanf(f, "%d %d", &n, &q0) != 2) return 2; int (*d)[2] = malloc(sizeof(int[2]) * n); for (int q = 0; q < n; q++) if (fscanf(f, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(f);
  int *pc = calloc(n, sizeof(int)), (*pr)[2 * 64] = NULL; /* predecessor lists */
  int **pl = malloc(sizeof(int *) * n); for (int q = 0; q < n; q++) pl[q] = malloc(sizeof(int) * 2 * n);
  for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) { int y = d[q][c]; pl[y][pc[y]++] = q * 2 + c; } (void)pr;
  int h0 = TS / 2, st0 = 0; for (long t = 0; t < START; t++) { int c = base[h0]; base[h0] = tw[st0][c]; h0 += tdir[st0][c]; st0 = tto[st0][c]; }
  long halts = 0, xh = 0, swaps = 0; unsigned char *buf = malloc(LCAP + 10); static unsigned char oldl[80];
  for (int run = 0; run < RUNS; run++) {
    memcpy(tp, base, TS); int h = h0, st = st0; int lo = 0; /* recompute qs */
    int q = q0; for (int y = 10; y <= h; y++) { qs[y] = q; q = d[q][tp[y]]; } for (int y = 0; y < 10; y++) qs[y] = q0;
    long t; int res = 0; long nsw = 0, lastsw = -1;
    for (t = 0; t < NST; t++) { int c = tp[h]; int qq = qs[h];
      if (tto[st][c] < 0) { res = 1; break; }
      if (mirror ? 0 : 0) {}
      if (st == 4 && c == 0) { int dd = tdir[st][c]; if (tp[h+dd]==1 && tp[h+2*dd]==1 && tp[h+3*dd]==0 && tp[h+4*dd]==1 && tp[h+6*dd]==0) { res = 2; break; } }
      int w = tw[st][c], dr = tdir[st][c]; tp[h] = w;
      if (dr > 0) { qs[h + 1] = d[qq][w]; h++; }
      else { /* left move; maybe swap the left side of the new head position: cells < h (old h-1 becomes head) */
        h--;
        if (rand() % P == 0 && !(getenv("NODEAD") && qs[h] == n - 1)) { int target = qs[h]; /* dfa state of cells left of new head */ int len = 0, cur = target, ok = 0;
          while (len < LCAP) { if (cur == q0 && (rand() & 1)) { ok = 1; break; } if (pc[cur] == 0) break; int k = pl[cur][rand() % pc[cur]]; buf[len++] = k & 1; cur = k >> 1; }
          if (ok && h - len > 20) { for (int y = h - 70; y < h; y++) oldl[y - (h - 70)] = tp[y]; for (int y = 10; y < h - len; y++) tp[y] = 0; for (int i = 0; i < len; i++) tp[h - 1 - i] = buf[i];
            int q2 = q0; for (int y = 10; y <= h; y++) { qs[y] = q2; if (y < h) q2 = d[q2][tp[y]]; } if (qs[h] != target) { printf("bug\n"); return 3; } nsw++; lastsw = t; if (getenv("VERB")) { printf("  swap %ld at step %ld st=%c head-cell=%d\n    old: ", nsw, t, 'A'+tto[st][c], tp[h]); for (int y = h - 70; y < h; y++) putchar('0'+oldl[y - (h - 70)]); printf("\n    new: "); for (int y = h - 70; y < h; y++) putchar('0'+tp[y]); printf("\n    right: "); for (int y = h; y < h + 70; y++) putchar('0'+tp[y]); printf("\n"); } } } }
      st = tto[st][c]; if (h < 20 || h > TS - 20) { res = 3; break; } }
    swaps += nsw; if (res == 1) halts++; if (res == 2) xh++;
    if (res && res < 3 && halts + xh <= 50) printf("run %d: %s at step %ld after %ld swaps (last swap at %ld)\n", run, res == 1 ? "HALT" : "X_H", t, nsw, lastsw); }
  printf("runs=%d swaps=%ld halts=%ld X_H=%ld\n", RUNS, swaps, halts, xh); return 0; }
