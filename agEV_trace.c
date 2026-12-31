/* agEV_trace.c (agent EV): shortest abstract trace for the left-DFA abstraction (the system far.c closes).
 * Abstract config (q, f, v): q = DFA state of the side the DFA reads, v = explicit word from the head on (head cell first).
 * right move (f,r)->(w,R,t): (q,f,r v) -> (d(q,w), t, v); left move: (q,f,r v) -> (q',t, c w v) for all (q',c) with d(q',c)=q.
 * BFS from (q0, A, empty) until a target: dead DFA state (n-1) entered, or halting.  Prints the path.
 * Usage: trace dfa mirror MAXSTATES [names]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define VL 640
typedef struct { int q, f, len, par; unsigned char v[VL]; } node;
int tw[8][2], tdir[8][2], tto[8][2];
static node *nd; static long nn, cap; static long *ht; static long HS;
static uint64_t hsh(const node *a) { uint64_t h = 1469598103934665603ULL * (a->q + 1) ^ (a->f * 7919 + 17); for (int i = 0; i < a->len; i++) { h ^= a->v[i] + 3 * i; h *= 1099511628211ULL; } return h; }
static long find_or_add(node *a) { while (a->len > 0 && a->v[a->len - 1] == 0) a->len--;
  uint64_t h = hsh(a) % HS; while (ht[h] >= 0) { node *b = &nd[ht[h]]; if (b->q == a->q && b->f == a->f && b->len == a->len && !memcmp(b->v, a->v, a->len)) return -1; h = (h + 1) % HS; }
  if (nn >= cap) return -2; nd[nn] = *a; ht[h] = nn; return nn++; }
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC"; int mirror = atoi(argv[2]); cap = atol(argv[3]);
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; if (mirror) tdir[s][r] = -tdir[s][r]; } p += 3; } s++; if (*p == '_') p++; } }
  FILE *f = fopen(argv[1], "r"); int n, q0; if (fscanf(f, "%d %d", &n, &q0) != 2) return 2; int (*d)[2] = malloc(sizeof(int[2]) * n);
  for (int q = 0; q < n; q++) if (fscanf(f, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(f);
  char **nm = calloc(n, sizeof(char *)); if (argc > 4) { FILE *g = fopen(argv[4], "r"); char buf[256]; for (int q = 0; q < n && fgets(buf, 256, g); q++) { buf[strcspn(buf, "\n")] = 0; nm[q] = strdup(buf); } fclose(g); }
  int dead = getenv("NODEAD") ? -5 : n - 1;
  nd = malloc(sizeof(node) * cap); HS = cap * 2 + 1; ht = malloc(sizeof(long) * HS); memset(ht, -1, sizeof(long) * HS);
  node a = { q0, 0, 0, -1 };
  long START = getenv("START") ? atol(getenv("START")) : 0;
  if (START) { int TS0 = 1 << 16; unsigned char *tp = calloc(TS0, 1); int h = TS0 / 2, st = 0, lo = h, hi = h;
    for (long t = 0; t < START; t++) { int c = tp[h]; tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; }
    int q = q0; for (int y = lo - 1; y < h; y++) q = d[q][tp[y]]; a.q = q; a.f = st; a.len = hi + 2 - h; for (int y = 0; y < a.len; y++) a.v[y] = tp[h + y]; }
  find_or_add(&a);
  for (long i = 0; i < nn; i++) { node cur = nd[i]; int r = cur.len ? cur.v[0] : 0, s = cur.f;
    int hit = 0;
    if (cur.q == dead) hit = 1; else if (tto[s][r] < 0) hit = 2;
    if (hit) { printf("TARGET %s at node %ld\n", hit == 1 ? "DEAD" : "HALT", i); long k = i; int depth = 0;
      while (k >= 0) { node *b = &nd[k]; printf("%4d q=%3d [%-22s] %c | ", depth++, b->q, nm[b->q] ? nm[b->q] : "", 'A' + b->f); for (int y = 0; y < b->len && y < 100; y++) putchar('0' + b->v[y]); printf("\n"); k = b->par; if (depth > 400) break; }
      return 0; }
    int w = tw[s][r], t = tto[s][r]; node b; b.par = i; b.f = t;
    if (tdir[s][r] > 0) { b.q = d[cur.q][w]; b.len = cur.len ? cur.len - 1 : 0; memcpy(b.v, cur.v + 1, b.len); if (find_or_add(&b) == -2) break; }
    else { if (cur.len + 2 > VL) continue;
      for (int qq = 0; qq < n; qq++) for (int c = 0; c < 2; c++) if (d[qq][c] == cur.q) { b.q = qq; b.v[0] = c; b.v[1] = w; int L = cur.len ? cur.len - 1 : 0; memcpy(b.v + 2, cur.v + 1, L); b.len = L + 2; if (find_or_add(&b) == -2) goto out; } } }
 out:
  printf("no target within %ld nodes\n", nn); return 0; }
