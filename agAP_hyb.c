/* agAP_hyb.c: copy of agZ_hyb.c (agent AP, 2026-12-19) with env JTAPE=1: print the tape at every JUMP.
 * agZ_hyb.c (agent Z, 2026-12-19): exact accelerated simulator with "translation through a periodic run" rules.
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
 *        EVT=c print the tape whenever the list of word lengths of runs holding >= c cells changes;
 *        DFROM=t: the REPORT_EVERY_CHAINS lines only from step t on;
 *        LW=len [LWT=c]: print the tape whenever "some run of a word of length len has count >= c" changes truth;
 *        SHAPE=1|2: each time the head reaches the left (1) / right (2) end of the written tape, print a hash of
 *        the tape with counts >= 50 abstracted, and those counts;
 *        INIT=file: start from the tape in the file (one line, tokens in tape order, head as [Sc]) instead of blank;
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
  long n = s->n; Run *v = s->v; static Run *outb, *o2b; static long outcap, o2cap; static unsigned char *bufb; static long bufcap;
  if (((n + 1) * (SMALLC + 1) + 64) > outcap) { outcap = 2 * ((n + 1) * (SMALLC + 1) + 64); outb = realloc(outb, outcap * sizeof(Run)); bufb = realloc(bufb, outcap); }
  Run *out = outb;   /* pass 1 may expand a small entry into up to SMALLC single cells */ long m = 0;
  long start = s->low - 140; if (start < 0) start = 0; if (start > n) start = n;
  memcpy(out, v, start * sizeof(Run)); m = start;
  long i = start;
  unsigned char *buf = bufb;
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
  /* pass 2: slide runs toward the head through matching single cells, absorb whole copies, merge equal runs */
  if (m + 2 > o2cap) { o2cap = 2 * (m + 2); o2b = realloc(o2b, o2cap * sizeof(Run)); }
  Run *o2 = o2b; long m2 = start;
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
  out = o2; m = m2;
  if (m > s->cap) { s->cap = m; s->v = realloc(s->v, m * sizeof(Run)); v = s->v; }
  memcpy(v, out, m * sizeof(Run)); s->n = m;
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

/* ---------- period acceleration (OBSERVATION-BASED, env PERIOD=1) ----------
 * At each moment the head reaches the left end (PERIOD=1) or right end (PERIOD=2) of the written tape, the tape is put into a
 * canonical form: runs holding n >= 50 copies of a word of length > 1 are "big", everything else is expanded into
 * cells; each big run is slid left as far as the cells allow and absorbs whole copies on both sides.  The key is the
 * cell strings and the words; the counts are kept apart.  If a key occurs 4 times at equally spaced events with the
 * counts changing by the same vector d each time, the head position by the same amount, and the step differences
 * changing by the same amount e each time, then r more periods are assumed to repeat the same way: counts += r d,
 * T += r*delta3 + e*r*(r+1)/2.  This is NOT proved: it rests on the observation that the period's computation does
 * not depend on the big counts except through the chain lengths.  Outputs using it are labelled OBSERVED. */
#define NB 50
#define MAXBIG 32
#define PHS (1 << 18)
typedef struct { u64 ev; u128 t; long long hp; int nb; u64 c[MAXBIG]; } Occ;
typedef struct { u64 key; unsigned gen; int nocc; Occ o[4]; } PSlot;
static PSlot *ptab; static unsigned pgen = 1; static u64 pev; static int PERIOD; static u64 njump; static u128 jumpsteps;
static char *cbuf; static long cbcap;
static void cbput(long *len, char c) { if (*len >= cbcap) { cbcap = cbcap ? 2 * cbcap : 1 << 16; cbuf = realloc(cbuf, cbcap); } cbuf[(*len)++] = c; }
static void pstk(Stk *s, int rev);
static void period_event(u128 MAX) {
  /* collect entries in tape order */
  int nb = 0; Run *bigp[MAXBIG + 1]; long segstart[MAXBIG + 2], segend[MAXBIG + 2]; char wbuf[MAXBIG][65]; int wl[MAXBIG]; u64 cnt[MAXBIG];
  long len = 0; segstart[0] = 0;
  for (int pass = 0; pass < 3; pass++) {
    long nn = pass == 0 ? St[0].n : pass == 2 ? St[1].n : 1;
    for (long ii = 0; ii < nn; ii++) {
      if (pass == 1) { cbput(&len, 'A' + Q); cbput(&len, '0' + HC); cbput(&len, '|'); continue; }
      Run *r = pass == 0 ? &St[0].v[ii] : &St[1].v[St[1].n - 1 - ii];
      if (r->n >= NB && r->len > 1) {
        if (nb == MAXBIG) return;
        segend[nb] = len; bigp[nb] = r; wl[nb] = r->len; cnt[nb] = r->n;
        for (int b = 0; b < r->len; b++) wbuf[nb][b] = '0' + (int)((r->w >> (pass == 0 ? r->len - 1 - b : b)) & 1);
        wbuf[nb][r->len] = 0; nb++; segstart[nb] = len;
      } else {
        for (u64 k = 0; k < r->n; k++) for (int b = 0; b < r->len; b++) cbput(&len, '0' + (int)((r->w >> (pass == 0 ? r->len - 1 - b : b)) & 1));
      }
    }
  }
  segend[nb] = len;
  if (nb == 0) return;
  /* slide and absorb (on index ranges into cbuf; R segment start moves when cells are pushed to it: we build key text) */
  /* build key: we need modifiable segments; copy into a temp string with explicit pieces */
  static char *tmp; static long tcap; long need = len + 64 * (MAXBIG + 2) * 4 + 16; if (need > tcap) { tcap = need * 2; tmp = realloc(tmp, tcap); }
  /* represent segments as [a,b) ranges; sliding moves the last cell of L to the front of R as the last cell of w:
     since after sliding w is a rotation and R gains cells w.last... we just do it symbolically with prefix buffers */
  long Ls = segstart[0], Le = segend[0];
  char pre[MAXBIG + 1][130]; int prel[MAXBIG + 1]; for (int i = 0; i <= nb; i++) prel[i] = 0;  /* cells pushed in front of segment i+1 */
  long segS[MAXBIG + 1], segE[MAXBIG + 1]; for (int i = 0; i <= nb; i++) { segS[i] = segstart[i]; segE[i] = segend[i]; }
  for (int i = 0; i < nb; i++) {
    char *w = wbuf[i]; int L = wl[i];
    /* left segment i: cells = pre[i] (prefix pushed) + cbuf[segS[i], segE[i]) ; we only slide through its cbuf part */
    int moved = 0;
    while (segE[i] > segS[i] && cbuf[segE[i] - 1] == w[L - 1] && moved < 128) {
      char c = cbuf[segE[i] - 1]; segE[i]--;
      /* R gets w[L-1] in front; w becomes c + w[0..L-2] */
      memmove(pre[i + 1] + 1, pre[i + 1], prel[i + 1]); pre[i + 1][0] = w[L - 1]; prel[i + 1]++;
      memmove(w + 1, w, L - 1); w[0] = c; moved++;
    }
    while (segE[i] - segS[i] >= L && !memcmp(cbuf + segE[i] - L, w, L)) { segE[i] -= L; cnt[i]++; }
    /* absorb at the right: R = pre[i+1] + cbuf[segS[i+1], segE[i+1]) */
    for (;;) { char t2[70]; int k = 0; for (; k < L && k < prel[i + 1]; k++) t2[k] = pre[i + 1][k];
      long q = segS[i + 1]; for (; k < L && q < segE[i + 1]; k++, q++) t2[k] = cbuf[q];
      if (k < L || memcmp(t2, w, L)) break;
      int fromp = prel[i + 1] < L ? prel[i + 1] : L; memmove(pre[i + 1], pre[i + 1] + fromp, prel[i + 1] - fromp); prel[i + 1] -= fromp; segS[i + 1] += L - fromp; cnt[i]++; }
  }
  u64 h = 1469598103934665603ull;
  for (int i = 0; i <= nb; i++) {
    for (int k = 0; k < prel[i]; k++) { h ^= (unsigned char)pre[i][k]; h *= 1099511628211ull; }
    for (long q = segS[i]; q < segE[i]; q++) { h ^= (unsigned char)cbuf[q]; h *= 1099511628211ull; }
    h ^= 0x5bd1e995; h *= 1099511628211ull;
    if (i < nb) { for (int k = 0; k < wl[i]; k++) { h ^= (unsigned char)wbuf[i][k]; h *= 1099511628211ull; } h ^= 0x9e37; h *= 1099511628211ull; }
  }
  h |= 1; pev++;
  u64 sl = h & (PHS - 1);
  while (ptab[sl].gen == pgen && ptab[sl].key != h) sl = (sl + 1) & (PHS - 1);
  PSlot *ps = &ptab[sl];
  if (ps->gen != pgen) { ps->gen = pgen; ps->key = h; ps->nocc = 0; }
  Occ cur; cur.ev = pev; cur.t = T; cur.hp = HP; cur.nb = nb; for (int i = 0; i < nb; i++) cur.c[i] = cnt[i];
  if (ps->nocc == 4) { memmove(&ps->o[0], &ps->o[1], 3 * sizeof(Occ)); ps->nocc = 3; }
  ps->o[ps->nocc++] = cur;
  if (ps->nocc < 4) return;
  Occ *o = ps->o;
  u64 dE = o[1].ev - o[0].ev; if (o[2].ev - o[1].ev != dE || o[3].ev - o[2].ev != dE) return;
  long long dh = o[1].hp - o[0].hp; if (o[2].hp - o[1].hp != dh || o[3].hp - o[2].hp != dh) return;
  long long d[MAXBIG]; int anyneg = 0;
  for (int i = 0; i < nb; i++) { d[i] = (long long)(o[1].c[i] - o[0].c[i]);
    if ((long long)(o[2].c[i] - o[1].c[i]) != d[i] || (long long)(o[3].c[i] - o[2].c[i]) != d[i]) return; if (d[i] < 0) anyneg = 1; }
  u128 dt1 = o[1].t - o[0].t, dt2 = o[2].t - o[1].t, dt3 = o[3].t - o[2].t;
  if (dt2 < dt1 || dt3 < dt2) return;          /* step counts grow (affine in growing counts) */
  u128 e = dt2 - dt1; if (dt3 - dt2 != e) return;
  /* r periods */
  u64 r = (u64)1 << 50;
  for (int i = 0; i < nb; i++) if (d[i] < 0) { u64 mg = 20 + 4 * (u64)(-d[i]); if (cnt[i] <= mg) return; u64 rr = (cnt[i] - mg) / (u64)(-d[i]); if (rr < r) r = rr; }
  (void)anyneg;
  /* do not overshoot MAX */
  for (;;) { u128 add = (u128)r * dt3 + e * ((u128)r * (r + 1) / 2); if (T + add <= MAX || r <= 1) break; r /= 2; }
  if (r < 1) return;
  u128 add = (u128)r * dt3 + e * ((u128)r * (r + 1) / 2);
  printf("JUMP T="); p128(stdout, T); printf(" period %llu events, r %llu, dT ", dE, r); p128(stdout, dt3); printf(" e "); p128(stdout, e);
  printf(" d"); for (int i = 0; i < nb; i++) printf(" %lld", d[i]); printf(" counts"); for (int i = 0; i < nb; i++) printf(" %llu", cnt[i]);
  for (int i = 0; i < nb; i++) bigp[i]->n = (u64)((long long)bigp[i]->n + (long long)r * d[i]);
  T += add; HP += (long long)r * dh; njump++; jumpsteps += add;
  printf(" -> T="); p128(stdout, T); printf("\n");
  if (getenv("JTAPE")) { printf("JTAPE"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); }
  fflush(stdout);
  pgen++;
}
static void pstk(Stk *s, int rev) {
  if (!rev) { for (long i = 0; i < s->n; i++) { Run *r = &s->v[i]; printf(" "); for (int b = r->len - 1; b >= 0; b--) putchar('0' + (int)((r->w >> b) & 1)); if (r->n > 1) printf("^%llu", r->n); } }
  else { for (long i = s->n - 1; i >= 0; i--) { Run *r = &s->v[i]; printf(" "); for (int b = 0; b < r->len; b++) putchar('0' + (int)((r->w >> b) & 1)); if (r->n > 1) printf("^%llu", r->n); } }
}
static long RC = 100; static int PROG; static long EVT; static u64 lastsig; static double DFROM; static int SHAPE, wasatl, SHD, pwasatl; static int LW, LWT = 10, lwstate = -1; static double nextp = 1e6;
int main(int argc, char **argv) {
  if (getenv("RC")) RC = atol(getenv("RC"));
  if (getenv("PROG")) PROG = 1;
  if (getenv("EVT")) EVT = atol(getenv("EVT"));
  if (getenv("DFROM")) DFROM = atof(getenv("DFROM"));
  if (getenv("SHAPE")) SHAPE = atoi(getenv("SHAPE"));
  if (getenv("SHD")) SHD = 1;
  if (getenv("PERIOD")) { PERIOD = atoi(getenv("PERIOD")); if (PERIOD != 2) PERIOD = 1; ptab = calloc(PHS, sizeof(PSlot)); }
  if (getenv("LW")) LW = atoi(getenv("LW"));
  if (getenv("LWT")) LWT = atoi(getenv("LWT"));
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
  if (getenv("INIT")) {   /* start from a tape written as by pstk: tokens in tape order, the head as [Sc]; T counts from 0 */
    FILE *f = fopen(getenv("INIT"), "r"); static char line[1 << 20]; if (!f || !fgets(line, sizeof line, f)) { printf("bad INIT\n"); return 1; }
    char *tok[1 << 16]; int nt = 0; for (char *t = strtok(line, " \n"); t && nt < (1 << 16); t = strtok(NULL, " \n")) tok[nt++] = t;
    int hpos = -1; for (int i = 0; i < nt; i++) if (tok[i][0] == '[') hpos = i;
    if (hpos < 0) { printf("INIT: no head\n"); return 1; }
    Q = tok[hpos][1] - 'A'; HC = tok[hpos][2] - '0';
    for (int i = 0; i < hpos; i++) { char *c = strchr(tok[i], '^'); u64 n = c ? strtoull(c + 1, 0, 10) : 1; int len = c ? (int)(c - tok[i]) : (int)strlen(tok[i]);
      u64 w = 0; for (int b = 0; b < len; b++) w |= (u64)(tok[i][len - 1 - b] - '0') << b; Run r = { w, n, len }; rawpush(&St[0], r); }
    for (int i = nt - 1; i > hpos; i--) { char *c = strchr(tok[i], '^'); u64 n = c ? strtoull(c + 1, 0, 10) : 1; int len = c ? (int)(c - tok[i]) : (int)strlen(tok[i]);
      u64 w = 0; for (int b = 0; b < len; b++) w |= (u64)(tok[i][b] - '0') << b; Run r = { w, n, len }; rawpush(&St[1], r); }
    fclose(f);
  }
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
    if (EVT && (chained || plain % 4096 == 0)) {
      u64 h = 1469598103934665603ull;
      for (int sd = 0; sd < 2; sd++) { for (long i = 0; i < St[sd].n; i++) if (St[sd].v[i].n * St[sd].v[i].len >= (u64)EVT) { h ^= (u64)St[sd].v[i].len; h *= 1099511628211ull; } h ^= 77; h *= 1099511628211ull; }
      if (h != lastsig) { lastsig = h;
        printf("EVT T="); p128(stdout, T); printf(" HP %lld |", HP);
        pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); fflush(stdout); }
    }
    if (LW && (chained || plain % 4096 == 0)) {
      u64 mx = 0; for (int sd = 0; sd < 2; sd++) for (long i = 0; i < St[sd].n; i++) if (St[sd].v[i].len == LW && St[sd].v[i].n > mx) mx = St[sd].v[i].n;
      int stt = mx >= (u64)LWT;
      if (stt != lwstate) { lwstate = stt;
        printf("LW%d T=", stt); p128(stdout, T); printf(" HP %lld maxcount %llu |", HP, mx);
        pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); fflush(stdout); }
    }
    if (PERIOD) { int atl = St[PERIOD - 1].n == 0; if (atl && !pwasatl) period_event(MAX); pwasatl = atl; }
    if (SHAPE) {
      int atl = St[SHAPE - 1].n == 0;
      if (atl && !wasatl && (double)T >= DFROM) {
        u64 h = 1469598103934665603ull; char cb[4096]; int cl = 0;
        h ^= Q * 7 + HC; h *= 1099511628211ull;
        for (int sd = 0; sd < 2; sd++) { for (long i = 0; i < St[sd].n; i++) { Run *r = &St[sd].v[i];
            h ^= r->w * 1315423911ull + r->len; h *= 1099511628211ull;
            if (r->n >= 50) { if (cl < 4000) cl += sprintf(cb + cl, " %llu", r->n); h ^= 999; } else h ^= r->n;
            h *= 1099511628211ull; } h ^= 55; h *= 1099511628211ull; }
        printf("SH T="); p128(stdout, T); printf(" %016llx%s", h, cb);
        if (SHD) { printf(" |"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); }
        printf("\n");
      }
      wasatl = atl;
    }
    if (PROG && (double)T >= nextp) {
      while ((double)T >= nextp) nextp *= 1.3335214321633240;   /* 10^(1/8) */
      printf("PROG T="); p128(stdout, T); printf(" plain %llu chains %llu runs %ld+%ld HP %lld rules %llu |", plain, nchain, St[0].n, St[1].n, HP, nrules);
      pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); fflush(stdout);
      if (RF[0]) { fflush(RF[0]); fflush(RF[1]); }
    }
    if (rep && chained && nchain % rep == 0 && (double)T >= DFROM) {
      printf("T="); p128(stdout, T); printf(" plain %llu chains %llu runs %ld+%ld HP %lld", plain, nchain, St[0].n, St[1].n, HP);
      if (dump) { printf(" |"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); }
      printf("\n"); fflush(stdout);
    }
  }
  u128 sigma = HC; for (int sd = 0; sd < 2; sd++) for (long i = 0; i < St[sd].n; i++) sigma += (u128)St[sd].v[i].n * __builtin_popcountll(St[sd].v[i].w);
  printf("END %s T=", why); p128(stdout, T); printf(" sigma="); p128(stdout, sigma);
  printf(" state %c HP %lld plainsteps %llu chains %llu chainsteps ", 'A' + Q, HP, plain, nchain); p128(stdout, chainsteps);
  printf(" runs %ld+%ld checks %lld mismatches %lld bigperiod_chains %llu distinct_rules %llu jumps %llu jumpsteps ", St[0].n, St[1].n, nchk, nmis, nbig, nrules, njump); p128(stdout, jumpsteps); printf("\n");
  if (dump) { printf("TAPE"); pstk(&St[0], 0); printf(" [%c%d]", 'A' + Q, HC); pstk(&St[1], 1); printf("\n"); }
  return 0;
}
