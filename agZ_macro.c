/* agZ_macro.c (agent Z, 2026-12-19): k-block macro machine with run-length tape and chain steps,
 * exact step counts (unsigned __int128), and a lockstep check against the plain 1-step simulator.
 *   ./_build/agZ_macro SPEC K MAXSTEPS [CHECK_UPTO] [REPORT_EVERY_MACROSTEPS]
 * Tape: left stack and right stack of runs (block, count); head at a block boundary hb, facing R
 * (head on cell hb*K, the next block is hb) or facing L (head on cell hb*K-1).
 * Macro transition (q, block, entered from side) is computed by running the machine inside the block
 * until it leaves it (exact steps).  Chain step: if the head enters a run of n equal blocks from one side
 * and leaves the first of them on the far side in the same state, it does so for all n blocks
 * (each block is the same computation), so n*s steps are taken at once and the run becomes n copies of b'.
 * CHECK: up to CHECK_UPTO steps, at every macro step whose total T crosses a checkpoint (all macro steps
 * below 2e6 steps, then ~every 1/1000 decade, plus every 1000th macro step), the plain simulator is advanced
 * to T and compared cell for cell, state and head position.  Prints mismatches (should be 0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
typedef unsigned __int128 u128;
typedef unsigned long long u64;
static int W[6][2], D[6][2], S[6][2], H[6][2], K;
static void parse(const char *line) {
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = line + st * 7 + 3 * k; H[st][k] = f[0] == '-';
    W[st][k] = H[st][k] ? 0 : f[0] - '0'; D[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
}
/* macro cache: index (q*2+side)<<K | block ; side 0 = entered from left (head on cell 0), 1 = from right */
typedef struct { uint32_t nb; uint8_t q, kind; /*0 exit L,1 exit R,2 halt,3 loop,255 unset*/ uint64_t steps; int hpos; } Mac;
static Mac *cache;
static Mac *mac(int q, uint32_t b, int side) {
  Mac *m = &cache[((uint64_t)(q * 2 + side) << K) | b];
  if (m->kind != 255) return m;
  uint32_t t = b; int p = side ? K - 1 : 0, st = q; uint64_t s = 0;
  for (;;) {
    int x = (t >> p) & 1;
    if (H[st][x]) { m->kind = 2; m->nb = t; m->q = st; m->steps = s; m->hpos = p; return m; }
    if (W[st][x]) t |= 1u << p; else t &= ~(1u << p);
    p += D[st][x]; st = S[st][x]; s++;
    if (p < 0) { m->kind = 0; break; }
    if (p >= K) { m->kind = 1; break; }
    if (s > (uint64_t)(12ull << K) * K) { m->kind = 3; m->steps = s; return m; }
  }
  m->nb = t; m->q = st; m->steps = s; return m;
}
typedef struct { uint32_t b; u64 n; } Run;
typedef struct { Run *v; long n, cap; } Stk;
static void push(Stk *s, uint32_t b, u64 n) {
  if (n == 0) return;
  if (s->n && s->v[s->n - 1].b == b) { s->v[s->n - 1].n += n; return; }
  if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 1024; s->v = realloc(s->v, s->cap * sizeof(Run)); }
  s->v[s->n].b = b; s->v[s->n].n = n; s->n++;
}
static Stk Ls, Rs; static int Q, FR; static long long HB; static u128 T;
static void p128(u128 x) { char buf[64]; int i = 63; buf[i] = 0; if (!x) buf[--i] = '0'; while (x) { buf[--i] = '0' + (int)(x % 10); x /= 10; } fputs(buf + i, stdout); }
/* plain simulator */
static unsigned char *pt; static long PSPAN, pp, plo, phi; static int pst; static u128 pT;
static int plain_to(u128 target) {
  while (pT < target) {
    int x = pt[pp]; if (H[pst][x]) return 1;
    pt[pp] = W[pst][x]; pp += D[pst][x]; pst = S[pst][x]; pT++;
    if (pp < plo) plo = pp; if (pp > phi) phi = pp;
    if (pp < 1 || pp >= 2 * PSPAN - 1) return 2;
  }
  return 0;
}
static long long nmis = 0, nchk = 0;
static int cellat(long long c) { /* macro tape cell at absolute cell c */
  long long blk = c >= 0 ? c / K : -((-c + K - 1) / K); int off = (int)(c - blk * K);
  if (blk < HB) { long long d = HB - 1 - blk; for (long i = Ls.n - 1; i >= 0; i--) { if ((u64)d < Ls.v[i].n) return (Ls.v[i].b >> off) & 1; d -= Ls.v[i].n; } return 0; }
  long long d = blk - HB; for (long i = Rs.n - 1; i >= 0; i--) { if ((u64)d < Rs.v[i].n) return (Rs.v[i].b >> off) & 1; d -= Rs.v[i].n; } return 0;
}
static void compare(void) {
  nchk++;
  long long hcell = FR ? HB * K : HB * K - 1;
  int bad = 0;
  if (pst != Q || pp - PSPAN != hcell) bad = 1;
  /* expand macro tape into array over [plo-K*2, phi+K*2] and also check macro extent */
  long long lo = plo - PSPAN - 2 * K, hi = phi - PSPAN + 2 * K;
  /* fast expansion: walk runs */
  long long c = HB * K;
  for (long i = Rs.n - 1; i >= 0 && !bad; i--) for (u64 j = 0; j < Rs.v[i].n && !bad; j++) { for (int o = 0; o < K; o++, c++) { int pv = (c + PSPAN >= 0 && c + PSPAN < 2 * PSPAN) ? pt[c + PSPAN] : 0; if (pv != ((Rs.v[i].b >> o) & 1)) bad = 2; } }
  if (!bad) for (; c <= hi; c++) if (pt[c + PSPAN]) bad = 3;
  c = HB * K - 1;
  for (long i = Ls.n - 1; i >= 0 && !bad; i--) for (u64 j = 0; j < Ls.v[i].n && !bad; j++) { for (int o = K - 1; o >= 0; o--, c--) { int pv = (c + PSPAN >= 0) ? pt[c + PSPAN] : 0; if (pv != ((Ls.v[i].b >> o) & 1)) bad = 4; } }
  if (!bad) for (; c >= lo; c--) if (pt[c + PSPAN]) bad = 5;
  if (bad) { nmis++; if (nmis < 10) { printf("MISMATCH kind %d at T=", bad); p128(T); printf("\n"); } }
}
static void pblk(uint32_t b) { for (int o = 0; o < K; o++) putchar('0' + ((b >> o) & 1)); }
static void dump(void) {
  for (long i = 0; i < Ls.n; i++) { printf(" "); pblk(Ls.v[i].b); if (Ls.v[i].n > 1) printf("^%llu", Ls.v[i].n); }
  printf(" %c%c", FR ? '>' : '<', 'A' + Q);
  for (long i = Rs.n - 1; i >= 0; i--) { printf(" "); pblk(Rs.v[i].b); if (Rs.v[i].n > 1) printf("^%llu", Rs.v[i].n); }
  printf("\n");
}
int main(int argc, char **argv) {
  const char *spec = argv[1]; K = atoi(argv[2]); double maxs = atof(argv[3]); double chk = argc > 4 ? atof(argv[4]) : 0; long long rep = argc > 5 ? atoll(argv[5]) : 0;
  parse(spec);
  cache = malloc(sizeof(Mac) * (12ull << K)); for (u64 i = 0; i < (12ull << K); i++) cache[i].kind = 255;
  if (chk > 0) { PSPAN = 1L << 26; pt = calloc(2 * PSPAN, 1); pp = plo = phi = PSPAN; pst = 0; pT = 0; }
  Q = 0; FR = 1; HB = 0; T = 0;
  u128 MAX = (u128)maxs; double nextc = 1; long long ms = 0; const char *why = "MAXSTEPS";
  u64 chains = 0;
  for (;;) {
    if (T >= MAX) break;
    Stk *src = FR ? &Rs : &Ls, *dst = FR ? &Ls : &Rs;
    uint32_t b = 0; u64 n;
    int inf = 0;
    if (src->n) { b = src->v[src->n - 1].b; n = src->v[src->n - 1].n; } else { n = 1; inf = 1; }
    Mac *m = mac(Q, b, FR ? 0 : 1);
    if (m->kind == 2) { /* halt inside this block */
      T += m->steps; why = "HALT";
      if (src->n) { if (--src->v[src->n - 1].n == 0) src->n--; }
      /* put the block back, head inside it: report */
      long long hcell = (FR ? HB : HB - 1) * K + m->hpos;
      push(src, m->nb, 1);
      if (!FR) { /* block is on the left stack top; fine */ }
      printf("HALT state %c at cell %lld, T=", 'A' + m->q, hcell); p128(T); printf("\n");
      break;
    }
    if (m->kind == 3) { why = "LOOP_IN_BLOCK"; break; }
    int exitfar = (FR && m->kind == 1) || (!FR && m->kind == 0);
    if (exitfar && m->q == Q && !inf && n > 1) { /* chain */
      src->n--; push(dst, m->nb, n); T += (u128)n * m->steps; HB += FR ? (long long)n : -(long long)n; chains++;
    } else {
      if (exitfar && m->q == Q && inf) { if (m->nb == 0) { why = "BLANK_TRANSLATION"; break; } }
      if (!inf) { if (--src->v[src->n - 1].n == 0) src->n--; }
      T += m->steps;
      if (exitfar) { push(dst, m->nb, 1); HB += FR ? 1 : -1; }
      else { push(src, m->nb, 1); FR = !FR; HB += FR ? -0 : 0; 
        /* entered from left, exit left: the block stays on the right stack; boundary unchanged; now facing L */ }
      Q = m->q;
    }
    ms++;
    if (chk > 0 && (double)T <= chk) {
      int doit = (double)T < 2e6 || (double)T >= nextc || ms % 1000 == 0;
      if (doit) { int r = plain_to(T); if (r) { printf("plain sim stopped %d\n", r); chk = 0; } else compare(); while (nextc <= (double)T) nextc *= 1.0023; }
    }
    if (rep && ms % rep == 0) { printf("ms %lld T=", ms); p128(T); printf(" runs %ld+%ld HB %lld chains %llu |", Ls.n, Rs.n, HB, chains); dump(); fflush(stdout); }
  }
  u128 sigma = 0; for (long i = 0; i < Ls.n; i++) sigma += (u128)Ls.v[i].n * __builtin_popcount(Ls.v[i].b); for (long i = 0; i < Rs.n; i++) sigma += (u128)Rs.v[i].n * __builtin_popcount(Rs.v[i].b);
  printf("END %s T=", why); p128(T); printf(" sigma="); p128(sigma); printf(" macrosteps %lld chains %llu runs %ld+%ld HB %lld checks %lld mismatches %lld\n", ms, chains, Ls.n, Rs.n, HB, nchk, nmis);
  return 0;
}
