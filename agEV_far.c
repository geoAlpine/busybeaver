/* agEV_far.c (agent EV, 2026-12-31): closed-tape-language check for a TM: a DFA on one side + the least NFA on the other.
 * Usage: agEV_far TM dfafile [MIRROR [names]]     (MIRROR=1: the DFA reads the tape from the right end; TM reflected)
 *   env START=t   start from the real configuration at time t instead of the blank tape (the INIT chain is that word)
 *   env CONC=N    afterwards run the TM N steps from the blank tape and check every configuration with t >= START against
 *                 the invariant (live (q,f)); CHK=k additionally runs the NFA on the right word every k steps (soundness test)
 *   dfafile: "n q0" then n lines "d0 d1" (d[q0][0] must be q0).  names: one name per DFA state; the last state = dead.
 * Abstraction: a configuration (u, f, v) (u = cells left of head, v = head cell and cells right, both with blank tails)
 * is represented by q = dfa(u) and the requirement v in L(S(q,f)); the NFA is the least one closed under the TM rules:
 *   right move (f,r)->(w,R,t):  r^{-1} L(S(q,f)) subset L(S(d(q,w),t))           (eps edges)
 *   left  move (f,r)->(w,L,t):  c w r^{-1} L(S(d(q',c),f)) subset L(S(q',t))     (via the state P(q',c,tau))
 *   init: 0^w in L(S(q0,A)).   Words are infinite with blank tail; ACC = 0^w.
 * Result: HALT-FREE if for every q no word of L(S(q,F_halt)) starts with the halting symbol.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint64_t W;
static int NS, NW;               /* NFA states, words per bitset */
static W *succ[2], *eps;
#define BS(a,i) ((a) + (size_t)(i) * NW)
static int get(W *b, int k) { return (b[k >> 6] >> (k & 63)) & 1; }
static int setb(W *b, int k) { W m = (W)1 << (k & 63); if (b[k >> 6] & m) return 0; b[k >> 6] |= m; return 1; }
static int orin(W *dst, const W *src) { int ch = 0; for (int i = 0; i < NW; i++) { W x = dst[i] | src[i]; if (x != dst[i]) { dst[i] = x; ch = 1; } } return ch; }
int tw[8][2], tdir[8][2], tto[8][2], nst;   /* to = -1: halt */
int main(int argc, char **argv) {
  const char *tm = argv[1]; int mirror = argc > 3 && atoi(argv[3]);
  nst = 0; { const char *p = tm; int s = 0;
    while (*p) { for (int r = 0; r < 2; r++) { if (p[0] == '-') { tto[s][r] = -1; } else { tw[s][r] = p[0] - '0'; tdir[s][r] = p[1] == 'R' ? 1 : -1; tto[s][r] = p[2] - 'A'; if (mirror) tdir[s][r] = -tdir[s][r]; } p += 3; }
      s++; if (*p == '_') p++; } nst = s; }
  FILE *f = fopen(argv[2], "r"); int n, q0; if (fscanf(f, "%d %d", &n, &q0) != 2) return 2;
  int (*d)[2] = malloc(sizeof(int[2]) * n); for (int q = 0; q < n; q++) if (fscanf(f, "%d %d", &d[q][0], &d[q][1]) != 2) return 2; fclose(f);
  if (d[q0][0] != q0) { printf("BAD dfa: d(q0,0)!=q0\n"); return 2; }
  int lm[16][2], nl = 0; for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] < 0) { lm[nl][0] = s; lm[nl][1] = r; nl++; }
  /* optional start from the real configuration at time START (plain TM steps from the blank tape) */
  long START = getenv("START") ? atol(getenv("START")) : 0; int sq = q0, sf = 0, svl = 0; unsigned char *sv = 0;
  if (START) { int TS0 = 1 << 16; unsigned char *tp = calloc(TS0, 1); int h = TS0 / 2, st = 0, lo = h, hi = h;
    for (long t = 0; t < START; t++) { int c = tp[h]; if (tto[st][c] < 0) { printf("halted before START\n"); return 2; } tp[h] = tw[st][c]; h += tdir[st][c]; st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; }
    sq = q0; for (int y = lo - 1; y < h; y++) sq = d[sq][tp[y]]; sf = st; svl = hi + 1 - h + 1; sv = malloc(svl); for (int y = 0; y < svl; y++) sv[y] = tp[h + y];
    while (svl > 0 && sv[svl - 1] == 0) svl--; fprintf(stderr, "START t=%ld q=%d f=%c |v|=%d\n", START, sq, 'A' + sf, svl); }
  int nS = n * nst, nP = n * 2 * nl; NS = nS + nP + 1 + svl; int ACC = nS + nP; NW = (NS + 63) / 64;
  size_t bytes = (size_t)NS * NW * 8 * 3; fprintf(stderr, "dfa %d states, NFA %d states, %.1f MB\n", n, NS, bytes / 1e6);
  if (bytes > 1800000000ULL) { printf("TOO BIG\n"); return 2; }
  succ[0] = calloc((size_t)NS * NW, 8); succ[1] = calloc((size_t)NS * NW, 8); eps = calloc((size_t)NS * NW, 8);
#define S(q,s) ((q) * nst + (s))
#define P(q,c,j) (nS + ((q) * 2 + (c)) * nl + (j))
  setb(BS(succ[0], ACC), ACC);
  if (!START) setb(BS(succ[0], S(q0, 0)), ACC);
  else { /* chain: S(sq,sf) -v0-> ... -> ACC */ int prev = S(sq, sf); for (int y = 0; y < svl; y++) { int nx = (y == svl - 1) ? ACC : ACC + 1 + y; setb(BS(succ[sv[y]], prev), nx); prev = nx; } if (svl == 0) setb(BS(succ[0], prev), ACC); }
  for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) for (int j = 0; j < nl; j++) { int s = lm[j][0], r = lm[j][1]; setb(BS(succ[c], S(q, tto[s][r])), P(q, c, j)); }
  int it = 0, ch = 1;
  char *cp = malloc(NS), *cn = calloc(NS, 1), *ep = malloc(NS), *en = calloc(NS, 1); memset(cp, 1, NS); memset(ep, 1, NS);
  while (ch) { ch = 0; it++;
    for (int q = 0; q < n; q++) for (int c = 0; c < 2; c++) for (int j = 0; j < nl; j++) { int s = lm[j][0], r = lm[j][1];
        if (cp[S(d[q][c], s)] || cn[S(d[q][c], s)]) if (orin(BS(succ[tw[s][r]], P(q, c, j)), BS(succ[r], S(d[q][c], s)))) { ch = 1; cn[P(q, c, j)] = 1; } }
    for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] > 0)
      for (int q = 0; q < n; q++) if (cp[S(q, s)] || cn[S(q, s)]) { int Y = S(d[q][tw[s][r]], tto[s][r]); if (orin(BS(eps, Y), BS(succ[r], S(q, s)))) { ch = 1; en[Y] = 1; } }
    for (int y = 0; y < NS; y++) { W *e = BS(eps, y); int all = ep[y] || en[y];
      for (int i = 0; i < NW; i++) { W x = e[i]; while (x) { int z = i * 64 + __builtin_ctzll(x); x &= x - 1; if (z == y) continue; if (!all && !cp[z] && !cn[z]) continue;
          int c1 = orin(BS(succ[0], y), BS(succ[0], z)); int c2 = orin(BS(succ[1], y), BS(succ[1], z)); if (c1 | c2) { ch = 1; cn[y] = 1; } } } }
    { char *t = cp; cp = cn; cn = t; memset(cn, 0, NS); t = ep; ep = en; en = t; memset(en, 0, NS); }
    if (it % 10 == 0) fprintf(stderr, "iter %d\n", it);
  }
  /* live states: can reach ACC */
  char *live = calloc(NS, 1); live[ACC] = 1; int lc = 1;
  while (lc) { lc = 0; for (int y = 0; y < NS; y++) if (!live[y]) for (int b = 0; b < 2 && !live[y]; b++) { W *e = BS(succ[b], y);
        for (int i = 0; i < NW && !live[y]; i++) { W x = e[i]; while (x) { int z = i * 64 + __builtin_ctzll(x); x &= x - 1; if (live[z]) { live[y] = 1; lc = 1; break; } } } } }
  int bad = 0, reach = 0;
  for (int q = 0; q < n; q++) for (int s = 0; s < nst; s++) if (live[S(q, s)]) reach++;
  for (int q = 0; q < n; q++) for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] < 0) {
    W *e = BS(succ[r], S(q, s)); for (int z = 0; z < NS; z++) if (get(e, z) && live[z]) { bad++; printf("HALT reachable: dfa state %d, TM state %c reading %d\n", q, 'A' + s, r); break; } }
  /* concrete run: F06 (or any TM) from blank tape; DFA state of the left side kept incrementally */
  long MAXS = getenv("CONC") ? atol(getenv("CONC")) : 0;
  if (MAXS) { int TS = 1 << 16, O = TS / 2; unsigned char *tp = calloc(TS, 1); int *qs = malloc(sizeof(int) * TS); for (int i = 0; i < TS; i++) qs[i] = q0;
    char *seen = calloc(nS, 1); int h = O, st = 0, lo = O, hi = O; long t; int unsound = 0;
    for (t = 0; t < MAXS; t++) {
      int c = tp[h]; int q = qs[h]; if (t >= START) seen[S(q, st)] = 1;
      if (t >= START && !live[S(q, st)]) { if (unsound++ < 5) printf("UNSOUND t=%ld q=%d st=%c\n", t, q, 'A' + st); }
      if (getenv("CHK") && t >= START && t % atol(getenv("CHK")) == 0) { /* run NFA on the right word */
        W *cur = calloc(NW, 8), *nx = calloc(NW, 8); setb(cur, S(q, st)); int dir = 1;
        for (int y = h; y <= hi + 1; y += dir) { memset(nx, 0, NW * 8); int b = tp[y];
          for (int i = 0; i < NW; i++) { W x = cur[i]; while (x) { int z = i * 64 + __builtin_ctzll(x); x &= x - 1; orin(nx, BS(succ[b], z)); } }
          W *tmp = cur; cur = nx; nx = tmp; }
        int ok = 0; for (int z = 0; z < NS && !ok; z++) if (get(cur, z) && live[z]) { /* must accept 0^w: ACC reachable by 0s */
            W *a = calloc(NW, 8), *bb = calloc(NW, 8); setb(a, z); for (int k = 0; k < 2 * NS + 2 && !get(a, ACC); k++) { memset(bb, 0, NW * 8);
              for (int i = 0; i < NW; i++) { W x = a[i]; while (x) { int zz = i * 64 + __builtin_ctzll(x); x &= x - 1; orin(bb, BS(succ[0], zz)); } } W *tt = a; a = bb; bb = tt; if (get(a, ACC)) break; }
            if (get(a, ACC)) ok = 1; free(a); free(bb); }
        if (!ok && unsound++ < 5) printf("UNSOUND-NFA t=%ld\n", t); free(cur); free(nx); }
      if (tto[st][c] < 0) { printf("CONC halted t=%ld\n", t); break; }
      int w = tw[st][c], dr = tdir[st][c]; tp[h] = w;
      if (dr > 0) { qs[h + 1] = d[q][w]; h++; } else h--;   /* tdir already mirrored: mirrored tape = reflection */
      st = tto[st][c]; if (h < lo) lo = h; if (h > hi) hi = h; if (h < 2 || h > TS - 3) { printf("CONC tape\n"); break; } }
    int ns = 0, sp = 0; for (int y = 0; y < nS; y++) { if (seen[y]) ns++; else if (live[y]) sp++; }
    printf("CONC steps=%ld seen(q,f)=%d live-but-unseen=%d unsound=%d\n", t, ns, sp, unsound);
  }
  if (argc > 4) { FILE *g = fopen(argv[4], "r"); char **nm = calloc(n, sizeof(char *)); char buf[256];
    for (int q = 0; q < n && fgets(buf, 256, g); q++) { buf[strcspn(buf, "\n")] = 0; nm[q] = strdup(buf); } fclose(g);
    int dead = n - 1;
    for (int s = 0; s < nst; s++) printf("dead state live with TM state %c: %d\n", 'A' + s, live[S(dead, s)]);
    for (int s = 0; s < nst; s++) for (int r = 0; r < 2; r++) if (tto[s][r] >= 0 && tdir[s][r] > 0) for (int q = 0; q < n - 1; q++) if (d[q][tw[s][r]] == dead && live[S(q, s)]) {
      W *e = BS(succ[r], S(q, s)); int any = 0; for (int z = 0; z < NS; z++) if (get(e, z) && live[z]) { any = 1; break; }
      if (any) printf("INTO-DEAD q=%d [%s] st=%c reads %d writes %d\n", q, nm[q] ? nm[q] : "?", 'A' + s, r, tw[s][r]); } }
  printf("%s iterations=%d live(q,f)=%d of %d\n", bad ? "FAIL" : "HALT-FREE", it, reach, nS);
  return bad ? 1 : 0; }
