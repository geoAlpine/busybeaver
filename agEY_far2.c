/* eyfar.c (agent EY, 2026-12-31): independent re-implementation of the closed-tape-language check of agEV_far.c,
 * with edge timestamps and an abstract-counterexample extractor.
 * Usage: eyfar TM dfafile MIRROR        env START=t (start from the real configuration at t), NOWIT=1 (no witness),
 *        WITMAX=k (print at most k steps of the witness, default 400), REAL=1 (track the real left tape along the witness)
 * Model.  Config (u,f,v): u = finite word left of head (DFA q = delta*(q0,u), leading 0s absorbed since delta(q0,0)=q0),
 * v = head cell and the cells to its right (infinite, blank tail).  Invariant: v in L(S(q,f)).
 * NFA states: S(q,f); P(q,c,j) (j = index of a left-moving transition); ACC (0-loop); chain states for START.
 * L(X) = infinite words with a run from X that reaches ACC (ACC has only the 0-loop, so the tail is 0^w).
 * Clauses (checked again, all of them, in a final verification pass after the fixpoint):
 *  INIT : 0^w in L(S(q0,A)) [edge S(q0,A)-0->ACC]  or START: chain S(sq,sf) -v0-> ... -> ACC.
 *  BASE : S(q,t) -c-> P(q,c,j) for every left-moving j=(s,r)->(w,L,t), every q, c.
 *  LEFT : succ_w(P(q,c,j)) contains succ_r(S(delta(q,c),s)).
 *  RIGHT: for (s,r)->(w,R,t): eps(S(delta(q,w),t)) contains succ_r(S(q,s)).
 *  EPS  : for Z in eps(Y): succ_b(Y) contains succ_b(Z), b = 0,1.
 * HALT-FREE iff for every q and every halting (s,r), succ_r(S(q,s)) has no live state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint64_t W;
static int NS, NW, n, nst, nS, nP, nl, ACC, q0;
static W *sc[2], *ep;              /* succ rows (all NS), eps rows (nS) */
static uint32_t *tm_s[2], *tm_e;   /* timestamps (0 = absent) */
static uint32_t clk = 1;
static int (*d)[2];
static int tw[8][2], tdir[8][2], tto[8][2];
static int lm[16][2];
#define ROW(a, i) ((a) + (size_t)(i) * NW)
#define TS(a, i, z) ((a)[(size_t)(i) * NS + (z)])
static int S(int q, int f) { return q * nst + f; }
static int P(int q, int c, int j) { return nS + (q * 2 + c) * nl + j; }
static int has(const W *r, int z) { return (r[z >> 6] >> (z & 63)) & 1; }
static int dopt_ts = 1;
/* OR src row into dst row; timestamp new bits; returns 1 if changed */
static int orrow(W *dst, const W *src, uint32_t *tsrow) {
  int ch = 0;
  for (int i = 0; i < NW; i++) { W nw = src[i] & ~dst[i]; if (!nw) continue; ch = 1; dst[i] |= nw;
    if (tsrow) while (nw) { int z = i * 64 + __builtin_ctzll(nw); nw &= nw - 1; tsrow[z] = clk++; } }
  return ch; }
static void setedge(int b, int x, int z) { W *r = ROW(sc[b], x); if (!has(r, z)) { r[z >> 6] |= (W)1 << (z & 63); if (dopt_ts) TS(tm_s[b], x, z) = clk++; } }
int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage\n"); return 2; }
  const char *tmd = argv[1]; int mirror = atoi(argv[3]);
  { const char *p = tmd; int s = 0; while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') tto[s][r] = -1; else { tw[s][r] = p[0] - '0'; tdir[s][r] = (p[1] == 'R') ? 1 : -1; if (mirror) tdir[s][r] = -tdir[s][r]; tto[s][r] = p[2] - 'A'; } p += 3; } s++; if (*p == '_') p++; } nst = s; }
  FILE *fd = fopen(argv[2], "r"); if (!fd || fscanf(fd, "%d %d", &n, &q0) != 2) return 2; d = malloc(sizeof(int[2]) * n);
  for (int q = 0; q < n; q++) if (fscanf(fd, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(fd);
  for (int q = 0; q < n; q++) for (int b = 0; b < 2; b++) if (d[q][b] < 0 || d[q][b] >= n) { printf("BAD dfa entry\n"); return 2; }
  if (d[q0][0] != q0) { printf("BAD dfa: d(q0,0) != q0\n"); return 2; }
  nl = 0; for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] < 0) { lm[nl][0] = s; lm[nl][1] = r; nl++; }
  long START = getenv("START") ? atol(getenv("START")) : 0; int sq = q0, sf = 0, svl = 0; unsigned char *sv = NULL;
  unsigned char *ltape = NULL; int lth = 0;  /* real left side at START (for REAL tracking), cells lo-1 .. h-1 */
  if (START) { int T = 1 << 20; unsigned char *tp = calloc(T, 1); int h = T / 2, st = 0, lo = h, hi = h;
    for (long t = 0; t < START; t++) { int c = tp[h]; if (tto[st][c] < 0) { printf("halted before START\n"); return 2; }
      tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; if (h < 2 || h > T - 3) { printf("START tape overflow\n"); return 2; } }
    sq = q0; for (int y = lo - 1; y < h; y++) sq = d[sq][tp[y]]; sf = st;
    svl = hi - h + 1; sv = malloc(svl + 1); for (int y = 0; y < svl; y++) sv[y] = tp[h + y]; while (svl > 0 && sv[svl - 1] == 0) svl--;
    lth = h - (lo - 1); ltape = malloc(lth + 1); for (int y = lo - 1; y < h; y++) ltape[y - (lo - 1)] = tp[y];
    fprintf(stderr, "START t=%ld q=%d f=%c |v|=%d\n", START, sq, 'A' + sf, svl); free(tp); }
  nS = n * nst; nP = n * 2 * nl; ACC = nS + nP; NS = ACC + 1 + (svl > 0 ? svl - 1 : 0); NW = (NS + 63) / 64;
  double mb = (double)NS * NW * 8 * 2 + (double)nS * NW * 8 + ((double)NS * NS * 2 + (double)nS * NS) * 4;
  if (getenv("NOTS")) { dopt_ts = 0; mb = (double)NS * NW * 8 * 2 + (double)nS * NW * 8; }
  fprintf(stderr, "dfa %d, NFA %d states, %.0f MB\n", n, NS, mb / 1e6); if (mb > 1.9e9) { printf("TOO BIG\n"); return 2; }
  sc[0] = calloc((size_t)NS * NW, 8); sc[1] = calloc((size_t)NS * NW, 8); ep = calloc((size_t)nS * NW, 8);
  if (dopt_ts) { tm_s[0] = calloc((size_t)NS * NS, 4); tm_s[1] = calloc((size_t)NS * NS, 4); tm_e = calloc((size_t)nS * NS, 4);
    if (!tm_s[0] || !tm_s[1] || !tm_e) { printf("alloc\n"); return 2; } }
  setedge(0, ACC, ACC);
  if (!START) setedge(0, S(q0, 0), ACC);
  else { int prev = S(sq, sf); for (int y = 0; y < svl; y++) { int nx = (y == svl - 1) ? ACC : ACC + 1 + y; setedge(sv[y], prev, nx); prev = nx; } if (svl == 0) setedge(0, prev, ACC); }
  for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) for (int j = 0; j < nl; j++) setedge(c, S(q, tto[lm[j][0]][lm[j][1]]), P(q, c, j));
  uint32_t base_clk = clk;   /* edges with ts < base_clk are INIT/BASE */
  /* fixpoint: passes with dirty flags (row changed since its last use) */
  char *dprev = malloc(NS), *dnow = calloc(NS, 1); memset(dprev, 1, NS);
  char *eprev = malloc(nS), *enow = calloc(nS, 1); memset(eprev, 1, nS);
  int pass = 0, ch = 1;
  while (ch) { ch = 0; pass++;
    for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) for (int j = 0; j < nl; j++) { int s = lm[j][0], r = lm[j][1], src = S(d[q][c], s), dst = P(q, c, j);
        if (!dprev[src] && !dnow[src]) continue;
        if (orrow(ROW(sc[tw[s][r]], dst), ROW(sc[r], src), dopt_ts ? &TS(tm_s[tw[s][r]], dst, 0) : NULL)) { ch = 1; dnow[dst] = 1; } }
    for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] > 0) for (int q = 0; q < n; q++) {
        int src = S(q, s); if (!dprev[src] && !dnow[src]) continue; int y = S(d[q][tw[s][r]], tto[s][r]);
        if (orrow(ROW(ep, y), ROW(sc[r], src), dopt_ts ? &TS(tm_e, y, 0) : NULL)) { ch = 1; enow[y] = 1; } }
    for (int y = 0; y < nS; y++) { W *e = ROW(ep, y); int all = eprev[y] || enow[y];
      for (int i = 0; i < NW; i++) { W x = e[i]; while (x) { int z = i * 64 + __builtin_ctzll(x); x &= x - 1; if (!all && !dprev[z] && !dnow[z]) continue; if (z == y) continue;
          int c0 = orrow(ROW(sc[0], y), ROW(sc[0], z), dopt_ts ? &TS(tm_s[0], y, 0) : NULL); int c1 = orrow(ROW(sc[1], y), ROW(sc[1], z), dopt_ts ? &TS(tm_s[1], y, 0) : NULL);
          if (c0 || c1) { ch = 1; dnow[y] = 1; } } } }
    { char *t = dprev; dprev = dnow; dnow = t; memset(dnow, 0, NS); t = eprev; eprev = enow; enow = t; memset(enow, 0, nS); }
  }
  /* verification pass: every clause, no flags */
  long viol = 0;
  for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) for (int j = 0; j < nl; j++) { int s = lm[j][0], r = lm[j][1]; W *a = ROW(sc[tw[s][r]], P(q, c, j)), *b = ROW(sc[r], S(d[q][c], s)); for (int i = 0; i < NW; i++) if (b[i] & ~a[i]) viol++;
    if (!has(ROW(sc[c], S(q, tto[s][r])), P(q, c, j))) viol++; }
  for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] > 0) for (int q = 0; q < n; q++) { W *a = ROW(ep, S(d[q][tw[s][r]], tto[s][r])), *b = ROW(sc[r], S(q, s)); for (int i = 0; i < NW; i++) if (b[i] & ~a[i]) viol++; }
  for (int y = 0; y < nS; y++) for (int z = 0; z < NS; z++) if (has(ROW(ep, y), z)) for (int b = 0; b < 2; b++) { W *a = ROW(sc[b], y), *bb = ROW(sc[b], z); for (int i = 0; i < NW; i++) if (bb[i] & ~a[i]) viol++; }
  if (!START) { if (!has(ROW(sc[0], S(q0, 0)), ACC)) viol++; }
  if (!has(ROW(sc[0], ACC), ACC)) viol++;
  for (int b = 0; b < 2; b++) for (int z = 0; z < NS; z++) if (has(ROW(sc[b], ACC), z) && !(b == 0 && z == ACC)) viol++;   /* ACC only loops on 0 */
  fprintf(stderr, "passes %d, verification violations %ld\n", pass, viol);
  if (viol) { printf("VERIFY-FAIL %ld\n", viol); return 3; }
  /* liveness */
  char *live = calloc(NS, 1); live[ACC] = 1; for (int lc = 1; lc;) { lc = 0; for (int x = 0; x < NS; x++) if (!live[x]) for (int b = 0; b < 2 && !live[x]; b++) { W *r = ROW(sc[b], x); for (int i = 0; i < NW && !live[x]; i++) { W m = r[i]; while (m) { int z = i * 64 + __builtin_ctzll(m); m &= m - 1; if (live[z]) { live[x] = 1; lc = 1; break; } } } } }
  int nlive = 0; for (int q = 0; q < n; q++) for (int s = 0; s < nst; s++) nlive += live[S(q, s)];
  int hq = -1, hs = -1, hr = -1, hz = -1;
  for (int q = 0; q < n && hq < 0; q++) for (int s = 0; s < nst && hq < 0; s++) for (int r = 0; r < 2 && hq < 0; r++) if (tto[s][r] < 0 && live[S(q, s)]) {
    W *e = ROW(sc[r], S(q, s)); for (int z = 0; z < NS; z++) if (has(e, z) && live[z]) { hq = q; hs = s; hr = r; hz = z; break; } }
  printf("%s passes=%d live(q,f)=%d of %d\n", hq < 0 ? "HALT-FREE" : "FAIL", pass, nlive, nS);
  if (hq < 0 || getenv("NOWIT") || !dopt_ts) return hq < 0 ? 0 : 1;
  /* ---- witness: halting config, walked back to INIT/START ---- */
  int CAP = 1 << 16; unsigned char *v = malloc(CAP); int *run = malloc(sizeof(int) * CAP); int len;  /* v[0..len-1], run[0..len] */
  { /* shortest path hz -> ACC */ int *par = malloc(sizeof(int) * NS), *pb = malloc(sizeof(int) * NS), *qu = malloc(sizeof(int) * NS); for (int i = 0; i < NS; i++) par[i] = -2; int qh = 0, qt = 0; qu[qt++] = hz; par[hz] = -1;
    while (qh < qt) { int x = qu[qh++]; if (x == ACC) break; for (int b = 0; b < 2; b++) { W *r = ROW(sc[b], x); for (int z = 0; z < NS; z++) if (has(r, z) && live[z] && par[z] == -2) { par[z] = x; pb[z] = b; qu[qt++] = z; } } }
    int path[100000], pbs[100000], k = 0; for (int x = ACC; x != hz; x = par[x]) { path[k] = x; pbs[k] = pb[x]; k++; }
    len = 0; v[len] = hr; run[0] = S(hq, hs); run[1] = hz; len = 1; for (int i = k - 1; i >= 0; i--) { v[len] = pbs[i]; run[len + 1] = path[i]; len++; } }
  /* configs are stored backwards */
  typedef struct { int q, f, len, dir; unsigned char *v; } cfg; int ncf = 0, cfcap = 1 << 14; cfg *cf = malloc(sizeof(cfg) * cfcap);
  int qq = hq, ff = hs;
  for (;;) {
    cf[ncf].q = qq; cf[ncf].f = ff; cf[ncf].len = len; cf[ncf].v = malloc(len); memcpy(cf[ncf].v, v, len); cf[ncf].dir = 0; ncf++;
    if (ncf >= cfcap) { printf("witness too long\n"); break; }
    int x0 = run[0], x1 = run[1]; uint32_t t01 = TS(tm_s[v[0]], x0, x1);
    if (t01 == 0) { printf("internal: missing edge\n"); return 4; }
    if (t01 < base_clk) {
      if (x1 >= ACC) { /* INIT or chain */ cf[ncf - 1].dir = 9; break; }
      /* base edge into P(qq, v0, j) */ int rel = x1 - nS; int j = rel % nl; int qc = rel / nl; int c = qc % 2, qp = qc / 2;
      if (qp != qq || c != v[0] || tto[lm[j][0]][lm[j][1]] != ff) { printf("internal: base edge mismatch\n"); return 4; }
      int s = lm[j][0], r = lm[j][1], w = tw[s][r]; if (len < 2 || v[1] != w) { printf("internal: P edge symbol\n"); return 4; }
      int x2 = run[2]; uint32_t t12 = TS(tm_s[w], x1, x2); int src = S(d[qq][c], s);
      if (!has(ROW(sc[r], src), x2) || TS(tm_s[r], src, x2) >= t12) { printf("internal: LEFT reason\n"); return 4; }
      /* predecessor: (d[qq][c], s, r v[2..]) ; run: src, run[2..] */
      for (int i = 1; i < len - 1; i++) { v[i] = v[i + 1]; } v[0] = r; len -= 1; for (int i = 1; i <= len; i++) run[i] = run[i + 1]; run[0] = src;
      cf[ncf - 1].dir = -1; qq = d[qq][c]; ff = s; continue; }
    /* copied edge: find eps Z of x0 with ts < t01 and Z -v0-> x1 with ts < t01 */
    int Z = -1; for (int z = 0; z < NS; z++) if (has(ROW(ep, x0), z) && TS(tm_e, x0, z) < t01 && has(ROW(sc[v[0]], z), x1) && TS(tm_s[v[0]], z, x1) < t01) { Z = z; break; }
    if (Z < 0) { printf("internal: EPS reason\n"); return 4; }
    uint32_t te = TS(tm_e, x0, Z); int found = 0;
    for (int s = 0; s < nst && !found; s++) for (int r = 0; r < 2 && !found; r++) if (tto[s][r] == ff && tdir[s][r] > 0) for (int qp = 0; qp < n && !found; qp++) if (d[qp][tw[s][r]] == qq) {
      int src = S(qp, s); if (has(ROW(sc[r], src), Z) && TS(tm_s[r], src, Z) < te) { found = 1;
        if (len + 2 > CAP) { printf("witness word too long\n"); return 4; }
        for (int i = len; i > 0; i--) v[i] = v[i - 1]; v[0] = r; for (int i = len + 1; i > 0; i--) run[i + 1] = run[i]; run[1] = Z; run[0] = src; len++;
        cf[ncf - 1].dir = 1; qq = qp; ff = s; } }
    if (!found) { printf("internal: RIGHT reason\n"); return 4; }
  }
  /* stack analysis: pushes on right moves, pops on left moves; teleports = a pop that contradicts an earlier push */
  { int SC = 1 << 20; int *stc = malloc(sizeof(int) * SC), *stq = malloc(sizeof(int) * SC); int sp = 0; int need[1 << 16]; int needq[1 << 16]; int nneed = 0; int tele = 0;
    for (int k = ncf - 1, idx = 0; k > 0; k--, idx++) { cfg *a = &cf[k], *b = &cf[k - 1]; int r = a->v[0], s = a->f, w = tw[s][r];
      if (tdir[s][r] > 0) { stc[sp] = w; stq[sp] = a->q; sp++; if (d[a->q][w] != b->q) { printf("internal: right step q\n"); return 4; } }
      else { int c = b->v[0], qp = b->q; if (d[qp][c] != a->q || b->v[1] != w) { printf("internal: left step\n"); return 4; }
        if (sp > 0) { sp--; if (stc[sp] != c || stq[sp] != qp) { tele++; if (tele <= 10) printf("TELEPORT at step %d: pushed cell %d (q %d), popped as %d (q %d), stack depth %d\n", idx, stc[sp], stq[sp], c, qp, sp); } }
        else { if (nneed < (1 << 16)) { need[nneed] = c; needq[nneed] = qp; nneed++; } } } }
    printf("STACK: %d teleports; the trace reads %d cells of the start's left side\n", tele, nneed);
    if (!tele) { /* concretize: u* = x . need[nneed-1] ... need[0], with delta(x) = needq[nneed-1] (or sq if none) */
      int target = nneed ? needq[nneed - 1] : (START ? sq : q0);
      int *par = malloc(sizeof(int) * n), *pb = malloc(sizeof(int) * n), *qu = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) par[i] = -2; int qh = 0, qt = 0; qu[qt++] = q0; par[q0] = -1;
      while (qh < qt) { int x = qu[qh++]; for (int b = 0; b < 2; b++) { int y = d[x][b]; if (par[y] == -2) { par[y] = x; pb[y] = b; qu[qt++] = y; } } }
      if (par[target] == -2) printf("CONCRETE: target state unreachable\n");
      else { int xl = 0; static unsigned char xs[1 << 16]; for (int y = target; y != q0; y = par[y]) xs[xl++] = pb[y];
        int T = 1 << 20; unsigned char *tp = calloc(T, 1); int h = T / 2; int pos = h - 1; for (int i = nneed - 1; i >= 0; i--) tp[pos--] = 0; pos = h - nneed;
        for (int i = 0; i < xl; i++) tp[pos - 1 - i] = xs[i]; /* xs is reversed path: xs[0] = last symbol */
        for (int i = 0; i < nneed; i++) tp[h - 1 - i] = need[i];
        cfg *a0 = &cf[ncf - 1]; for (int i = 0; i < a0->len; i++) tp[h + i] = a0->v[i];
        int qchk = q0; for (int i = pos - xl; i < h; i++) qchk = d[qchk][tp[i]];
        printf("CONCRETE left side u* (last 80 cells): "); for (int i = (h - 80 > pos - xl ? h - 80 : pos - xl); i < h; i++) putchar('0' + tp[i]); printf("  dfa(u*)=%d (start q %d)\n", qchk, a0->q);
        int st = a0->f; long t; int halted = 0; for (t = 0; t < ncf + 5; t++) { int c = tp[h]; if (tto[st][c] < 0) { halted = 1; break; } tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; }
        printf("CONCRETE replay: %s after %ld steps (trace has %d steps)\n", halted ? "HALTS" : "does not halt", t, ncf - 1); } } }
  /* suffix concretization: the longest teleport-free tail of the trace, replayed on a concrete tape */
  { int best = -1; for (int m = 0; m < ncf; m++) { /* m = index from start; config cf[ncf-1-m] */
      int SC = ncf + 5; int *stc = malloc(sizeof(int) * SC), *stq = malloc(sizeof(int) * SC); int sp = 0, ok = 1;
      for (int k = ncf - 1 - m; k > 0 && ok; k--) { cfg *a = &cf[k], *b = &cf[k - 1]; int r = a->v[0], s = a->f, w = tw[s][r];
        if (tdir[s][r] > 0) { stc[sp] = w; stq[sp] = a->q; sp++; } else { if (sp > 0) { sp--; if (stc[sp] != b->v[0] || stq[sp] != b->q) ok = 0; } } }
      free(stc); free(stq); if (ok) { best = m; break; } }
    if (best >= 0) { int m = best; int nneed = 0; static int need[1 << 16], needq[1 << 16]; int SC = ncf + 5; int *stc = malloc(sizeof(int) * SC), *stq = malloc(sizeof(int) * SC); int sp = 0;
      for (int k = ncf - 1 - m; k > 0; k--) { cfg *a = &cf[k], *b = &cf[k - 1]; int r = a->v[0], s = a->f, w = tw[s][r];
        if (tdir[s][r] > 0) { stc[sp] = w; stq[sp] = a->q; sp++; } else { if (sp > 0) sp--; else { need[nneed] = b->v[0]; needq[nneed] = b->q; nneed++; } } }
      cfg *a0 = &cf[ncf - 1 - m]; int target = nneed ? needq[nneed - 1] : a0->q;
      int *par = malloc(sizeof(int) * n), *pb = malloc(sizeof(int) * n), *qu = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) par[i] = -2; int qh = 0, qt = 0; qu[qt++] = q0; par[q0] = -1;
      while (qh < qt) { int x = qu[qh++]; for (int b = 0; b < 2; b++) { int y = d[x][b]; if (par[y] == -2) { par[y] = x; pb[y] = b; qu[qt++] = y; } } }
      int T = 1 << 20; unsigned char *tp = calloc(T, 1); int h = T / 2; int xl = 0; static unsigned char xs[1 << 16]; for (int y = target; y != q0; y = par[y]) xs[xl++] = pb[y];
      for (int i = 0; i < nneed; i++) tp[h - 1 - i] = need[i]; for (int i = 0; i < xl; i++) tp[h - nneed - 1 - i] = xs[i];
      for (int i = 0; i < a0->len; i++) tp[h + i] = a0->v[i];
      int qchk = q0; for (int i = h - nneed - xl; i < h; i++) qchk = d[qchk][tp[i]];
      printf("SUFFIX: teleport-free from step %d of %d; concrete start: state %c, dfa(u*)=%d (abstract %d)\n  u* = ", m, ncf - 1, 'A' + a0->f, qchk, a0->q);
      for (int i = h - nneed - xl; i < h; i++) putchar('0' + tp[i]); printf("\n  v  = "); for (int i = 0; i < a0->len; i++) putchar('0' + a0->v[i]); printf("\n");
      int st = a0->f; long t; int halted = 0; for (t = 0; t < ncf + 5; t++) { int c = tp[h]; if (tto[st][c] < 0) { halted = 1; break; } tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; }
      printf("SUFFIX replay: %s after %ld steps (expected %d)\n", halted ? "HALTS" : "no halt", t, ncf - 1 - m); } }
  /* print forward; track the real left tape when REAL=1 (START only) */
  int WM = getenv("WITMAX") ? atoi(getenv("WITMAX")) : 400;
  printf("WITNESS %d configs (first = start; dir of the step that leads to the next config: +1 right, -1 left)\n", ncf);
  int LCAP = 1 << 20; unsigned char *lt = calloc(LCAP, 1); int lh = 0; int real = getenv("REAL") && START; int diverged = 0;
  if (real) { memcpy(lt, ltape, lth); lh = lth; }
  for (int k = ncf - 1, idx = 0; k >= 0; k--, idx++) { cfg *a = &cf[k];
    if (real && !diverged) { int qr = q0; for (int i = 0; i < lh; i++) qr = d[qr][lt[i]]; if (qr != a->q) { diverged = 1; printf("-- DIVERGES here: real left side has DFA state %d, abstract %d\n", qr, a->q); } }
    if ((idx < WM || k < 40) && (!getenv("WFROM") || (idx >= atoi(getenv("WFROM")) && idx <= atoi(getenv("WTO"))))) { printf("%5d q=%d %c |", idx, a->q, 'A' + a->f); if (real && !diverged) { int from = lh > 40 ? lh - 40 : 0; for (int i = from; i < lh; i++) putchar('0' + lt[i]); }
      printf(" [ "); for (int i = 0; i < a->len && i < 120; i++) putchar('0' + a->v[i]); printf(" ]\n"); }
    if (k > 0 && real && !diverged) { cfg *b = &cf[k - 1]; /* step a -> b */
      int r = a->v[0], s = a->f; int w = tw[s][r];
      if (tdir[s][r] > 0) { lt[lh++] = w; }
      else { int c = lh > 0 ? lt[lh - 1] : 0; if (lh > 0) lh--; if (b->v[0] != c) { diverged = 1; printf("-- DIVERGES at the left move after step %d: real cell %d, guessed %d\n", idx, c, b->v[0]); } } }
  }
  return 1; }
