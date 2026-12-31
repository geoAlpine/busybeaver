/* agEN_pds.c (agent EN, 2026-12-31): a nested-word (pushdown) abstraction of the 9-rule system M of AGEJ.
 *
 * L is kept as an EXACT pushdown stack of abstract runs (bit, length class); R is kept as a finite control:
 * a window of at most K explicit abstract runs (nearest the head) plus a tail state = (first bit, Q(tail)),
 * where Q(w) is the set of states of a fixed cell-level NFA N (the digit grammar of AGDU DU-2 with the end
 * segments of AGEH EH-4) from which the tail word w (followed by blank) is accepted.  Q is an exact abstraction:
 * prefixing a run is a function of Q, and popping a run is the exact preimage over all reachable Q-states.
 * Length classes: exact 1..T-1, and for l >= T the residue l mod 3 (checked to be exact for N).
 * The call/return matching of L (pushes by MAC_I/MAC_II0, pops by MAC_II1/episodes) is handled exactly by the
 * pushdown summary algorithm (context-free reachability): a pop returns to precisely the control states
 * that are consistent with the push that created the popped symbol.
 * The rules are those of agEJ_rules.c (pure, FLAGS = 4), each split into micro-steps that touch the top of L only.
 * Soundness: every concrete M configuration reachable from INIT abstracts to a reachable abstract configuration,
 * PROVIDED no "ABSORB" failure is reported (an absorption failure = a run sank into the tail that N cannot parse;
 * such a branch is not explored, so the result is then not a proof).
 * Output: CLOSED (no abstract X, no absorption failure) or the list of abstract X / failures with a discovery chain.
 * usage: agEN_pds A|B K T MAXHEADS [initfile|-] [lawfile]
 *   K = window size (runs), T = length threshold (8: the NFA of agEN_nfa.h is periodic from length 6 on, checked).
 *   lawfile: LAW lines of agEN_conc (the phase law census); the law is then CHECKED at every event head (LAW FAIL)
 *   and used to prune tail pops (sound only if no LAW FAIL is reported).
 *   Checked at every successor: INV = "R in Lang or 1.Lang" (INV FAIL); pops are pruned to aligned parses (sound only if
 *   no INV FAIL).  Verdict CLOSED only if X = INV FAIL = LAW FAIL = 0 and the worklist is empty.
 * Development history (kept in agEN_pds.c's comments only): a "phi" field (history-tracked parse states) was tried and
 *   found UNSOUND (pre over pushes need not exist); phi is now always 0 and unused.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned long long ull;
typedef uint64_t u64;

static int K, T, NC;            /* NC = number of length classes = T+2 (values 1..T+2) */
#define INFV 255                 /* blank (infinite 0-run) */

/* ---------------- length classes ---------------- */
static int cls(long l) { if (l < T) return (int)l; int r = (int)(l % 3); int v = T; while (v % 3 != r) v++; return v; }
static int isexact(int v) { return v < T; }
static int cadd(int a, int b) { if (isexact(a) && isexact(b)) return cls(a + b); return cls((long)T * 3 + a + b); }
/* all classes of l - d for l in class a (d small exact), results >= 0 (0 = vanished) */
static int csub(int a, int d, int *out) {
    int n = 0;
    if (isexact(a)) { if (a - d >= 0) out[n++] = a - d; return n; }
    for (long l = T; l < T + 3 * 4; l++) if (cls(l) == a) { int v = cls(l - d); int dup = 0; for (int i = 0; i < n; i++) if (out[i] == v) dup = 1; if (!dup) out[n++] = v; }
    return n;
}
static long crep(int v, int i) { if (isexact(v)) return v; long l = T; while (cls(l) != v) l++; return l + 3 * i; }

/* ---------------- the NFA N ---------------- */
#define MAXQ 64
static int NQ; static u64 D[MAXQ][2]; static u64 FLAG;   /* D[q][b]: successor set; FLAG: may be followed by blank */
static int newq(void) { D[NQ][0] = D[NQ][1] = 0; return NQ++; }
static void tr(int a, int b, int c) { D[a][b] |= 1ULL << c; }
static int qF, qB;   /* qB = the borrowed start = the state after the first 1 of a digit */
static void path(int from, const char *s, int to) {    /* s: cells; to = -1: end at a fresh flagged state */
    int cur = from;
    for (int i = 0; s[i]; i++) {
        int b = s[i] - '0'; int nx;
        if (!s[i + 1] && to >= 0) nx = to; else nx = newq();
        tr(cur, b, nx); cur = nx;
    }
    if (to < 0) FLAG |= 1ULL << cur;
}
#include "agEN_nfa.h"
static u64 BLANKQ;
static u64 pre1(u64 X, int b) { u64 r = 0; for (int q = 0; q < NQ; q++) if (D[q][b] & X) r |= 1ULL << q; return r; }
static u64 prerun(u64 X, int b, long l) { for (long i = 0; i < l; i++) X = pre1(X, b); return X; }

/* ---------------- tail states U = (first bit or 2 = blank, Q) ---------------- */
#define MAXU 200000
static int NU; static int ub[MAXU]; static u64 uq[MAXU];
#define UH (1 << 20)
static int uhash[UH];
static int uget(int b, u64 q) {
    ull h = ((ull)q * 0x9E3779B97F4A7C15ULL ^ (ull)b * 77) & (UH - 1);
    while (uhash[h]) { int i = uhash[h] - 1; if (ub[i] == b && uq[i] == q) return i; h = (h + 1) & (UH - 1); }
    if (NU >= MAXU) { printf("U OVF\n"); exit(3); }
    ub[NU] = b; uq[NU] = q; uhash[h] = NU + 1; return NU++;
}
static int *upre;   /* upre[u*2*NC + b*NC + (v-1)] = tail after prefixing run (b, class v) to tail u, -1 if invalid/empty */
typedef struct { int b, v, u; } popent;
static popent *pops; static int *popst, *popn;
static void buildU(void) {
    BLANKQ = FLAG; for (int it = 0; it < 64; it++) BLANKQ |= pre1(BLANKQ, 0);  /* zeros of the blank may end a digit */
    NU = 0; memset(uhash, 0, sizeof(uhash));
    uget(2, BLANKQ);
    upre = malloc(sizeof(int) * (size_t)MAXU * 2 * NC);
    static u64 P[2][40][MAXQ];
    for (int b = 0; b < 2; b++) for (int v = 1; v <= NC; v++) for (int q = 0; q < NQ; q++) {
        P[b][v][q] = prerun(1ULL << q, b, crep(v, 0));
        if (!isexact(v)) for (int k = 1; k < 8; k++) if (prerun(1ULL << q, b, crep(v, k)) != P[b][v][q]) { printf("CLASS NOT EXACT T=%d v=%d q=%d\n", T, v, q); exit(3); }
    }
    for (int i = 0; i < NU; i++) {
        for (int b = 0; b < 2; b++) for (int v = 1; v <= NC; v++) {
            int res = -1;
            if (ub[i] == b) res = -1;
            else if (ub[i] == 2 && b == 0) res = -1;
            else { u64 q = 0, X = uq[i]; for (int t = 0; t < NQ; t++) if (X >> t & 1) q |= P[b][v][t]; if (q) res = uget(b, q); }
            upre[(size_t)i * 2 * NC + b * NC + v - 1] = res;
        }
    }
    /* pops: for each tail u, all (b, v, u') with upre(u', b, v) = u */
    popn = calloc(NU, sizeof(int)); popst = calloc(NU + 1, sizeof(int));
    for (int i = 0; i < NU; i++) for (int k = 0; k < 2 * NC; k++) { int r = upre[(size_t)i * 2 * NC + k]; if (r >= 0) popn[r]++; }
    for (int i = 0; i < NU; i++) popst[i + 1] = popst[i] + popn[i];
    pops = malloc(sizeof(popent) * (popst[NU] + 1)); memset(popn, 0, sizeof(int) * NU);
    for (int i = 0; i < NU; i++) for (int k = 0; k < 2 * NC; k++) { int r = upre[(size_t)i * 2 * NC + k]; if (r >= 0) { popent e = { k / NC, k % NC + 1, i }; pops[popst[r] + popn[r]++] = e; } }
    printf("NFA states %d, tail states %d, pop entries %d\n", NQ, NU, popst[NU]);
}
static int upref(int u, int b, int v) { return upre[(size_t)u * 2 * NC + b * NC + v - 1]; }

/* ---------------- control states ---------------- */
#define KMAX 12
typedef struct { uint8_t pc, x, wn, wfb; uint8_t wl[KMAX]; int32_t tail; uint64_t phi; } ctl;  /* phi: possible parse states of N at the head */  /* window: wn runs, first bit wfb, alternating */
enum { DISP, MACI2, EXT2, EXT3, RALOOP, RAAFT0, MERGE03, IIB, II1C, II0M, II0P2, RB1, RB3LOOP, RB3AFT0, NPC };
static const char *pcname[NPC] = { "DISP", "MACI2", "EXT2", "EXT3", "RALOOP", "RAAFT0", "MERGE03", "IIB", "II1C", "II0M", "II0P2", "RB1", "RB3LOOP", "RB3AFT0" };
#define CH (1 << 24)
static ctl *cst; static int ncst, ccap; static int *chash;
static ull chk(const ctl *c) { ull h = c->pc * 1315423911ULL ^ c->x * 2654435761ULL ^ c->wn * 97 ^ c->wfb * 131 ^ (ull)c->tail * 0x9E3779B97F4A7C15ULL ^ c->phi * 0xC2B2AE3D27D4EB4FULL; for (int i = 0; i < c->wn; i++) h = h * 1000003 ^ c->wl[i]; return h; }
static int ceq(const ctl *a, const ctl *b) { if (a->pc != b->pc || a->x != b->x || a->wn != b->wn || a->tail != b->tail || a->phi != b->phi) return 0; if (a->wn && a->wfb != b->wfb) return 0; for (int i = 0; i < a->wn; i++) if (a->wl[i] != b->wl[i]) return 0; return 1; }
static int cid(ctl c) {
    if (c.wn == 0) c.wfb = 0; for (int i = c.wn; i < KMAX; i++) c.wl[i] = 0;
    ull h = chk(&c) & (CH - 1);
    while (chash[h]) { int i = chash[h] - 1; if (ceq(&cst[i], &c)) return i; h = (h + 1) & (CH - 1); }
    if (ncst >= ccap) { ccap = ccap ? ccap * 2 : 1 << 20; cst = realloc(cst, sizeof(ctl) * ccap); }
    if (ncst > CH / 2) { printf("CTL OVF\n"); exit(3); }
    cst[ncst] = c; chash[h] = ncst + 1; return ncst++;
}

/* ---------------- R operations (on ctl; nondeterministic -> lists) ---------------- */
#define MAXL 4096
typedef struct { int n; ctl c[MAXL]; } clist;
static ull nabsorbfail; static int absorbprint;
static void prctl(const ctl *c);
static void report_chain(int h); static int curhead;
static int *hc, *hs, *hpar;   /* heads: control, symbol, discovery parent */
/* window run i bit */
static int wbit(const ctl *c, int i) { return (c->wfb + i) & 1; }
static int rblank(const ctl *c) { return c->wn == 0 && ub[c->tail] == 2; }

static int JJ = 2;   /* concrete invariant (agEN_conc): R = (at most JJ junk runs) + a word accepted from F or B */
static u64 fwd1(u64 X, int b) { u64 r = 0; for (int q = 0; q < NQ; q++) if (X >> q & 1) r |= D[q][b]; return r; }
static u64 fwdrun(u64 X, int b, int v) { long l = crep(v, 0); for (long i = 0; i < l && X; i++) X = fwd1(X, b); return X; }
static ull ninvfail; static int invprint;
/* P = the states at the window/tail boundary that lie on an aligned parse (start F or B at a run boundary i <= JJ,
 * or one cell into a 0-run of length >= 2) of R = window + tail.  Returns 0 iff the invariant fails.
 * If the window is too short to contain every possible alignment point, P = Q(tail) (no information). */
static u64 g_start, START1;   /* start set for pop pruning: START' or the phase-law set of the current L top (DISP only) */
static u64 boundP(const ctl *c) {
    /* invariant (agEN_conc, 3M events: R is always in Lang or 1.Lang, Lang = words accepted from F or B):
     * P = states at the window/tail boundary on a parse of the whole R from START' = {F, B, J0}. 0 iff it fails. */
    u64 Qs[KMAX + 2]; int n = c->wn; u64 START = g_start;
    Qs[n] = uq[c->tail];
    for (int i = n - 1; i >= 0; i--) Qs[i] = prerun(Qs[i + 1], wbit(c, i), crep(c->wl[i], 0));
    u64 X = Qs[0] & START;
    for (int t = 0; t < n && X; t++) X = fwdrun(X, wbit(c, t), c->wl[t]);
    return X & Qs[n];
}
/* move the bottom window runs into the tail until wn <= K; 0 on absorption failure */
static int absorb(ctl *c) {
    while (c->wn > K) {
        int i = c->wn - 1; int b = wbit(c, i), v = c->wl[i];
        if (ub[c->tail] == 2 && b == 0) { c->wn--; continue; }
        int r = upref(c->tail, b, v);
        if (r < 0) { nabsorbfail++; if (absorbprint < 30) { absorbprint++; printf("ABSORB FAIL: "); prctl(c); if (absorbprint <= 2) report_chain(curhead); } return 0; }
        c->tail = r; c->wn--;
    }
    return 1;
}
/* pop one run from the tail into the bottom of the window (all choices) */
static void fill1(const ctl *c, clist *out) {
    int u = c->tail; u64 P = boundP(c);
    for (int k = popst[u]; k < popst[u + 1]; k++) {
        ctl d = *c; int b = pops[k].b;
        if (d.wn == 0) d.wfb = b; else if (wbit(&d, d.wn - 1) == b) continue;
        if (!(fwdrun(P, b, pops[k].v) & uq[pops[k].u])) continue;   /* not on an aligned parse: pruned (sound given the invariant) */
        d.wl[d.wn++] = (uint8_t)pops[k].v; d.tail = pops[k].u;
        if (out->n >= MAXL) { printf("CLIST OVF\n"); exit(3); }
        out->c[out->n++] = d;
    }
}
static void fill(const ctl *c, int need, clist *out) {    /* window >= need runs, or tail blank */
    static clist cur, nxt;
    out->n = 0; cur.n = 1; cur.c[0] = *c;
    while (cur.n) {
        nxt.n = 0;
        for (int i = 0; i < cur.n; i++) {
            if (cur.c[i].wn >= need || ub[cur.c[i].tail] == 2) { if (out->n >= MAXL) { printf("CLIST OVF\n"); exit(3); } out->c[out->n++] = cur.c[i]; }
            else fill1(&cur.c[i], &nxt);
        }
        cur.n = nxt.n; memcpy(cur.c, nxt.c, sizeof(ctl) * nxt.n);
    }
}
/* push run (b, v) at the front of R (merge with the first run); appends results to out */
static void rpush(const ctl *c0, int b, int v, clist *out) {
    if (v == 0) { out->c[out->n++] = *c0; return; }
    const ctl *c = c0;
    if (c->wn == 0) {
        if (ub[c->tail] == 2) { if (b == 0) { out->c[out->n++] = *c; return; } ctl d = *c; d.wn = 1; d.wfb = 1; d.wl[0] = (uint8_t)v; out->c[out->n++] = d; return; }
        if (ub[c->tail] == b) {   /* must merge with the tail's first run: pop it */
            clist a; a.n = 0; fill1(c, &a);
            for (int i = 0; i < a.n; i++) { ctl d = a.c[i]; d.wl[0] = (uint8_t)cadd(d.wl[0], v); if (absorb(&d)) out->c[out->n++] = d; }
            return;
        }
        ctl d = *c; d.wn = 1; d.wfb = b; d.wl[0] = (uint8_t)v; if (absorb(&d)) out->c[out->n++] = d; return;
    }
    ctl d = *c;
    if (d.wfb == b) { d.wl[0] = (uint8_t)cadd(d.wl[0], v); out->c[out->n++] = d; return; }
    memmove(d.wl + 1, d.wl, d.wn); d.wl[0] = (uint8_t)v; d.wfb = b; d.wn++;
    if (absorb(&d)) out->c[out->n++] = d;
}
/* push a sequence of runs (given right-to-left as they must be pushed: first element pushed first) */
static void rpushseq(clist *in, const int *bs, const int *vs, int n) {
    static clist t;
    for (int k = 0; k < n; k++) {
        t.n = 0; for (int i = 0; i < in->n; i++) rpush(&in->c[i], bs[k], vs[k], &t);
        in->n = t.n; memcpy(in->c, t.c, sizeof(ctl) * t.n);
    }
}
/* subtract d from the first run of R (bit b must match); removes it if 0 */
static void rdec(const ctl *c, int d, clist *out) {
    int r[8]; int n = csub(c->wl[0], d, r);
    for (int i = 0; i < n; i++) {
        ctl e = *c;
        if (r[i] == 0) { memmove(e.wl, e.wl + 1, e.wn - 1); e.wn--; e.wfb ^= 1; }
        else e.wl[0] = (uint8_t)r[i];
        out->c[out->n++] = e;
    }
}

/* ---------------- L symbols ---------------- */
/* 0 = blank bottom; else 1 + b*NC + (v-1) */
static int sym(int b, int v) { return 1 + b * NC + v - 1; }
static int sbitof(int s) { return (s - 1) / NC; }
static int svof(int s) { return (s - 1) % NC + 1; }


/* phase law (agEN_conc census, 3M pure events): at an event, with L top run t and R's Q-set:
 *   t = 1^j, j = 2 mod 3: R in 1.Lang_F;  t = 1^j, j = 0 mod 3: R in Lang_F;  t = 0^1: R in Lang_B;
 *   t = 0^z, z >= 2: R in Lang_F;  L blank: R in Lang_B.   (j = 1 mod 3 never occurs.)  Returns the required start set. */
static int LAWLOADED; static int lawand[2][40], lawor[2][40], lawandb, laworb;
static u64 mem2set(int m) { u64 r = 0; if (m & 1) r |= 1ULL << qF; if (m & 2) r |= 1ULL << qB; if (m & 4) r |= 1ULL << qJF; if (m & 8) r |= 1ULL << qJB; return r; }
static void loadlaw(const char *fn) {
    FILE *f = fopen(fn, "r"); if (!f) { printf("no law file\n"); exit(2); }
    for (int b = 0; b < 2; b++) for (int v = 0; v < 40; v++) { lawand[b][v] = 15; lawor[b][v] = 0; } lawandb = 15; laworb = 0;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char sy[16]; int m; unsigned long long n;
        if (sscanf(line, "LAW %15s mem=%d n=%llu", sy, &m, &n) != 3) continue;
        if (!strcmp(sy, "blank")) { lawandb &= m; laworb |= m; continue; }
        int b = sy[0] == 'a'; int v = atoi(sy + 1); lawand[b][v] &= m; lawor[b][v] |= m;
    }
    fclose(f); LAWLOADED = 1;
    for (int b = 0; b < 2; b++) for (int v = 1; v <= NC; v++) printf("LAWTAB %c%d and=%d or=%d\n", b ? 'a' : '.', v, lawor[b][v] ? lawand[b][v] : -1, lawor[b][v]);
    printf("LAWTAB blank and=%d or=%d\n", lawandb, laworb);
}
/* the start set required at an event with L top `top` (0 = never observed: the law forbids this top) */
static u64 lawset(int top) {
    if (!LAWLOADED) return START1;
    int a, o; if (top == 0) { a = lawandb; o = laworb; } else { a = lawand[sbitof(top)][svof(top)]; o = lawor[sbitof(top)][svof(top)]; }
    if (!o) return 0;
    return a ? mem2set(a) : mem2set(o);
}
static ull nlawfail; static int lawprint;
/* ---------------- successors ---------------- */
typedef struct { int kind; int c; int g1, g2; } succ;   /* kind 0 pop (c), 1 replace (c, g1), 2 push (c, g1 top, g2 below) */
static succ SU[1 << 16]; static int nsu;
static ull nX; static int Xprint;
static void Xhit(const ctl *c, int top, const char *why) {
    nX++;
    if (Xprint < 12) {
        Xprint++; printf("ABSTRACT X (%s): top=", why);
        if (top == 0) printf("blank"); else printf("%c%d", sbitof(top) ? 'a' : '.', svof(top));
        printf(" "); prctl(c); report_chain(curhead);
    }
}
static void addS(int kind, const ctl *c, int g1, int g2) {
    if (nsu >= (1 << 16)) { printf("SU OVF\n"); exit(3); }
    u64 sv = g_start; g_start = START1;
    int okinv = (c->wn == 0 && ub[c->tail] == 2) || boundP(c);
    g_start = sv;
    if (!okinv) {
        ninvfail++; if (invprint < 6) { invprint++; printf("INV FAIL (R not in Lang or 1.Lang) after step from: "); prctl(&cst[hc[curhead]]); printf("   top="); if (hs[curhead]) printf("%c%d", sbitof(hs[curhead]) ? 'a' : '.', svof(hs[curhead])); else printf("blank"); printf(" -> "); prctl(c); if (invprint <= 2) report_chain(curhead); }
        return;
    }
    SU[nsu].kind = kind; SU[nsu].c = cid(*c); SU[nsu].g1 = g1; SU[nsu].g2 = g2; nsu++;
}
static void addSl(int kind, clist *l, int g1, int g2) { for (int i = 0; i < l->n; i++) addS(kind, &l->c[i], g1, g2); }
/* push the run (0,3) onto a top symbol that is a 0-run or blank (merge): replace */
static int merge0(int top, int add) { if (top == 0) return 0; return sym(0, cadd(svof(top), add)); }
static void pushblock(clist *l) { int bs[2] = { 0, 1 }, vs[2] = { 1, 3 }; rpushseq(l, bs, vs, 2); }   /* R: 1110 in front */

static void step(const ctl *c0, int top) {
    nsu = 0;
    ctl c = *c0; c.pc = DISP;
    int tb = top ? sbitof(top) : 0, tv = top ? svof(top) : INFV;
    static clist A, B2;
    switch (c0->pc) {
    case DISP: {
        g_start = lawset(top) ? lawset(top) : START1;
        fill(&c, 3, &A);
        g_start = START1;
        for (int i = 0; i < A.n; i++) {
            ctl d = A.c[i];
            if (rblank(&d) || wbit(&d, 0) == 0) {
                /* R starts with 0 */
                if (!rblank(&d) && d.wl[0] == 1 && d.wn >= 2) {
                    /* MAC_I: R = 0 1^k 0 R' (d.wn >= 2 since a 0-run is followed by a 1-run) */
                    int k = d.wl[1];
                    ctl e = d; memmove(e.wl, e.wl + 2, e.wn - 2); e.wn -= 2;   /* first bit stays 0 */
                                        B2.n = 0;
                    if (e.wn > 0) rdec(&e, 1, &B2); else B2.c[B2.n++] = e;   /* the trailing 0 (blank if R ends) */
                    int km[8]; int nk = csub(k, 1, km);
                    for (int a = 0; a < B2.n; a++) for (int q = 0; q < nk; q++) {
                        ctl f = B2.c[a]; f.pc = DISP;
                        if (tb == 1 && top) {
                            int g = sym(1, cadd(tv, 3));
                            if (km[q] == 0) addS(1, &f, g, 0); else addS(2, &f, sym(0, km[q]), g);
                        } else {
                            if (km[q] == 0) addS(2, &f, sym(1, 3), top);
                            else { f.pc = MACI2; f.x = (uint8_t)km[q]; addS(2, &f, sym(1, 3), top); }
                        }
                    }
                    continue;
                }
                /* RA */
                if (top && tb == 1) {
                    if (rblank(&d) && tv == 3) { ctl e = d; e.pc = EXT2; addS(0, &e, 0, 0); }
                    else Xhit(&d, top, "X2: RA with L ending in 1");
                    continue;
                }
                ctl e = d; B2.n = 0;
                if (rblank(&e)) B2.c[B2.n++] = e; else rdec(&e, 2, &B2);
                for (int a = 0; a < B2.n; a++) { ctl f = B2.c[a]; f.pc = RALOOP; addS(1, &f, top, 0); }
                continue;
            }
            /* R starts with 1 */
            if (top && tb == 1) { ctl e = d; e.pc = IIB; e.x = (uint8_t)tv; addS(0, &e, 0, 0); }
            else { ctl e = d; e.pc = IIB; e.x = 0; addS(1, &e, top, 0); }
        }
        break; }
    case MACI2: { ctl e = c; addS(2, &e, sym(0, c0->x), top); break; }
    case EXT2: if (top && tb == 0 && tv == 1) { c.pc = EXT3; addS(0, &c, 0, 0); } else Xhit(c0, top, "X2: EXT shape fails (0)"); break;
    case EXT3:
        if (top && tb == 1) {
            /* L: 1^c -> 1^(c-1); R (blank) := 111 0 1 0 11 */
            int bs[5] = { 1, 0, 1, 0, 1 }, vs[5] = { 2, 1, 1, 1, 3 };
            int r[8]; int n = csub(tv, 1, r);
            A.n = 1; A.c[0] = c; rpushseq(&A, bs, vs, 5);
            for (int q = 0; q < n; q++) { if (r[q] == 0) addSl(0, &A, 0, 0); else addSl(1, &A, sym(1, r[q]), 0); }
        } else Xhit(c0, top, "X2: EXT shape fails (1)");
        break;
    case RALOOP:
        if (top && tb == 0 && tv == 1) { c.pc = RAAFT0; addS(0, &c, 0, 0); }
        else if (top == 0 || tb == 0) {
            /* CUT: frame z >= 2 -> z-2, R: one more block */
            A.n = 1; A.c[0] = c; pushblock(&A);
            if (top == 0) addSl(1, &A, 0, 0);
            else { int r[8]; int n = csub(tv, 2, r); for (int q = 0; q < n; q++) { if (r[q] == 0) addSl(0, &A, 0, 0); else addSl(1, &A, sym(0, r[q]), 0); } }
        } else Xhit(c0, top, "RALOOP sees a 1-run (impossible)");
        break;
    case RAAFT0:
        if (top && tb == 1) {
            if (tv == 3) { A.n = 1; A.c[0] = c; pushblock(&A); for (int i = 0; i < A.n; i++) A.c[i].pc = RALOOP; addSl(0, &A, 0, 0); }
            else if (tv >= 4) {   /* D1EP: 1^e -> 1^(e-4) 0^3, R: one more block */
                A.n = 1; A.c[0] = c; pushblock(&A);
                int r[8]; int n = csub(tv, 4, r);
                for (int q = 0; q < n; q++) {
                    if (r[q] == 0) { for (int i = 0; i < A.n; i++) { ctl e = A.c[i]; e.pc = MERGE03; addS(0, &e, 0, 0); } }
                    else addSl(2, &A, sym(0, 3), sym(1, r[q]));
                }
            } else Xhit(c0, top, "X1: RA face 1 or 2");
        } else Xhit(c0, top, "RAAFT0 sees no 1-run");
        break;
    case MERGE03:
        if (top == 0 || tb == 0) addS(1, &c, merge0(top, 3), 0); else Xhit(c0, top, "MERGE03 on a 1-run (impossible)");
        break;
    case IIB: {
        int j = c0->x;
        if (top && tb == 1) { Xhit(c0, top, "IIB sees a 1-run (impossible)"); break; }
        int z = top ? tv : INFV;
        if (z == 1) {   /* II1: pop 0, then 1^c -> 1^(c-1); R: dec first 1, push 0, push 1^(j+2) */
            A.n = 0; rdec(&c, 1, &A);
            int bs[2] = { 0, 1 }, vs[2] = { 1, cadd(j, 2) }; rpushseq(&A, bs, vs, 2);
            for (int i = 0; i < A.n; i++) { ctl e = A.c[i]; e.pc = II1C; addS(0, &e, 0, 0); }
        } else if (z == 2) {
            ctl e = c; e.pc = RB1; e.x = (uint8_t)j; addS(0, &e, 0, 0);
        } else {   /* II0: z >= 3 or blank: frame z -> z-3, R: dec first 1; L: push 111 (merge) and 0^(j+1) */
            A.n = 0; rdec(&c, 1, &A);
            int jp1 = cadd(j, 1);
            if (z == INFV) { for (int i = 0; i < A.n; i++) { ctl e = A.c[i]; e.pc = II0P2; e.x = (uint8_t)jp1; addS(2, &e, sym(1, 3), 0); } }
            else {
                int r[8]; int n = csub(z, 3, r);
                for (int q = 0; q < n; q++) for (int i = 0; i < A.n; i++) {
                    ctl e = A.c[i]; e.x = (uint8_t)jp1;
                    if (r[q] == 0) { e.pc = II0M; addS(0, &e, 0, 0); }
                    else { e.pc = II0P2; addS(2, &e, sym(1, 3), sym(0, r[q])); }
                }
            }
        }
        break; }
    case II1C:
        if (top && tb == 1) { int r[8]; int n = csub(tv, 1, r); for (int q = 0; q < n; q++) { if (r[q] == 0) addS(0, &c, 0, 0); else addS(1, &c, sym(1, r[q]), 0); } }
        else Xhit(c0, top, "II1C sees no 1-run (impossible)");
        break;
    case II0M:   /* the frame was exactly 3: top is the base 1^c; merge 111 and push 0^(j+1) */
        if (top && tb == 1) addS(2, &c, sym(0, c0->x), sym(1, cadd(tv, 3)));
        else Xhit(c0, top, "II0M sees no 1-run (impossible)");
        break;
    case II0P2: addS(2, &c, sym(0, c0->x), top); break;   /* top is the 111 just pushed */
    case RB1: {
        int m = c0->x;
        if (!(top && tb == 1)) { Xhit(c0, top, "RB: nothing below the 0 0"); break; }
        if (tv >= 4) {   /* RB4 */
            A.n = 0; rdec(&c, 1, &A);
            int bs[3] = { 0, 1, 0 }, vs[3] = { 1, cadd(m, 2), 1 }; rpushseq(&A, bs, vs, 3);
            int r[8]; int n = csub(tv, 4, r);
            for (int q = 0; q < n; q++) {
                if (r[q] == 0) { for (int i = 0; i < A.n; i++) { ctl e = A.c[i]; e.pc = MERGE03; addS(0, &e, 0, 0); } }
                else addSl(2, &A, sym(0, 3), sym(1, r[q]));
            }
        } else if (tv == 3) {
            A.n = 0; rdec(&c, 1, &A);
            int bs[4] = { 0, 1, 0, 1 }, vs[4] = { 1, cadd(m, 2), 2, 3 }; rpushseq(&A, bs, vs, 4);
            for (int i = 0; i < A.n; i++) { ctl e = A.c[i]; e.pc = RB3LOOP; addS(0, &e, 0, 0); }
        } else Xhit(c0, top, "X1: RB face 1 or 2");
        break; }
    case RB3LOOP:
        if (top && tb == 0 && tv == 1) { c.pc = RB3AFT0; addS(0, &c, 0, 0); }
        else if (top == 0 || tb == 0) {   /* RB3SS: frame z' >= 2 -> z'-2 */
            if (top == 0) addS(1, &c, 0, 0);
            else { int r[8]; int n = csub(tv, 2, r); for (int q = 0; q < n; q++) { if (r[q] == 0) addS(0, &c, 0, 0); else addS(1, &c, sym(0, r[q]), 0); } }
        } else Xhit(c0, top, "RB3LOOP sees a 1-run (impossible)");
        break;
    case RB3AFT0:
        if (top && tb == 1) {
            if (tv == 3) { A.n = 1; A.c[0] = c; pushblock(&A); for (int i = 0; i < A.n; i++) A.c[i].pc = RB3LOOP; addSl(0, &A, 0, 0); }
            else if (tv >= 4) {   /* RB3C4S */
                int r[8]; int n = csub(tv, 4, r);
                for (int q = 0; q < n; q++) {
                    if (r[q] == 0) { ctl e = c; e.pc = MERGE03; addS(0, &e, 0, 0); }
                    else addS(2, &c, sym(0, 3), sym(1, r[q]));
                }
            } else Xhit(c0, top, "X1: RB3 face 1 or 2");
        } else Xhit(c0, top, "RB3AFT0 sees no 1-run (impossible)");
        break;
    }
}

/* ---------------- printing ---------------- */
static void prctl(const ctl *c) {
    printf("pc=%s x=%d R:", pcname[c->pc], c->x);
    for (int i = 0; i < c->wn; i++) { int v = c->wl[i]; printf(" %c%d%s", wbit(c, i) ? 'a' : '.', isexact(v) ? v : v, isexact(v) ? "" : "+"); }
    printf(" ~tail(b=%d,Q=%llx) phi=%llx\n", ub[c->tail], (ull)uq[c->tail], (ull)c->phi);
}

/* ---------------- the summary algorithm ---------------- */
/* heads (ctl, sym) */
static int NS;
#define HH (1 << 25)
static int *hhash; static int nh, hcap;   /* control, symbol, discovery parent */
static int hid(int c, int s, int par, int *isnew) {
    ull h = ((ull)c * 0x9E3779B97F4A7C15ULL ^ (ull)s * 0xC2B2AE3D27D4EB4FULL) & (HH - 1);
    while (hhash[h]) { int i = hhash[h] - 1; if (hc[i] == c && hs[i] == s) { *isnew = 0; return i; } h = (h + 1) & (HH - 1); }
    if (nh >= hcap) { hcap = hcap ? hcap * 2 : 1 << 20; hc = realloc(hc, sizeof(int) * hcap); hs = realloc(hs, sizeof(int) * hcap); hpar = realloc(hpar, sizeof(int) * hcap); }
    if (nh > HH / 2) { printf("HEAD OVF\n"); exit(3); }
    hc[nh] = c; hs[nh] = s; hpar[nh] = par; hhash[h] = nh + 1; *isnew = 1; return nh++;
}
/* per head: summaries (set of ctl), flow-to parents, push-waiters (parent head, symbol below) */
typedef struct { int *a; int n, cap; } vec;
static void vpush(vec *v, int x) { if (v->n >= v->cap) { v->cap = v->cap ? v->cap * 2 : 2; v->a = realloc(v->a, sizeof(int) * v->cap); } v->a[v->n++] = x; }
static vec *summ, *flow, *wait;   /* wait stores pairs (parent, below) */
static int vcap;
#define SH (1 << 26)
static ull *shash;   /* set of (head, ctl) summary pairs */
static int sadd(int h, int c) {
    ull key = ((ull)h << 32 | (unsigned)c) + 1; ull x = key * 0x9E3779B97F4A7C15ULL; ull i = x >> 38;
    while (shash[i]) { if (shash[i] == key) return 0; i = (i + 1) & (SH - 1); }
    shash[i] = key; return 1;
}
static int *wl_; static int wln, wlcap;   /* worklist of heads to expand */
static int *sq_; static int sqn, sqcap;   /* worklist of new summaries (head, ctl) */
static void ensure(int h) { if (h >= vcap) { int nc = vcap ? vcap : 1 << 20; while (nc <= h) nc *= 2; summ = realloc(summ, sizeof(vec) * nc); flow = realloc(flow, sizeof(vec) * nc); wait = realloc(wait, sizeof(vec) * nc); memset(summ + vcap, 0, sizeof(vec) * (nc - vcap)); memset(flow + vcap, 0, sizeof(vec) * (nc - vcap)); memset(wait + vcap, 0, sizeof(vec) * (nc - vcap)); vcap = nc; } }
static int newhead(int c, int s, int par) {
    int nw; int h = hid(c, s, par, &nw);
    if (nw) { ensure(h); if (wln >= wlcap) { wlcap = wlcap ? wlcap * 2 : 1 << 20; wl_ = realloc(wl_, sizeof(int) * wlcap); } wl_[wln++] = h; }
    return h;
}
static void addsum(int h, int c) {
    if (!sadd(h, c)) return;
    vpush(&summ[h], c);
    if (sqn + 2 > sqcap) { sqcap = sqcap ? sqcap * 2 : 1 << 20; sq_ = realloc(sq_, sizeof(int) * sqcap); }
    sq_[sqn++] = h; sq_[sqn++] = c;
}
static void report_chain(int h) {
    printf("  discovery chain (newest first; top symbol, control):\n");
    for (int k = 0; k < 60 && h >= 0; k++, h = hpar[h]) {
        int s = hs[h]; printf("   #%d ", h); if (s == 0) printf("blank "); else printf("%c%d ", sbitof(s) ? 'a' : '.', svof(s));
        prctl(&cst[hc[h]]);
    }
}
static void prsym(int s) { if (s == 0) printf(" $"); else printf(" %c%d", sbitof(s) ? 'a' : '.', svof(s)); }

static const char *INIT15 = "0^1 1^4 0^1 1^15 0^1 1^18 0^1 1^1 0^1 1^22 0^1 1^1 0^1 1^1 0^1 1^4 0^1 1^2 0^1 1^1 0^1 1^2 0^1 1^2 0^1 1^3 0^1 1^1 0^1 1^1 0^1 1^3 0^1 1^3 0^1 1^3";
static const char *INIT14 = "0^1 1^40 0^1 1^3 0^1 1^1 0^1 1^13 0^1 1^1 0^1 1^1 0^1 1^1 0^1 1^2 0^1 1^3 0^1 1^2 0^1 1^3 0^1 1^3 0^1 1^3 0^2 1^2 0^2 1^1 0^1 1^3 0^1 1^3 0^1 1^3 0^1 1^3";

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: agEN_pds A|B K T MAXHEADS [initfile|-] [lawfile]\n"); return 1; }
    int Bm = argv[1][0] == 'B'; K = atoi(argv[2]); T = atoi(argv[3]); NC = T + 2; long maxh = atol(argv[4]);
    if (K > KMAX - 4) { printf("K too large\n"); return 1; }
    setvbuf(stdout, 0, _IOLBF, 0);
    build(); buildU();
    if (argc > 6) loadlaw(argv[6]);
    chash = calloc(CH, sizeof(int)); hhash = calloc(HH, sizeof(int)); shash = calloc(SH, sizeof(ull));
    NS = 1 + 2 * NC;
    /* initial configuration: L blank, R = INIT (runs left to right) */
    int ib[512]; long il[512]; int k = 0;
    { const char *p = Bm ? INIT14 : INIT15;
      if (argc > 5 && strcmp(argv[5], "-")) { static char buf[1 << 16]; FILE *f = fopen(argv[5], "r"); size_t n = fread(buf, 1, sizeof(buf) - 1, f); buf[n] = 0; fclose(f); p = buf; }
      while (*p) { while (*p == ' ' || *p == '\n') p++; if (!*p) break; ib[k] = p[0] - '0'; p += 2; il[k] = strtol(p, (char **)&p, 10); k++; } }
    ctl c0; memset(&c0, 0, sizeof(c0)); c0.pc = DISP; c0.tail = 0;
    int nw = k < K ? k : K;
    for (int i = k - 1; i >= nw; i--) { int r = upref(c0.tail, ib[i], cls(il[i])); if (r < 0) { printf("INIT not in the tail grammar at run %d\n", i); return 2; } c0.tail = r; }
    c0.wn = (uint8_t)nw; c0.wfb = (uint8_t)ib[0]; for (int i = 0; i < nw; i++) c0.wl[i] = (uint8_t)cls(il[i]);
    START1 = (1ULL << qF) | (1ULL << qB) | (1ULL << qJ); g_start = START1;
    c0.phi = 0;
    if (!boundP(&c0)) { printf("INIT R not in Lang or 1.Lang\n"); return 2; }
    printf("INIT: "); prctl(&c0);
    newhead(cid(c0), 0, -1);
    long it = 0;
    int wi = 0;   /* heads are expanded in order of discovery */
    for (;;) {
        if (sqn > 0) {   /* propagate a summary: (h, c) */
            int c = sq_[--sqn]; int h = sq_[--sqn];
            for (int i = 0; i < flow[h].n; i++) addsum(flow[h].a[i], c);
            for (int i = 0; i + 1 < wait[h].n; i += 2) {
                int par = wait[h].a[i], below = wait[h].a[i + 1];
                int h2 = newhead(c, below, par);
                vpush(&flow[h2], par);
                for (int s = 0; s < summ[h2].n; s++) addsum(par, summ[h2].a[s]);
            }
            continue;
        }
        if (wi >= wln) break;
        int h = wl_[wi++]; curhead = h;
        if (++it % 20000 == 0) { printf("P heads=%d expanded=%d ctl=%d X=%llu absorbfail=%llu invfail=%llu lawfail=%llu\n", nh, wi, ncst, nX, nabsorbfail, ninvfail, nlawfail); fflush(stdout); }
        if (nh > maxh) { printf("STOP: head cap reached (heads=%d ctl=%d)\n", nh, ncst); break; }
        ctl c = cst[hc[h]]; int s = hs[h];
        if (c.pc == DISP && !(c.wn == 0 && ub[c.tail] == 2)) {
            u64 sv = g_start; g_start = lawset(s); int ok = g_start && boundP(&c); g_start = sv;
            if (!ok) { nlawfail++; if (lawprint < 8) { lawprint++; printf("LAW FAIL at head: top="); if (s) printf("%c%d ", sbitof(s) ? 'a' : '.', svof(s)); else printf("blank "); prctl(&c); if (lawprint <= 3) report_chain(h); } }
        }
        step(&c, s);
        static succ loc[1 << 16]; int n = nsu; memcpy(loc, SU, sizeof(succ) * n);
        for (int i = 0; i < n; i++) {
            succ *u = &loc[i];
            if (u->kind == 0) { if (s == 0) { printf("BUG: pop of blank\n"); exit(5); } addsum(h, u->c); }
            else if (u->kind == 1) { int h2 = newhead(u->c, u->g1, h); vpush(&flow[h2], h); for (int t = 0; t < summ[h2].n; t++) addsum(h, summ[h2].a[t]); }
            else {
                int h2 = newhead(u->c, u->g1, h);
                vpush(&wait[h2], h); vpush(&wait[h2], u->g2);
                for (int t = 0; t < summ[h2].n; t++) {
                    int h3 = newhead(summ[h2].a[t], u->g2, h);
                    vpush(&flow[h3], h);
                    for (int q = 0; q < summ[h3].n; q++) addsum(h, summ[h3].a[q]);
                }
            }
        }
    }
    printf("END heads=%d ctl=%d X=%llu absorbfail=%llu invfail=%llu lawfail=%llu => %s\n", nh, ncst, nX, nabsorbfail, ninvfail, nlawfail,
           (wi >= wln && sqn == 0 && nX == 0 && nabsorbfail == 0 && ninvfail == 0 && nlawfail == 0) ? "CLOSED (no abstract X reachable)" : "NOT CLOSED");
    (void)prsym;
    return 0;
}
