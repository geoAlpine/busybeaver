/* agEV_seen.c: run F06 (mirror optional) for T steps, write the DFA states of all left prefixes ever computed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<16)
int tw[8][2], tdir[8][2], tto[8][2];
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC"; int mirror = atoi(argv[2]); long T = atol(argv[3]); long START = argc > 5 ? atol(argv[5]) : 0;
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; if (mirror) tdir[s][r] = -tdir[s][r]; } p += 3; } s++; if (*p == '_') p++; } }
  FILE *f = fopen(argv[1], "r"); int n, q0; if (fscanf(f, "%d %d", &n, &q0) != 2) return 2; int (*d)[2] = malloc(sizeof(int[2]) * n);
  for (int q = 0; q < n; q++) if (fscanf(f, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(f);
  char *seen = calloc(n, 1); seen[q0] = 1; unsigned char *tp = calloc(TS, 1); int *qs = malloc(sizeof(int) * TS); for (int i = 0; i < TS; i++) qs[i] = q0;
  int h = TS / 2, st = 0;
  for (long t = 0; t < T; t++) {
    if (t == START && START) { memset(seen, 0, n); seen[q0] = 1; int lo = 10; while (lo < h && !tp[lo]) lo++; int qq = q0; for (int y = lo - 1; y <= h; y++) { qs[y] = qq; seen[qq] = 1; if (y < h) qq = d[qq][tp[y]]; } }
    int c = tp[h], q = qs[h]; if (tto[st][c] < 0) return 1; int w = tw[st][c]; tp[h] = w;
    if (tdir[st][c] > 0) { qs[h + 1] = d[q][w]; seen[d[q][w]] = 1; h++; } else h--; st = tto[st][c]; if (h < 10 || h > TS - 10) return 3; }
  FILE *g = fopen(argv[4], "w"); int k = 0; for (int q = 0; q < n; q++) if (seen[q]) { fprintf(g, "%d\n", q); k++; } fclose(g); fprintf(stderr, "seen %d of %d\n", k, n); return 0; }
