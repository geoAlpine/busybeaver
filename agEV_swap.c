/* agEV_swap.c (agent EV): swap test for a left-DFA abstraction of F06.
 * Usage: swap dfafile mirror T1 SAMPLE K N
 * Runs F06 (mirrored if mirror=1) to T1 steps; every SAMPLE steps records (left word u, state f, right word v, q=dfa(u)),
 * and keeps up to K distinct left words per DFA state.  Then for every recorded config and every other left word u2 with
 * the same q, runs the plain TM from (u2, f, v) for N steps and reports HALT, XH (E0 with the original-orientation next six
 * cells 1101?0) and NEWQ (left-DFA state at the head never seen on the orbit).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1 << 14)
int tw[8][2], tdir[8][2], tto[8][2];
int n, q0, (*d)[2]; char *dseen;
typedef struct { int len; unsigned char *c; } word;
int main(int argc, char **argv) {
  const char *tm = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
  int mirror = atoi(argv[2]); long T1 = atol(argv[3]), SAMPLE = atol(argv[4]); int K = atoi(argv[5]); long N = atol(argv[6]);
  { const char *p = tm; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; if (mirror) tdir[s][r] = -tdir[s][r]; } p += 3; } s++; if (*p == '_') p++; } }
  FILE *f = fopen(argv[1], "r"); if (fscanf(f, "%d %d", &n, &q0) != 2) return 2; d = malloc(sizeof(int[2]) * n);
  for (int q = 0; q < n; q++) if (fscanf(f, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(f);
  dseen = calloc(n, 1); dseen[q0] = 1;
  word **samp = calloc(n, sizeof(word *)); int *ns = calloc(n, sizeof(int)); for (int q = 0; q < n; q++) samp[q] = calloc(K, sizeof(word));
  int ncf = 0, maxcf = (int)(T1 / SAMPLE) + 2; word *cu = calloc(maxcf, sizeof(word)), *cv = calloc(maxcf, sizeof(word)); int *cf = calloc(maxcf, sizeof(int)), *cq = calloc(maxcf, sizeof(int));
  unsigned char *tp = calloc(TS, 1); int *qs = malloc(sizeof(int) * TS); for (int i = 0; i < TS; i++) qs[i] = q0;
  int h = TS / 2, st = 0, lo = h, hi = h;
  for (long t = 0; t < T1; t++) {
    int c = tp[h], q = qs[h];
    if (t % SAMPLE == 0) { int a = lo - 1, b = hi + 1;
      word u = { h - a, malloc(h - a + 1) }; memcpy(u.c, tp + a, h - a); word v = { b - h + 1, malloc(b - h + 2) }; memcpy(v.c, tp + h, b - h + 1);
      cu[ncf] = u; cv[ncf] = v; cf[ncf] = st; cq[ncf] = q; ncf++;
      int dup = 0; for (int i = 0; i < ns[q]; i++) { /* compare after stripping leading zeros */
        word *w = &samp[q][i]; int i1 = 0, i2 = 0; while (i1 < w->len && !w->c[i1]) i1++; while (i2 < u.len && !u.c[i2]) i2++;
        if (w->len - i1 == u.len - i2 && !memcmp(w->c + i1, u.c + i2, u.len - i2)) { dup = 1; break; } }
      if (!dup && ns[q] < K) samp[q][ns[q]++] = u; }
    if (tto[st][c] < 0) { printf("orbit halted?\n"); return 1; }
    int w = tw[st][c]; tp[h] = w; if (tdir[st][c] > 0) { qs[h + 1] = d[q][w]; dseen[d[q][w]] = 1; h++; } else h--;
    st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; if (h < 100 || h > TS - 100) { printf("tape\n"); return 1; } }
  long tot = 0, nh = 0, nx = 0, nq = 0; int shown = 0;
  int RAND = getenv("RAND") ? atoi(getenv("RAND")) : 0; srand(12345);
  int *pc = calloc(2 * n, sizeof(int)), *pq = malloc(sizeof(int) * 2 * n), *pb = malloc(sizeof(int) * 2 * n), *ps = calloc(n + 1, sizeof(int));
  for (int q = 0; q < n; q++) for (int b = 0; b < 2; b++) if (dseen[q] && dseen[d[q][b]]) ps[d[q][b] + 1]++;
  for (int q = 0; q < n; q++) ps[q + 1] += ps[q];
  { int *fill = calloc(n, sizeof(int)); for (int q = 0; q < n; q++) for (int b = 0; b < 2; b++) if (dseen[q] && dseen[d[q][b]]) { int z = d[q][b]; pq[ps[z] + fill[z]] = q; pb[ps[z] + fill[z]] = b; fill[z]++; } }
  if (RAND) for (int q = 0; q < n; q++) { ns[q] = 0; if (!dseen[q]) continue;
    for (int k = 0; k < K; k++) { unsigned char buf[TS / 4]; int len = 0, z = q, ok = 0;
      for (int tries = 0; tries < 50 && !ok; tries++) { len = 0; z = q;
        while (len < RAND) { int np = ps[z + 1] - ps[z]; if (!np) break; int pick = ps[z] + rand() % np; buf[TS / 4 - 1 - len] = pb[pick]; len++; z = pq[pick];
          if (z == q0 && len > 4 && rand() % 4 == 0) { ok = 1; break; } } }
      if (ok) { word w = { len + 4, calloc(len + 4, 1) }; memcpy(w.c + 4, buf + TS / 4 - len, len); samp[q][ns[q]++] = w; } } }
  for (int i = 0; i < ncf; i++) { int q = cq[i];
    for (int j = 0; j < ns[q]; j++) { word *u2 = &samp[q][j];
      if (u2->len == cu[i].len && !memcmp(u2->c, cu[i].c, u2->len)) continue;
      memset(tp, 0, TS); int H = TS / 2; memcpy(tp + H - u2->len, u2->c, u2->len); memcpy(tp + H, cv[i].c, cv[i].len);
      int s = cf[i], L = H - u2->len, R = H + cv[i].len; for (int y = 0; y < TS; y++) qs[y] = q0;
      { int qq = q0; for (int y = L; y < H; y++) { qs[y] = qq; qq = d[qq][tp[y]]; } qs[H] = qq; if (qq != q) { printf("BUG q\n"); return 1; } }
      int ev = 0; long t; tot++;
      for (t = 0; t < N; t++) { int c = tp[H], qq = qs[H];
        if (!dseen[qq]) { ev = 3; break; }
        if (tto[s][c] < 0) { ev = 1; break; }
        if (s == 4 && c == 0) { int dr = mirror ? -1 : 1; if (tp[H + dr] == 1 && tp[H + 2 * dr] == 1 && tp[H + 3 * dr] == 0 && tp[H + 4 * dr] == 1 && tp[H + 6 * dr] == 0) { ev = 2; break; } }
        int w = tw[s][c]; tp[H] = w; if (tdir[s][c] > 0) { qs[H + 1] = d[qq][w]; H++; } else H--;
        s = tto[s][c]; if (H < 50 || H > TS - 50) break; }
      if (ev == 1) nh++; else if (ev == 2) nx++; else if (ev == 3) nq++;
      if (ev && shown < 30) { shown++; printf("%s cfg=%d q=%d st=%c after %ld steps\n  u =", ev == 1 ? "HALT" : ev == 2 ? "XH" : "NEWQ", i, q, 'A' + cf[i], t);
        int a = 0; while (a < cu[i].len && !cu[i].c[a]) a++; for (int y = (cu[i].len - a > 80 ? cu[i].len - 80 : a); y < cu[i].len; y++) putchar('0' + cu[i].c[y]);
        printf("\n  u2="); a = 0; while (a < u2->len && !u2->c[a]) a++; for (int y = (u2->len - a > 80 ? u2->len - 80 : a); y < u2->len; y++) putchar('0' + u2->c[y]);
        printf("\n  v ="); for (int y = 0; y < cv[i].len && y < 80; y++) putchar('0' + cv[i].c[y]); printf("\n"); } } }
  printf("SWAPS %ld: HALT %ld XH %ld NEWQ %ld (configs %d)\n", tot, nh, nx, nq, ncf);
  return 0; }
