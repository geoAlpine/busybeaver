/* agZ_hyb.c (agent Z, 2026-12-19): exact accelerated simulator with "translation through a periodic run" rules.
 *
 * Tape = head cell hc + two stacks of runs (word w of length len <= 64, count n), each stack ordered outward
 * from the head; a word's bit i is its i-th cell counted outward from the head.  Beyond a stack: blank.
 *
 * Chain rule (checked on the fly, then applied k times):  the head (state q) is about to enter a run (w, n)
 * of period p = len on the "ahead" side.  On a scratch tape (offsets: 0 = first cell of the run, negative =
 * the c cells behind), the machine is run from (q, offset 0) until it first stands at offset P = j*p
 * (j = 1..4) in state q.  Let [-c, P+d) be the cells it visited.  If the cells [P-c, P+d) at that moment
 * equal the cells [-c, d) at the start, then every later iteration reads exactly the same cells and does the
 * same computation, as long as the run supplies the cells (n*p >= (i+1)P + d for iteration i).  So k =
 * floor((n*p - d)/P) iterations take k * s steps (s = steps of one iteration) and turn
 *     (behind) s_ctx | w^n   into   (behind) o^k s_ctx | w^(n - k j)
 * where o = the cells [-c, P-c) after one iteration.  No halt can occur inside (the one iteration did not halt).
 * Recompression (identity of strings) folds periodic stretches of single cells into runs.
 *
 *   ./_build/agZ_hyb SPEC MAXSTEPS [CHECK_UPTO] [REPORT_EVERY_CHAINS] [DUMP]
 *   env: RC=n recompress when n entries changed (default 100); PROG=1 print the tape at T = 1e6 * 10^(i/8);
 *        RULES=prefix write every distinct chain rule used, as rule_check RULEs, to prefix_R.rule (right-moving)
 *        and prefix_L.rule (left-moving, stated for the mirror-image machine).
 * CHECK: up to CHECK_UPTO steps, the plain simulator is advanced to the same step count (all steps below 1e6;
 * then after every 100th chain application, the first chain application past each checkpoint 1e6*1.001^i,
 * and every 100000th plain step), and the tapes, head position and state are compared. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned __int128 u128;
typedef unsigned long long u64;
static int W[6][2], D[6][2], S[6][2], H[6][2];
typedef struct { u64 w; u64 n; int len; } Run;
typedef struct { Run *v; long n, cap; long singles, low; } Stk;   /* low: entries below index low unchanged since the last recompress */
static Stk St[2];   /* 0 = left, 1 = right */
static int Q, HC; static long long HP; static u128 T;
static void p128(FILE *f, u128 x) { char buf[64]; int i = 63; buf[i] = 0; if (!x) buf[--i] = '0'; while (x) { buf[--i] = '0' + (int)(x % 10); x /= 10; } fputs(buf + i, f); }
static void rawpush(Stk *s, Run r) {
  if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 4096; s->v = realloc(s->v, s->cap * sizeof(Run)); }
  s->v[s->n++] = r;
}
static void pushrun(Stk *s, u64 w, int len, u64 n) {   /* w in outward orientation */
  if (!n) return;
  if (len > 1 && s->n && s->v[s->n - 1].len == len && s->v[s->n - 1].w == w) { s->v[s->n - 1].n += n; return; }
  Run r = { w, n, len }; rawpush(s, r);
}
static void pushcell(Stk *s, int b) { pushrun(s, (u64)b, 1, 1); }
static int popcell(Stk *s) {   /* the cell nearest the head; blank if empty */
  if (!s->n) return 0;
  if (s->low > s->n - 1) s->low = s->n - 1;
  Run *r = &s->v[s->n - 1];
  if (r->len == 1) { int b = (int)r->w; if (--r->n == 0) s->n--; return b; }
  /* expand one copy */
  u64 w = r->w; int len = r->len;
  if (--r->n == 0) s->n--;
  for (int i = len - 1; i >= 1; i--) pushcell(s, (int)((w >> i) & 1));
  return (int)(w & 1);
}
#define SMALLC 40
#define ISSMALL(r) ((u64)(r).len * (r).n <= SMALLC)
/* recompress: fold stretches of single cells (len 1, n 1) into periodic runs; identity of strings */
static void recompress(Stk *s) {
  long n = s->n; Run *v = s->v; Run *out = malloc((n + 1) * sizeof(Run)); long m = 0;
  long start = s->low - 140; if (start < 0) start = 0; if (start > n) start = n;
  memcpy(out, v, start * sizeof(Run)); m = start;
  long i = start;
  unsigned char *buf = malloc((n + 1) * (SMALLC + 1));
  while (i < n) {


    if (!ISSMALL(v[i])) { out[m++] = v[i++]; continue; }
    /* collect a stretch of small entries (total cells <= SMALLC each) and expand them into cells */
    long j = i; while (j < n && ISSMALL(v[j])) j++;
    long L = 0;
    for (long e = i; e < j; e++) for (u64 k = 0; k < v[e].n; k++) for (int b = v[e].len - 1; b >= 0; b--) buf[L++] = (unsigned char)((v[e].w >> b) & 1);    /* stack order: v[i] farthest ... v[j-1] nearest head; build cells in outward order from far end? */
    /* work in stack order (far to near).  A word in a run is in outward orientation (index 0 nearest head),
       so for a stretch in stack order c_0 (far) .. c_{L-1} (near), a run of word w repeated: in stack order the
       cells of one copy are w[len-1] ... w[0]. */
    long t = 0;
    while (t < L) {
      int bestp = 0; long bestk = 0;
      for (int p = 1; p <= 64 && t + 3 * p <= L; p++) {
        long k = 1; while (t + (k + 1) * p <= L && !memcmp(buf + t, buf + t + k * p, p)) k++;
        if (k >= 3 && k * p > bestk * bestp && k * p >= 3 * p) { bestp = p; bestk = k; }
      }
      if (bestp && bestk * bestp >= 8) {
        u64 w = 0; for (int q = 0; q < bestp; q++) w |= (u64)buf[t + bestp - 1 - q] << q;  /* outward index q = stack-order position len-1-q */
        if (m && out[m - 1].len == bestp && out[m - 1].w == w) out[m - 1].n += bestk;
        else { Run r = { w, (u64)bestk, bestp }; out[m++] = r; }
        t += bestk * bestp;
      } else {
        Run r = { buf[t], 1, 1 };
        /* fold one copy into a preceding run of the same word if the next len cells equal it */
        if (m && out[m - 1].len > 1 && t + out[m - 1].len <= L) {
          int len = out[m - 1].len; u64 w = 0; for (int q = 0; q < len; q++) w |= (u64)buf[t + len - 1 - q] << q;
          if (w == out[m - 1].w) { out[m - 1].n++; t += len; continue; }
        }
        out[m++] = r; t++;
      }
    }
    i = j;
  }
  free(buf);
  /* pass 2: slide runs toward the head through matching single cells, absorb whole copies, merge equal runs */
  Run *o2 = malloc((m + 2) * sizeof(Run)); long m2 = start;
  memcpy(o2, out, start * sizeof(Run));
  for (long e = start; e < m; e++) {
    Run r = out[e];
    if (r.len == 1 && r.n == 1) {
      if (m2 && o2[m2 - 1].len > 1) {
        Run R = o2[m2 - 1]; int len = R.len; u64 mask = len == 64 ? ~0ull : ((1ull << len) - 1);
        int top = (int)((R.w >> (len - 1)) & 1);     /* first cell of a copy in stack order */
        if ((int)r.w == top) {
          u64 w2 = ((R.w << 1) | (u64)top) & mask;
          o2[m2 - 1] = r; R.w = w2;
          /* absorb whole copies of the rotated word made of single cells just before it */
          for (;;) {
            if (m2 < len) break; int okc = 1;
            for (int q = 0; q < len && okc; q++) { Run *c = &o2[m2 - 1 - q]; if (!(c->len == 1 && c->n == 1 && c->w == ((w2 >> q) & 1))) okc = 0; }
            if (!okc) break; m2 -= len; R.n++;
          }
          if (m2 && o2[m2 - 1].len == len && o2[m2 - 1].w == w2) o2[m2 - 1].n += R.n; else o2[m2++] = R;
          continue;
        }
      }
      o2[m2++] = r; continue;
    }
    if (r.len > 1) {
      int len = r.len;
      for (;;) {
        if (m2 < len) break; int okc = 1;
        for (int q = 0; q < len && okc; q++) { Run *c = &o2[m2 - 1 - q]; if (!(c->len == 1 && c->n == 1 && c->w == ((r.w >> q) & 1))) okc = 0; }
        if (!okc) break; m2 -= len; r.n++;
      }
      if (m2 && o2[m2 - 1].len == len && o2[m2 - 1].w == r.w) { o2[m2 - 1].n += r.n; continue; }
    }
    o2[m2++] = r;
  }
  free(out); out = o2; m = m2;
  memcpy(v, out, m * sizeof(Run)); s->n = m; free(out);
  s->singles = m; s->low = m;
}
/* ---------- plain simulator for checking ---------- */
static unsigned char *pt; static long PSPAN, pp; static int pst; static u128 pT; static long plo, phi;
static int plain_to(u128 target) {
  while (pT < target) {
    int x = pt[pp]; if (H[pst][x]) return 1;
    pt[pp] = W[pst][x]; pp += D[pst][x]; pst = S[pst][x]; pT++;
    if (pp < plo) plo = pp; if (pp > phi) phi = pp;
    if (pp < 1 || pp >= 2 * PSPAN - 1) return 2;
  }
  return 0;
}
static long long nchk, nmis;
static void compare(void) {
  nchk++; int bad = 0;
  if (pst != Q || pp - PSPAN != HP || pt[pp] != HC) bad = 1;
  for (int sd = 0; sd < 2 && !bad; sd++) {
    long long c = HP; int dir = sd ? 1 : -1;
    Stk *s = &St[sd];
    for (long i = s->n - 1; i >= 0 && !bad; i--) for (u64 k = 0; k < s->v[i].n && !bad; k++) for (int b = 0; b < s->v[i].len; b++) {
      c += dir; long a = (long)c + PSPAN; int pv = (a >= 0 && a < 2 * PSPAN) ? pt[a] : 0;
      if (pv != (int)((s->v[i].w >> b) & 1)) { bad = 2 + sd; break; } }
    /* beyond: plain must be blank */
    long lim = sd ? phi : plo;
    while (!bad && (sd ? c < lim - PSPAN : c > lim - PSPAN)) { c += dir; if (pt[c + PSPAN]) bad = 4 + sd; }
  }
  if (bad) { nmis++; if (nmis < 10) { printf("MISMATCH kind %d T=", bad); p128(stdout, T); printf("\n"); fflush(stdout);} }
}
/* ---------- chain rule ---------- */
#define CMAX 512
#define JMAX 4
static unsigned char scr0[CMAX + 64 * (JMAX + 2) + 8], scr[CMAX + 64 * (JMAX + 2) + 8];
static u64 nchain, nbig, nrules; static u128 chainsteps;
static FILE *RF[2];       /* rule files: [1] right-moving (this machine), [0] left-moving (written for the mirrored machine) */
#define HS (1 << 22)
static u64 *hset;
static u64 hstr(const char *x) { u64 h = 1469598103934665603ull; while (*x) { h ^= (unsigned char)*x++; h *= 1099511628211ull; } return h | 1; }
static void putcells(char *o, const unsigned char *c, int len) {   /* tokens of at most 32 cells */
  for (int i = 0; i < len; i++) { if (i % 32 == 0) *o++ = ' '; *o++ = '0' + c[i]; } *o = 0;
}
static void logrule(int ahead, int c, int d, int P, int p, u64 steps) {
  /* outward coordinates: s = scr0[-c..-1], a = scr0[0..d), b = scr0[d..P), o = scr[-c..P-c) */
  char key[1024], *k = key; k += sprintf(k, "%d %c %d %d %d|", ahead, 'A' + Q, c, d, P);
  for (int y = -c; y < P + d; y++) *k++ = '0' + scr0[CMAX + y]; *k = 0;
  u64 h = hstr(key); u64 i = h & (HS - 1);
  while (hset[i]) { if (hset[i] == h) return; i = (i + 1) & (HS - 1); }
  hset[i] = h; nrules++;
  if (P > 32) { fprintf(RF[ahead], "# rule %llu not expressible (period %d > 32): %s\n", nrules, P, key); return; }
  char sbuf[600], abuf[200], babuf[200], obuf[200]; unsigned char tmp[200];
  putcells(sbuf, scr0 + CMAX - c, c);
  putcells(abuf, scr0 + CMAX, d);
  for (int y = 0; y < P; y++) tmp[y] = scr0[CMAX + d + y];           /* b a = cells [d, P+d) */
  { char *o = babuf; for (int y = 0; y < P; y++) *o++ = '0' + tmp[y]; *o = 0; }
  { char *o = obuf; for (int y = 0; y < P; y++) *o++ = '0' + scr[CMAX - c + y]; *o = 0; }
  fprintf(RF[ahead], "# chain %llu: period %d (word period %d), context %d, lookahead %d, %llu steps per iteration\n", nrules, P, p, c, d, steps);
  fprintf(RF[ahead], "RULE Z%llu INDUCTION n\nP %c%s |%s %s^n\nQ %c %s^n%s |%s\nBASE\nINDSTEP\nSTEP %llu\nAPPLY Z%llu\nEND\n",
          nrules, 'A' + Q, sbuf, abuf, babuf, 'A' + Q, obuf, sbuf, abuf, steps, nrules);
}
static void logrule(int ahead, int c, int d, int P, int p, u64 steps);
static int try_chain(int ahead) {
  Stk *A = &St[ahead], *B = &St[!ahead];
  Run *r = &A->v[A->n - 1]; int p = r->len; u64 n = r->n;
  if (n < 2 || p * n < 8) return 0;
  int dirsign = ahead ? 1 : -1;
  /* scratch: index CMAX + x  for offset x;  behind cells x = -1 .. -C from stack B */
  int C = CMAX; int avail = 0;
  { long i = B->n - 1; u64 k = 0; int b = 0; int x = -1;
    while (x >= -C) { int cell = 0;
      if (i >= 0) { cell = (int)((B->v[i].w >> b) & 1); if (++b == B->v[i].len) { b = 0; if (++k == B->v[i].n) { k = 0; i--; } } }
      scr0[CMAX + x] = (unsigned char)cell; x--; avail++; } }
  int ncopy = (int)(n < JMAX + 2 ? n : JMAX + 2); int E = ncopy * p;   /* known ahead cells [0, E) */
  for (int x = 0; x < E; x++) scr0[CMAX + x] = (unsigned char)((r->w >> (x % p)) & 1);
  memcpy(scr, scr0, CMAX + E);
  int pos = 0, st = Q, mn = 0, mx = 0; u64 s = 0; u64 lim = 2000 + 200ull * p;
  int done[JMAX + 1] = {0};
  for (;;) {
    if (pos < -C || pos >= E) return 0;
    int x = scr[CMAX + pos];
    if (H[st][x]) return 0;
    scr[CMAX + pos] = (unsigned char)W[st][x]; pos += D[st][x] * dirsign; st = S[st][x]; s++;
    if (pos < mn) mn = pos; if (pos > mx) mx = pos;
    if (s > lim) return 0;
    if (st == Q && pos > 0 && pos % p == 0 && pos / p <= JMAX && !done[pos / p]) {
      int j = pos / p, P = pos; done[j] = 1;
      int c = -mn; int d = mx >= P ? mx - P + 1 : 0;
      if (d > p) continue;
      if ((u64)P + d > (u64)p * n) continue;
      if (P + d > E) continue;
      int ok = 1;
      for (int y = -c; y < d && ok; y++) if (scr[CMAX + P + y] != scr0[CMAX + y]) ok = 0;
      if (!ok) continue;
      u64 k = ((u64)p * n - d) / P;
      if (k < 1) continue;
      /* apply: pop c context cells from B, record them; output word o = scr[-c, P-c) */
      unsigned char ctx[CMAX]; for (int y = 1; y <= c; y++) ctx[y - 1] = (unsigned char)popcell(B);  /* ctx[y-1] = cell at offset -y */
      /* push o^k onto B: outward orientation from head: offset P-c-1 is nearest head ... -c farthest */
      if (P <= 64) {
        u64 o = 0; for (int q = 0; q < P; q++) o |= (u64)scr[CMAX + P - c - 1 - q] << q;
        pushrun(B, o, P, k);
      } else return 0; /* not reached: P <= 64 needed; (j*p > 64 cases are refused before applying) */
      for (int y = c; y >= 1; y--) pushcell(B, ctx[y - 1]);
      r = &A->v[A->n - 1]; r->n -= k * j; if (A->low > A->n - 1) A->low = A->n - 1; if (r->n == 0) A->n--;
      T += (u128)k * s; HP += (long long)dirsign * (long long)(k * (u64)P);
      nchain++; chainsteps += (u128)k * s;
      if (P > 32) nbig++;
      if (RF[0]) logrule(ahead, c, d, P, p, s);
      return 1;
    }
  }
}
static void pstk(Stk *s, int rev) {
  if (!rev) { for (long i = 0; i < s->n; i++) { Run *r = &s->v[i]; printf(" "); for (int b = r->len - 1; b >= 0; b--) putchar('0' + (int)((r->w >> b) & 1)); if (r->n > 1) printf("^%llu", r->n); } }
  else { for (long i = s->n - 1; i >= 0; i--) { Run *r = &s->v[i]; printf(" "); for (int b = 0; b < r->len; b++) putchar('0' + (int)((r->w >> b) & 1)); if (r->n > 1) printf("^%llu", r->n); } }
}
static long RC = 100; static int PROG; static double nextp = 1e6;
int main(int argc, char **argv) {
  if (getenv("RC")) RC = atol(getenv("RC"));
  if (getenv("PROG")) PROG = 1;
  const char *spec = argv[1]; double maxs = atof(argv[2]); double chk = argc > 3 ? atof(argv[3]) : 0; long long rep = argc > 4 ? atoll(argv[4]) : 0; int dump = argc > 5 ? atoi(argv[5]) : 0;
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = spec + st * 7 + 3 * k; H[st][k] = f[0] == '-';
    W[st][k] = H[st][k] ? 0 : f[0] - '0'; D[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  if (getenv("RULES")) { char fn[512]; char mir[64]; strcpy(mir, spec);
    for (int i = 0; mir[i]; i++) if (mir[i] == 'L') mir[i] = 'R'; else if (mir[i] == 'R') mir[i] = 'L';
    sprintf(fn, "%s_R.rule", getenv("RULES")); RF[1] = fopen(fn, "w"); fprintf(RF[1], "# agZ_hyb chain rules, right-moving\nSPEC %s\n", spec);
    sprintf(fn, "%s_L.rule", getenv("RULES")); RF[0] = fopen(fn, "w"); fprintf(RF[0], "# agZ_hyb chain rules, left-moving, written for the mirror image machine\nSPEC %s\n", mir);
    hset = calloc(HS, sizeof(u64)); }
  if (chk > 0) { PSPAN = 1L << 27; pt = calloc(2 * PSPAN, 1); pp = plo = phi = PSPAN; }
  u128 MAX = (u128)maxs; Q = 0; HC = 0; HP = 0; T = 0;
  double nextc = 1e6; u64 plain = 0; const char *why = "MAXSTEPS"; long long sweeps = 0; int lastdir = 0;
  for (;;) {
    if (T >= MAX) break;
    int x = HC;
    if (H[Q][x]) { why = "HALT"; break; }
    int dir = D[Q][x]; int nb = W[Q][x]; int ns = S[Q][x];
    int ahead = dir > 0 ? 1 : 0;
    pushcell(&St[!ahead], nb); Q = ns; HP += dir; T++; plain++;
    /* about to read the next cell from the ahead stack */
    Stk *A = &St[ahead];
    int chained = 0;
    while (A->n && (A->v[A->n - 1].len > 1 || A->v[A->n - 1].n > 1) && try_chain(ahead)) { chained = 1; }
    HC = popcell(A);
    if (dir != lastdir) { if (dir < 0) sweeps++; lastdir = dir; }
    if (St[0].n > St[0].low + RC) recompress(&St[0]);
    if (St[1].n > St[1].low + RC) recompress(&St[1]);
    if (chk > 0 && (double)T <= chk && ((chained && (nchain % 100 == 0 || (double)T >= nextc)) || plain % 100000 == 0 || (double)T < 1e6)) {
      while (nextc <= (double)T) nextc *= 1.001;
      int rr = plain_to(T); if (rr) { printf("plain stopped %d\n", rr); chk = 0; } else compare(); }
    if (PROG && (double)T >= nextp) {
      while ((double)T >= nextp) nextp *= 1.3335214321633240;   /* 10^(1/8) */
      printf("PROG T="); p128(stdout, T); printf(" plain %llu chains %llu runs %ld+%ld HP %lld rules %llu |", plain, nchain, St[0].n, St[1].n, HP, nrules);
      pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); fflush(stdout);
      if (RF[0]) { fflush(RF[0]); fflush(RF[1]); }
    }
    if (rep && chained && nchain % rep == 0) {
      printf("T="); p128(stdout, T); printf(" plain %llu chains %llu runs %ld+%ld HP %lld", plain, nchain, St[0].n, St[1].n, HP);
      if (dump) { printf(" |"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); }
      printf("\n"); fflush(stdout);
    }
  }
  u128 sigma = HC; for (int sd = 0; sd < 2; sd++) for (long i = 0; i < St[sd].n; i++) sigma += (u128)St[sd].v[i].n * __builtin_popcountll(St[sd].v[i].w);
  printf("END %s T=", why); p128(stdout, T); printf(" sigma="); p128(stdout, sigma);
  printf(" state %c HP %lld plainsteps %llu chains %llu chainsteps ", 'A' + Q, HP, plain, nchain); p128(stdout, chainsteps);
  printf(" runs %ld+%ld checks %lld mismatches %lld bigperiod_chains %llu distinct_rules %llu\n", St[0].n, St[1].n, nchk, nmis, nbig, nrules);
  if (dump) { printf("TAPE"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); }
  return 0;
}
