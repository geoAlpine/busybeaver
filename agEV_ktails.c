/* agEV_ktails.c (agent EV): learn a left-side DFA for F06 by k-tails state merging on the trie of all left prefixes seen on the
 * orbit between START and START+T, then fold (merge the children of merged states) until deterministic.
 * Missing transitions go to a dead state.  Any DFA is sound for far.c; this one only aims to be a good partition.
 * Usage: ktails mirror START T k out.dfa
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TS (1 << 16)
int tw[8][2], tdir[8][2], tto[8][2];
static int (*ch)[2]; static long nn, cap;
static int child(int x, int b) { if (ch[x][b] < 0) { if (nn >= cap) { cap *= 2; ch = realloc(ch, sizeof(int[2]) * cap); } ch[nn][0] = ch[nn][1] = -1; ch[x][b] = nn++; } return ch[x][b]; }
static int *par, (*rc)[2]; static int fnd(int x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; }
static int *stk; static long sp, scap;
static void push(int a, int b) { if (sp + 2 > scap) { scap *= 2; stk = realloc(stk, sizeof(int) * scap); } stk[sp++] = a; stk[sp++] = b; }
static void unify_all(void) { while (sp) { int b = fnd(stk[--sp]), a = fnd(stk[--sp]); if (a == b) continue; par[b] = a;
    for (int t = 0; t < 2; t++) if (rc[b][t] >= 0) { if (rc[a][t] < 0) rc[a][t] = rc[b][t]; else push(rc[a][t], rc[b][t]); } } }
static int cmpu(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC"; int mirror = atoi(argv[1]); long START = atol(argv[2]), T = atol(argv[3]); int K = atoi(argv[4]);
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; if (mirror) tdir[s][r] = -tdir[s][r]; } p += 3; } s++; if (*p == '_') p++; } }
  cap = 1 << 20; ch = malloc(sizeof(int[2]) * cap); nn = 1; ch[0][0] = 0; ch[0][1] = -1;   /* root: blank self loop */
  unsigned char *tp = calloc(TS, 1); int *qs = malloc(sizeof(int) * TS); int h = TS / 2, st = 0;
  for (long t = 0; t < START; t++) { int c = tp[h]; tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; }
  { int q = 0; for (int y = 0; y <= h; y++) { qs[y] = q; if (y < h) q = child(q, tp[y]); } }
  for (long t = 0; t < T; t++) { int c = tp[h]; if (tto[st][c] < 0) return 1; int w = tw[st][c]; tp[h] = w;
    if (tdir[st][c] > 0) { qs[h + 1] = child(qs[h], w); h++; } else h--; st = tto[st][c]; if (h < 10 || h > TS - 10) return 3;
    if (nn > 60000000) { fprintf(stderr, "trie cap at t=%ld\n", t); break; } }
  fprintf(stderr, "trie nodes %ld\n", nn);
  uint64_t *s0 = calloc(nn, 8), *s1 = malloc(8 * nn);
  for (int j = 1; j <= K; j++) { for (long x = 0; x < nn; x++) { uint64_t a = ch[x][0] < 0 ? 0x9e3779b97f4a7c15ULL : s0[ch[x][0]] * 3 + 1, b = ch[x][1] < 0 ? 0x7f4a7c159e3779b9ULL : s0[ch[x][1]] * 5 + 7;
      uint64_t z = a * 0xff51afd7ed558ccdULL ^ (b + 0x632be59bd9b4e019ULL) * 0xc4ceb9fe1a85ec53ULL; z ^= z >> 31; s1[x] = z; } uint64_t *tmp = s0; s0 = s1; s1 = tmp; }
  memcpy(s1, s0, 8 * nn); qsort(s1, nn, 8, cmpu); long nc = 0; for (long i = 0; i < nn; i++) if (!i || s1[i] != s1[i - 1]) s1[nc++] = s1[i];
  int *cls = malloc(sizeof(int) * nn); for (long x = 0; x < nn; x++) { uint64_t key = s0[x]; long lo = 0, hi = nc - 1; while (lo < hi) { long m = (lo + hi) / 2; if (s1[m] < key) lo = m + 1; else hi = m; } cls[x] = lo; }
  fprintf(stderr, "k-tails classes %ld\n", nc);
  par = malloc(sizeof(int) * nc); rc = malloc(sizeof(int[2]) * nc); for (long i = 0; i < nc; i++) { par[i] = i; rc[i][0] = rc[i][1] = -1; }
  scap = 1 << 20; stk = malloc(sizeof(int) * scap); sp = 0;
  for (long x = 0; x < nn; x++) for (int b = 0; b < 2; b++) if (ch[x][b] >= 0) { int a = fnd(cls[x]), y = fnd(cls[ch[x][b]]); if (rc[a][b] < 0) rc[a][b] = y; else { push(rc[a][b], y); unify_all(); } }
  int *id = malloc(sizeof(int) * nc); int n = 0; int r0 = fnd(cls[0]); id[r0] = n++; for (long i = 0; i < nc; i++) if (fnd(i) == i && i != r0) id[i] = n++;
  FILE *g = fopen(argv[5], "w"); fprintf(g, "%d 0\n", n + 1); int *row = malloc(sizeof(int) * nc);
  for (long i = 0; i < nc; i++) row[i] = -1; row[0] = r0; { int k = 1; for (long i = 0; i < nc; i++) if (fnd(i) == i && i != r0) row[k++] = i; }
  for (int k = 0; k < n; k++) { int a = row[k]; int t0 = rc[a][0] >= 0 ? id[fnd(rc[a][0])] : n, t1 = rc[a][1] >= 0 ? id[fnd(rc[a][1])] : n; fprintf(g, "%d %d\n", t0, t1); }
  fprintf(g, "%d %d\n", n, n); fclose(g); fprintf(stderr, "DFA states %d (+dead)\n", n); return 0; }
