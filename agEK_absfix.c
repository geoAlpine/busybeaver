/* agEK_absfix.c (agent EK, 2026-12-31): an abstract least fixpoint for the 9-rule system M of AGEJ (pure rules, no SKIP,
 * no FRAMERUN), to look for a closed set I with INIT in I and I disjoint from X.
 *
 * Abstraction (final version; AGEK section 5 lists the earlier ones).
 *   - A run length is kept exactly if it is < T, otherwise only its residue mod 3 is kept (class BIG(r), value >= T).
 *   - Each stack (L and R) is a TOP WINDOW of at most KL / KR runs next to the marker (exact, abstract lengths), an
 *     implicit MIDDLE, and an exact BOTTOM WINDOW of KB runs next to the blank (or no middle: the stack is exact).
 *     The middle is "any word all of whose consecutive CTX+1-tuples of runs (pairs for CTX = 1, triples for CTX = 2)
 *     are in the context set A (A_L, A_R)"; it may end where the tuple ending in the bottom window's top run is in A.
 *   - A is computed as a least fixpoint together with the set of reachable windows: whenever runs leave the top window
 *     (or a stack is split), their tuples are added to A.  The BFS is repeated until a whole pass adds nothing to A;
 *     then every state was expanded with the final A and the set of states is closed under the abstract rules.
 *   - Nondeterminism (a run read from the middle, a subtraction from a BIG length) is enumerated by re-executing the rule
 *     code with forced choice sequences (choose()).
 *   - A chain (blocks 1110) that reads blocks out of the middle: after the first such block the block count is
 *     "unknown" (exactly m, or >= m+1: then the blocks pushed onto R are a window of m blocks over a middle that
 *     contains the rest), and a second block read from the middle is pruned (its outcomes are those of the first).
 *   - If X is reached the BFS stops and prints the abstract trace.  [computed] it does for every setting tried; the
 *     program therefore proves nothing; it is kept as the record of the attempt.
 * usage: agEK_absfix A|B T KL KR KB [MAXSTATES [CTX]]   (CTX 1: pairs, 2: triples of runs as the middle's context)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll; typedef unsigned long long ull;

static int T = 7, KL = 10, KR = 10;
#define KOF(s) ((s) == &L ? KL : KR)
#define BIG(r) (100 + (r))
#define ISBIG(c) ((c) >= 100)
#define INFC 1000                     /* the blank, as a 0-run */
#define MAXW 64
typedef struct { int n; int tail; unsigned char b[MAXW]; short c[MAXW]; unsigned char m[MAXW]; int bn; unsigned char bb[MAXW]; short bc[MAXW]; } ast;
/* top window b/c (index n-1 = top; m: read from the middle in this step); tail = the MIDDLE is present; then the exact
 * BOTTOM window bb/bc (index 0 = the run next to the blank, bn runs) lies below the middle.  tail = 0: bn = 0 and the
 * stack is exactly the top window. */
static int KB = 8;   /* index n-1 = top */
static ast L, R;

/* ---------- classes ---------- */
static int cls_of(ll v) { return v < T ? (int)v : BIG((int)(v % 3)); }
static int cadd(int a, int b) {
    if (!ISBIG(a) && !ISBIG(b)) return cls_of(a + b);
    int ra = ISBIG(a) ? a - 100 : a % 3, rb = ISBIG(b) ? b - 100 : b % 3; return BIG((ra + rb) % 3);
}

/* ---------- choices ---------- */
#define MAXCH 256
static int chf[MAXCH], chn[MAXCH], nforced, nch;
static int choose(int nopt) {      /* returns 0..nopt-1 */
    if (nopt <= 0) { fprintf(stderr, "choose 0\n"); exit(9); }
    if (nch >= MAXCH) { fprintf(stderr, "too many choices\n"); exit(9); }
    int v = nch < nforced ? chf[nch] : 0;
    chn[nch] = nopt; chf[nch] = v; nch++;
    return v;
}
static int prune;                  /* the current branch is pruned (covered by another) */
static int xhit; static char xwhy[128];

/* ---------- allowed pairs ---------- */
/* a run is coded as bit*256 + cls(0..255 with BIG at 100..102); pairs in a bitmap over (upper, lower) */
#define RC(b, c) ((b) * 128 + ((c) >= 100 ? 120 + (c) - 100 : (c)))
#define NRC 256
/* the context sets: CTX = 1: pairs (upper, lower); CTX = 2: triples (upper2, upper1, lower), bitmaps over codes */
static int CTX = 2; static int grew;
static unsigned char *AL, *AR;     /* NRC^3 bits each */
static ull tkey(int u2, int u1, int lo) { if (CTX == 1) u2 = 0; return ((ull)u2 * NRC + (ull)u1) * NRC + (ull)lo; }
static int hasA(unsigned char *A, int u2, int u1, int lo) { ull k = tkey(u2, u1, lo); return A[k >> 3] >> (k & 7) & 1; }
static int WATCH; static void watchhit(int u2, int u1, int lo);
static void addA3(unsigned char *A, int u2, int u1, int lo) { ull k = tkey(u2, u1, lo); if (!(A[k >> 3] >> (k & 7) & 1)) { A[k >> 3] |= (unsigned char)(1 << (k & 7)); grew = 1; if (WATCH && A == AR && u1 == WATCH / 1000 && lo == WATCH % 1000) watchhit(u2, u1, lo); } }
/* add all consecutive triples (pairs) of a top-first sequence of run codes */
static void addseq(unsigned char *A, const int *q, int nq) { for (int i = 0; i + 2 < nq; i++) addA3(A, q[i], q[i + 1], q[i + 2]); if (CTX == 1) for (int i = 0; i + 1 < nq; i++) addA3(A, 0, q[i], q[i + 1]); }
static int rc_bit(int x) { return x / 128; }
static int rc_cls(int x) { int c = x % 128; return c >= 120 ? 100 + c - 120 : c; }
#define AA(s) ((s) == &L ? AL : AR)

/* materialize below the top window: a middle run t with (w, t) in A, or END of the middle if (w, bottom top) in A */
static void mat(ast *s) {
    unsigned char *A = AA(s);
    int opts[NRC + 1], no = 0;
    if (s->n < 2) { fprintf(stderr, "mat on a window of < 2 runs\n"); exit(9); }
    int w = RC(s->b[0], s->c[0]), w2 = RC(s->b[1], s->c[1]);
    for (int t = 0; t < NRC; t++) if (hasA(A, w2, w, t)) opts[no++] = t;
    int bt = s->bn ? RC(s->bb[s->bn - 1], s->bc[s->bn - 1]) : -1;
    if (bt >= 0 && hasA(A, w2, w, bt)) opts[no++] = -1;
    if (no == 0) { prune = 1; return; }
    int t = opts[choose(no)];
    if (s->n + s->bn >= MAXW - 1) { fprintf(stderr, "window overflow\n"); exit(9); }
    if (t < 0) {   /* the middle ends: the bottom window joins the top window */
        memmove(s->b + s->bn, s->b, s->n); memmove(s->m + s->bn, s->m, s->n); memmove(s->c + s->bn, s->c, s->n * sizeof(short));
        for (int i = 0; i < s->bn; i++) { s->b[i] = s->bb[i]; s->c[i] = s->bc[i]; s->m[i] = 0; }
        s->n += s->bn; s->bn = 0; s->tail = 0; return;
    }
    memmove(s->b + 1, s->b, s->n); memmove(s->m + 1, s->m, s->n); memmove(s->c + 1, s->c, s->n * sizeof(short)); s->n++;
    s->b[0] = (unsigned char)rc_bit(t); s->c[0] = (short)rc_cls(t); s->m[0] = 1;
}
static void ensure(ast *s, int d) { while (s->tail && s->n < d + 3 && !prune) mat(s); }
static int sbit(ast *s, int d) { ensure(s, d); if (prune) return 0; return d < s->n ? s->b[s->n - 1 - d] : 0; }
static int slen(ast *s, int d) { ensure(s, d); if (prune) return INFC; return d < s->n ? s->c[s->n - 1 - d] : INFC; }
/* pop k cells (k small exact, or -1 = the whole top run) of bit b */
static void spopk(ast *s, int b, int k) {
    ensure(s, 0); if (prune) return;
    if (s->n == 0) { if (b != 0) { prune = 1; } return; }      /* blank supplies zeros */
    int i = s->n - 1;
    if (s->b[i] != b) { fprintf(stderr, "pop mismatch\n"); exit(9); }
    int c = s->c[i];
    if (k < 0) { s->n--; return; }
    if (!ISBIG(c)) {
        if (c < k) { /* pop across runs: only zeros of the blank can follow; for our rules k <= c always when called */
            fprintf(stderr, "pop across runs\n"); exit(9);
        }
        if (c == k) s->n--; else s->c[i] = (short)(c - k);
        return;
    }
    /* BIG(r): value v >= T, v' = v - k >= T - k >= 1 (T > 4 >= k), residue r - k */
    int r = ((c - 100 - k) % 3 + 3) % 3;
    int opts[8], no = 0;
    for (int w = (T - k > 1 ? T - k : 1); w < T; w++) if (w % 3 == r) opts[no++] = w;
    opts[no++] = BIG(r);
    s->c[i] = (short)opts[choose(no)];
}
static void spush(ast *s, int b, int c) {      /* push a run of class c (c may be 0 = nothing) */
    if (c == 0) return;
    ensure(s, 0); if (prune) return;
    if (s->n == 0 && b == 0) return;
    if (s->n && s->b[s->n - 1] == b) { s->c[s->n - 1] = (short)cadd(s->c[s->n - 1], c); return; }
    if (s->n >= MAXW - 1) { fprintf(stderr, "window overflow (push)\n"); exit(9); }
    s->b[s->n] = (unsigned char)b; s->c[s->n] = (short)c; s->m[s->n] = 0; s->n++;
}
/* k - 1 for a class k >= 1 (MAC_I frame) */
static int cminus1(int k) {
    if (!ISBIG(k)) return k - 1;
    int r = ((k - 100 - 1) % 3 + 3) % 3; int opts[4], no = 0;
    for (int w = T - 1; w < T; w++) if (w % 3 == r) opts[no++] = w;
    opts[no++] = BIG(r);
    return opts[choose(no)];
}
static void Xstop(const char *why) { if (!xhit) { xhit = 1; snprintf(xwhy, sizeof xwhy, "%s", why); } }

/* blocks pushed onto R: cnt exact, or cnt < 0 = "at least -cnt, unknown" */
static void pushblocksR(int cnt) {
    if (cnt >= 0) { for (int i = 0; i < cnt; i++) { spush(&R, 0, 1); spush(&R, 1, 3); } return; }
    int m = -cnt;
    if (choose(2) == 0) { for (int i = 0; i < m; i++) { spush(&R, 0, 1); spush(&R, 1, 3); } return; }   /* exactly m */
    /* at least m + 1: one block exactly (this also settles a merge with a 0 top or the blank), then >= m collapsed */
    spush(&R, 0, 1); spush(&R, 1, 3);
    ensure(&R, 0); if (prune) return;
    /* the whole top window goes into the middle (below the unknown blocks); if there is no middle yet, its lowest
     * KB runs become the bottom window */
    int lo0 = 0;
    if (!R.tail) { int nb = R.n < KB ? R.n : KB; R.bn = nb; for (int i = 0; i < nb; i++) { R.bb[i] = R.b[i]; R.bc[i] = R.c[i]; } lo0 = nb; R.tail = 1; }
    int b0 = RC(0, 1), b1 = RC(1, 3);
    /* the sequence (top-first): two pattern blocks, the moved runs, the bottom window (when it was just made); all its
     * consecutive contexts are added (they are actual adjacencies of some concretization; extra true ones are sound) */
    { int q[3 * MAXW + 8], nq = 0; q[nq++] = b1; q[nq++] = b0; q[nq++] = b1; q[nq++] = b0;
      for (int i = R.n - 1; i >= lo0; i--) q[nq++] = RC(R.b[i], R.c[i]);
      if (lo0 > 0) for (int i = R.bn - 1; i >= 0; i--) q[nq++] = RC(R.bb[i], R.bc[i]);
      addseq(AR, q, nq); }
    R.n = 0;
    /* top window: m blocks, the lowest run being the 0^1 of the deepest block of the window */
    for (int i = 0; i < m; i++) { R.b[2 * i] = 0; R.c[2 * i] = 1; R.m[2 * i] = 0; R.b[2 * i + 1] = 1; R.c[2 * i + 1] = 3; R.m[2 * i + 1] = 0; }
    R.n = 2 * m;
}

/* ---------- RA ---------- */
static void doRA(void) {
    if (sbit(&L, 0) == 1) {
        if (slen(&L, 0) == 3 && slen(&L, 1) == 1 && sbit(&L, 2) == 1 && (ensure(&R, 0), R.n == 0 && !R.tail && !prune)) {
            spopk(&L, 1, 3); spopk(&L, 0, 1); spopk(&L, 1, 1);
            spush(&R, 1, 2); spush(&R, 0, 1); spush(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, 3); return;
        }
        Xstop("X2: RA with L ending in 1, not EXT"); return;
    }
    int d = 0, s = 0, tailblocks = 0; (void)d;
    for (;;) {
        if (prune) return;
        if (!(sbit(&L, d) == 0 && slen(&L, d) == 1 && sbit(&L, d + 1) == 1 && slen(&L, d + 1) == 3)) break;
        if (prune) return;
        s++;
        if (L.m[L.n - 1] && L.m[L.n - 2]) { tailblocks++; if (tailblocks >= 2) { prune = 1; return; } }   /* read from the tail */
        spopk(&L, 0, 1); spopk(&L, 1, 3);
    }
    if (prune) return;
    int unk = tailblocks > 0;
    int z = slen(&L, d);
    if (z >= 2) {   /* CUT */
        if (z != INFC) spopk(&L, 0, 2);
        spopk(&R, 0, 2);   /* R top 0-run >= 2 or blank */
        pushblocksR(unk ? -(s + 1) : s + 1); return;
    }
    int e = slen(&L, d + 1);
    if (z == 1 && e >= 4 && e != INFC) {   /* D1EP */
        spopk(&L, 0, 1); spopk(&L, 1, 4); spush(&L, 0, 3);
        spopk(&R, 0, 2);
        pushblocksR(unk ? -(s + 1) : s + 1); return;
    }
    Xstop("X1: RA chain meets a face 1 or 2");
}
/* spopk(&R,0,2) on R's top 0-run (>= 2 or blank) */

/* ---------- RB ---------- */
static void doRB(void) {
    int d = 0, m = 0;
    if (sbit(&L, 0) == 1) { m = slen(&L, 0); d = 1; }
    int f1 = slen(&L, d + 1);
    if (prune) return;
    if (f1 == INFC) { Xstop("X: RB with nothing below 0 0"); return; }
    if (f1 >= 4) {
        if (m) spopk(&L, 1, -1); spopk(&L, 0, 2); spopk(&L, 1, 4); spush(&L, 0, 3);
        spopk(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, cadd(m, 2)); spush(&R, 0, 1); return;
    }
    if (f1 != 3) { Xstop("X1: RB face 1 or 2"); return; }
    /* pop m, 0 0, 111 now; then the blocks */
    if (m) spopk(&L, 1, -1); spopk(&L, 0, 2); spopk(&L, 1, 3);
    int s = 0, tailblocks = 0;
    for (;;) {
        if (prune) return;
        if (!(sbit(&L, 0) == 0 && slen(&L, 0) == 1 && sbit(&L, 1) == 1 && slen(&L, 1) == 3)) break;
        if (prune) return;
        if (L.m[L.n - 1] && L.m[L.n - 2]) { tailblocks++; if (tailblocks >= 2) { prune = 1; return; } }
        s++; spopk(&L, 0, 1); spopk(&L, 1, 3);
    }
    if (prune) return;
    int unk = tailblocks > 0;
    int z = slen(&L, 0);
    if (z >= 2) {   /* RB3SS */
        if (z != INFC) spopk(&L, 0, 2);
        spopk(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, cadd(m, 2)); spush(&R, 0, 2); spush(&R, 1, 3);
        pushblocksR(unk ? -s : s);   /* NOTE: blocks go BELOW the 111 0 0 1^(m+2) 0 part: handled by order below */
        return;
    }
    int ee = slen(&L, 1);
    if (z == 1 && ee >= 4 && ee != INFC) {   /* RB3C4S */
        spopk(&L, 0, 1); spopk(&L, 1, 4); spush(&L, 0, 3);
        spopk(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, cadd(m, 2)); spush(&R, 0, 2); spush(&R, 1, 3);
        pushblocksR(unk ? -s : s);
        return;
    }
    Xstop("X1: RB3 chain meets a face 1 or 2");
}

/* ---------- one event (the case split of AGEJ section 1.2, pure rules) ---------- */
static void event(void) {
    if (sbit(&R, 0) == 0) {
        if (prune) return;
        if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {     /* MAC_I */
            if (prune) return;
            int k = slen(&R, 1);
            spopk(&R, 0, 1); spopk(&R, 1, -1); ensure(&R, 0); if (R.n || R.tail) spopk(&R, 0, 1);
            int f = cminus1(k);
            spush(&L, 1, 3); spush(&L, 0, f);
            return;
        }
        if (prune) return;
        doRA(); return;
    }
    int j, z;
    if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
    if (prune) return;
    if (z == 1) {   /* MAC_II1 */
        if (j) spopk(&L, 1, -1); spopk(&L, 0, 1); spopk(&L, 1, 1);
        spopk(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, cadd(j, 2)); return;
    }
    if (z >= 3) {   /* MAC_II0 (z = INFC: L blank below) */
        if (j) spopk(&L, 1, -1);
        if (z != INFC) spopk(&L, 0, 3);
        spopk(&R, 1, 1);
        spush(&L, 1, 3); spush(&L, 0, cadd(j, 1)); return;
    }
    doRB();
}

/* ---------- states ---------- */
#define SB 2 * (3 + 6 * MAXW)
typedef struct { ull off; int len; int par; int ch; } st;
static unsigned char *POOL; static ull npool, cappool;
static st *S; static int nS, capS;
static int *H; static int HS;
static int ser(unsigned char *o) {
    int p = 0; ast *xs[2] = { &L, &R };
    for (int q = 0; q < 2; q++) { ast *a = xs[q]; o[p++] = (unsigned char)a->n; o[p++] = (unsigned char)a->tail;
        for (int i = 0; i < a->n; i++) { o[p++] = a->b[i]; o[p++] = (unsigned char)(a->c[i] & 255); o[p++] = (unsigned char)(a->c[i] >> 8); }
        o[p++] = (unsigned char)a->bn;
        for (int i = 0; i < a->bn; i++) { o[p++] = a->bb[i]; o[p++] = (unsigned char)(a->bc[i] & 255); o[p++] = (unsigned char)(a->bc[i] >> 8); } }
    return p;
}
static void deser(const unsigned char *o) {
    int p = 0; ast *xs[2] = { &L, &R };
    for (int q = 0; q < 2; q++) { ast *a = xs[q]; a->n = o[p++]; a->tail = o[p++];
        for (int i = 0; i < a->n; i++) { a->b[i] = o[p++]; a->c[i] = (short)(o[p] | o[p + 1] << 8); p += 2; a->m[i] = 0; }
        a->bn = o[p++];
        for (int i = 0; i < a->bn; i++) { a->bb[i] = o[p++]; a->bc[i] = (short)(o[p] | o[p + 1] << 8); p += 2; } }
}
static ull hsh(const unsigned char *k, int len) { ull h = 1469598103934665603ULL; for (int i = 0; i < len; i++) { h ^= k[i]; h *= 1099511628211ULL; } return h; }
static int insert(int par, int ch, int *isnew) {
    unsigned char k[SB]; int len = ser(k);
    ull h = hsh(k, len) % (ull)HS;
    while (H[h] >= 0) { st *x = &S[H[h]]; if (x->len == len && !memcmp(POOL + x->off, k, len)) { *isnew = 0; return H[h]; } h = (h + 1) % HS; }
    if (nS >= capS) { fprintf(stderr, "too many states\n"); exit(8); }
    if (npool + len > cappool) { fprintf(stderr, "pool full\n"); exit(8); }
    st *x = &S[nS]; x->off = npool; memcpy(POOL + npool, k, len); npool += len; x->len = len; x->par = par; x->ch = ch; H[h] = nS; *isnew = 1; return nS++;
}
static void drop(ast *s) {
    unsigned char *A = AA(s);
    int K = KOF(s);
    if (!s->tail && s->n > K + KB) {   /* split: bottom window = lowest KB runs, middle = runs KB .. n-K-1 */
        for (int i = KB - 1; i <= s->n - K - 1; i++) {
            if (CTX == 1) addA3(A, 0, RC(s->b[i + 1], s->c[i + 1]), RC(s->b[i], s->c[i]));
            else addA3(A, RC(s->b[i + 2], s->c[i + 2]), RC(s->b[i + 1], s->c[i + 1]), RC(s->b[i], s->c[i]));
        }
        s->bn = KB; for (int i = 0; i < KB; i++) { s->bb[i] = s->b[i]; s->bc[i] = s->c[i]; }
        int keep = K; memmove(s->b, s->b + s->n - keep, keep); memmove(s->c, s->c + s->n - keep, keep * sizeof(short)); s->n = keep; s->tail = 1;
    }
    while (s->tail && s->n > K) {
        if (CTX == 1) addA3(A, 0, RC(s->b[1], s->c[1]), RC(s->b[0], s->c[0]));
        else addA3(A, RC(s->b[2], s->c[2]), RC(s->b[1], s->c[1]), RC(s->b[0], s->c[0]));
        memmove(s->b, s->b + 1, s->n - 1); memmove(s->c, s->c + 1, (s->n - 1) * sizeof(short)); s->n--;
    }
    for (int i = 0; i < s->n; i++) s->m[i] = 0;
}
static void prstack(ast *a, int isR) {
    char buf[4096]; int p = 0; buf[0] = 0;
    /* print bottom-first for L (top last), top-first for R */
    int tot = 0; unsigned char bb[3 * MAXW]; short cc[3 * MAXW]; int mid[3 * MAXW];
    for (int i = 0; i < a->bn; i++) { bb[tot] = a->bb[i]; cc[tot] = a->bc[i]; mid[tot++] = 0; }
    if (a->tail) { bb[tot] = 9; cc[tot] = 0; mid[tot++] = 1; }
    for (int i = 0; i < a->n; i++) { bb[tot] = a->b[i]; cc[tot] = a->c[i]; mid[tot++] = 0; }
    for (int q = 0; q < tot; q++) {
        int i = isR ? tot - 1 - q : q;
        if (mid[i]) { p += snprintf(buf + p, sizeof buf - p, " ~"); continue; }
        int c = cc[i];
        if (ISBIG(c)) p += snprintf(buf + p, sizeof buf - p, " %c>=%d(%d)", bb[i] ? 'a' : '.', T, c - 100);
        else p += snprintf(buf + p, sizeof buf - p, " %c%d", bb[i] ? 'a' : '.', c);
    }
    printf("%s", buf);
}
static int curstate; static void trace(int i);
static void watchhit(int u2, int u1, int lo) {
    printf("WATCH: R context (%d,%d,%d) first added while expanding state #%d; the current (partial) windows:\n  L: $", u2, u1, lo, curstate);
    prstack(&L, 0); printf(" |"); prstack(&R, 1); printf(" $\n");
    printf("choices so far:"); for (int q = 0; q < nch; q++) printf(" %d/%d", chf[q], chn[q]); printf("\ntrace of the expanded state:\n");
    ast l0 = L, r0 = R; trace(curstate); L = l0; R = r0; WATCH = 0;
}
static void prstate(const st *x) {
    deser(POOL + x->off); printf("  L: $"); prstack(&L, 0); printf(" |"); prstack(&R, 1); printf(" $\n");
}
static const char *INIT15 = "0^1 1^4 0^1 1^15 0^1 1^18 0^1 1^1 0^1 1^22 0^1 1^1 0^1 1^1 0^1 1^4 0^1 1^2 0^1 1^1 0^1 1^2 0^1 1^2 0^1 1^3 0^1 1^1 0^1 1^1 0^1 1^3 0^1 1^3 0^1 1^3";
static const char *INIT14 = "0^1 1^40 0^1 1^3 0^1 1^1 0^1 1^13 0^1 1^1 0^1 1^1 0^1 1^1 0^1 1^2 0^1 1^3 0^1 1^2 0^1 1^3 0^1 1^3 0^1 1^3 0^2 1^2 0^2 1^1 0^1 1^3 0^1 1^3 0^1 1^3 0^1 1^3";
static void setinit(int B) {
    const char *p = B ? INIT14 : INIT15; int bb[256]; ll l_[256]; int k = 0;
    while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; l_[k] = strtoll(p, (char **)&p, 10); k++; }
    L.n = 0; L.tail = 0; R.n = 0; R.tail = 0; L.bn = R.bn = 0;
    for (int i = k - 1; i >= 0; i--) { if (R.n == 0 && bb[i] == 0) continue; R.b[R.n] = (unsigned char)bb[i]; R.c[R.n] = (short)cls_of(l_[i]); R.m[R.n] = 0; R.n++; }
    /* adjacent runs never merge here (they alternate) */
    drop(&R);
}
static void trace(int i) { if (i < 0) return; trace(S[i].par); printf("#%d (choice %d)\n", i, S[i].ch); prstate(&S[i]); }
int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: agEK_absfix A|B T KL KR KB [MAXSTATES [CTX]]\n"); return 1; }
    int B = argv[1][0] == 'B'; T = atoi(argv[2]); KL = atoi(argv[3]); KR = atoi(argv[4]); KB = atoi(argv[5]); capS = argc > 6 ? atoi(argv[6]) : 2000000; CTX = argc > 7 ? atoi(argv[7]) : 2; WATCH = getenv("EKWATCH") ? atoi(getenv("EKWATCH")) : 0;
    AL = calloc((size_t)NRC * NRC * NRC / 8, 1); AR = calloc((size_t)NRC * NRC * NRC / 8, 1);
    if (T < 5 || T > 99 || KL < 6 || KL > 40 || KR < 6 || KR > 40 || KB < 1 || KB > 20) { fprintf(stderr, "need 5 <= T <= 99, 6 <= KL, KR <= 40, 1 <= KB <= 20\n"); return 1; }
    S = malloc(sizeof(st) * (size_t)capS); cappool = (ull)capS * 120; POOL = malloc(cappool); HS = capS * 2 + 1; H = malloc(sizeof(int) * (size_t)HS);
    for (int pass = 1;; pass++) {
        for (int i = 0; i < HS; i++) H[i] = -1; nS = 0; npool = 0; grew = 0;
        setinit(B); int nw; insert(-1, -1, &nw);
        ull nexp = 0;
        for (int i = 0; i < nS; i++) {
            if (i % 200000 == 0 && i) { printf("  pass %d: expanded %d of %d\n", pass, i, nS); fflush(stdout); }
            /* enumerate the choice sequences */
            nforced = 0;
            for (;;) {
                deser(POOL + S[i].off); nch = 0; prune = 0; xhit = 0; curstate = i;
                event();
                nexp++;
                if (xhit && !prune) {
                    printf("ABSTRACT X: %s (pass %d, state #%d, %d states)\n", xwhy, pass, i, nS);
                    printf("choices:"); for (int q = 0; q < nch; q++) printf(" %d/%d", chf[q], chn[q]); printf("\nat the state below (after the choices):\n");
                    printf("  L: $"); prstack(&L, 0); printf(" |"); prstack(&R, 1); printf(" $\n");
                    printf("trace from INIT:\n"); trace(i);
                    return 2;
                }
                if (!prune) { drop(&L); drop(&R); insert(i, nexp > 0 ? (int)(nexp % 1000000) : 0, &nw); }
                /* next choice sequence */
                int q = nch - 1; while (q >= 0 && chf[q] + 1 >= chn[q]) q--;
                if (q < 0) break;
                for (int u = 0; u < q; u++) chf[u] = chf[u];
                chf[q]++; nforced = q + 1;
            }
        }
        ull na = 0, nb = 0; for (ull q = 0; q < (ull)NRC * NRC * NRC / 8; q++) { na += __builtin_popcount(AL[q]); nb += __builtin_popcount(AR[q]); }
        printf("pass %d: %d states, %llu expansions, contexts L %llu, contexts R %llu, grew %d\n", pass, nS, nexp, na, nb, grew); fflush(stdout);
        if (!grew) break;
    }
    printf("CLOSED: no abstract X.  States %d.\n", nS);
    return 0;
}
