/* agDE_gen.c (agent DE, 2026-12-20): copy of agDC_gen.c with these additions (all only PROPOSE; rule_check decides):
 *   ABSORB mode keep   before a GO into a new automatic form, far-end cells of an @ side go back into the context
 *                      (mode bits: 1 left, 2 right, 4 var blocks w^e via a state with a w-loop).  Exact (C(T) = x C(S)) unless the new
 *                      set lies in ABSORBFREE states (left side only: an over-approximation, the L_high digits).
 *   ABSORBOK q..       an absorption is done only if the new set lies in these states (keeps DC's main-level states out).
 *   WIDEN k            in the excursion (left set inside ABSORBOK), a literal run of >= k alternating cells becomes (ab)^v (fresh v, TO v:=count),
 *                      and alternating cells next to such a block join it (TO v:=v+count).
 *   STOPANY L q..      an automatic form whose left set lies in {q..} is a frontier placeholder. */
/* agDC_gen.c (agent DC, 2026-12-20: copy of agCN_gen.c with NV 5 and a 5-deep template-variable search; otherwise unchanged)
 * agCN_gen.c (agent CN, 2026-12-20): proposes a rule_check FORMS certificate from hand-written TEMPLATE forms.
 * It only PROPOSES; rule_check.c decides (it is the only trusted program).  The symbolic semantics (canonical form,
 * steps, APPLY, inclusion) are copied from rule_check.c so that what is proposed is normally accepted.
 *
 *   ./_build/agCN_gen TEMPLATES OUT [MAXAUTO]
 * TEMPLATES:  SPEC <machine>;  "T <name>" + "F <form>" (rule_check form syntax, set blocks allowed);  "INIT ..." copied;
 *             "X <name>" + "F <form>": an excluded form (written as FORM ... EMPTY is NOT possible; X is for debugging only: not emitted).
 * For every template and every automatic form it builds a justification:
 *   - GO: steps (and APPLY of chain rules, generated on the fly when the head meets w^e) until the configuration is
 *     included in a template (TO with a substitution found by search), or the head meets a set block / a block with no rule;
 *     then the configuration becomes an automatic form (A<k>), split by SPLITVAR / SPLITW.
 * Prints unclosed paths (halts, windows read, too many forms) to stderr.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NV 5
static const char VN[NV] = {'n', 'm', 'p', 'q', 's'};
typedef struct { long c[NV], k; } Ex;
typedef struct { char w[33]; int len; Ex e; int sid; } It;
#define MAXW 8
typedef struct { int n, rev, len[MAXW]; char w[MAXW][33]; } WSet;
#define MAXS 256
static WSet wsets[MAXS]; static int nws = 1;
typedef struct { It *v; int n, cap, bnd; } Side;
#define MAXQ 256
typedef struct { int st; Side L, R; int ann[2]; unsigned char set[2][MAXQ]; } Cf;
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static char why[512];

static int isvar(Ex e) { for (int i = 0; i < NV; i++) if (e.c[i]) return 1; return 0; }
static int exeq(Ex a, Ex b) { for (int i = 0; i < NV; i++) if (a.c[i] != b.c[i]) return 0; return a.k == b.k; }
static int iteq(const It *a, const It *b) { return a->sid == b->sid && a->len == b->len && !memcmp(a->w, b->w, a->len) && exeq(a->e, b->e); }
static void push(Side *s, It x) {
    if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 16; s->v = realloc(s->v, sizeof(It) * s->cap); if (!s->v) exit(3); }
    s->v[s->n++] = x;
}
static It lit(int b) { It x; memset(&x, 0, sizeof x); x.w[0] = '0' + b; x.len = 1; x.e.k = 1; return x; }
static void sfree(Side *s) { free(s->v); s->v = 0; s->n = s->cap = 0; }
static Side scopy(const Side *s) { Side t = {0}; t.bnd = s->bnd; for (int i = 0; i < s->n; i++) push(&t, s->v[i]); return t; }
static Cf ccopy(const Cf *c) { Cf d; memcpy(d.ann, c->ann, sizeof d.ann); memcpy(d.set, c->set, sizeof d.set); d.st = c->st; d.L = scopy(&c->L); d.R = scopy(&c->R); return d; }
static void cfree(Cf *c) { sfree(&c->L); sfree(&c->R); }

static void canon2(Side *s, int full) {   /* copied from rule_check.c */
    Side t = {0}; t.bnd = s->bnd;
    for (int i = 0; i < s->n; i++) {
        It x = s->v[i]; long reps = x.e.k;
        if (x.sid) { if (isvar(x.e) || x.e.k) push(&t, x); continue; }
        if (isvar(x.e)) {
            int p = 1; while (p < x.len && (x.len % p || memcmp(x.w, x.w + p, x.len - p))) p++;
            int f = x.len / p; It b = x; b.len = p; b.w[p] = 0;
            for (int v = 0; v < NV; v++) b.e.c[v] *= f;
            b.e.k = 0; push(&t, b); reps = x.e.k * f; x = b;
        }
        for (long r = 0; r < reps; r++) for (int j = 0; j < x.len; j++) push(&t, lit(x.w[j] - '0'));
    }
    for (int changed = full; changed;) {
        changed = 0;
        for (int i = 1; i < t.n; i++) {
            It *a = &t.v[i - 1], *b = &t.v[i];
            if (a->sid || b->sid) {
                if (a->sid == b->sid) { for (int v = 0; v < NV; v++) a->e.c[v] += b->e.c[v]; a->e.k += b->e.k;
                    memmove(b, b + 1, sizeof(It) * (t.n - i - 1)); t.n--; changed = 1; i--; }
            } else if (isvar(b->e) && !isvar(a->e) && a->w[0] == b->w[b->len - 1]) {
                It nb = *b; nb.w[0] = a->w[0]; memcpy(nb.w + 1, b->w, b->len - 1);
                It na = *a; *a = nb; *b = na; changed = 1;
            } else if (isvar(a->e) && isvar(b->e) && a->len == b->len && !memcmp(a->w, b->w, a->len)) {
                for (int v = 0; v < NV; v++) a->e.c[v] += b->e.c[v];
                memmove(b, b + 1, sizeof(It) * (t.n - i - 1)); t.n--; changed = 1; i--;
            }
        }
    }
    if (full && t.bnd) {
        int z = 0;
        while (z < t.n) { It *x = &t.v[z]; int allz = !x->sid; for (int j = 0; j < x->len; j++) if (x->w[j] != '0') allz = 0; if (!allz) break; z++; }
        memmove(t.v, t.v + z, sizeof(It) * (t.n - z)); t.n -= z;
    }
    sfree(s); *s = t;
}
static void canon(Side *s) { canon2(s, 1); }
static void ccanon(Cf *c) { canon(&c->L); canon(&c->R); }

static int pop(Side *s, int *bit) {
    for (;;) {
        if (s->n == 0) { if (s->bnd) { *bit = 0; return 0; } return -2; }
        It *x = &s->v[s->n - 1];
        if (isvar(x->e) || x->sid) return -1;
        if (x->len == 1 && x->e.k == 1) { *bit = x->w[0] - '0'; s->n--; return 0; }
        It y = *x; s->n--;
        for (long r = 0; r < y.e.k; r++) for (int j = 0; j < y.len; j++) push(s, lit(y.w[j] - '0'));
    }
}
/* one step: 0 ok, 1 halts, -1 R block, -2 R window, -3 L block, -4 L window */
static int step1(Cf *c) {
    Cf d = ccopy(c); int b, z, r = pop(&d.R, &b);
    if (r == -1) { cfree(&d); return -1; }
    if (r == -2) { cfree(&d); return -2; }
    if (HL[d.st][b]) { cfree(&d); return 1; }
    int wv = W[d.st][b];
    if (MV[d.st][b] > 0) push(&d.L, lit(wv));
    else {
        push(&d.R, lit(wv));
        r = pop(&d.L, &z);
        if (r == -1) { cfree(&d); return -3; }
        if (r == -2) { cfree(&d); return -4; }
        push(&d.R, lit(z));
    }
    d.st = NX[d.st][b];
    cfree(c); *c = d; return 0;
}

/* ---- parsing (copied) ---- */
static int pexpr(const char *s, Ex *e) {
    memset(e, 0, sizeof *e);
    if (!*s) return 0;
    while (*s) {
        long a = 1; int dig = 0;
        if (*s >= '0' && *s <= '9') { a = strtol(s, (char **)&s, 10); dig = 1; }
        int v = -1; for (int i = 0; i < NV; i++) if (*s == VN[i]) v = i;
        if (v >= 0) { e->c[v] += a; s++; } else if (dig) e->k += a; else return 0;
        if (*s == '+') s++; else if (*s) return 0;
    }
    return 1;
}
static int wcmp(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
static int psetblock(const char *t, It *x, int rev) {
    memset(x, 0, sizeof *x);
    const char *c = strchr(t, ')'); if (t[0] != '(' || !c || c[1] != '^') return 0;
    char tw[MAXW][33]; int n = 0, L = 0;
    for (const char *p = t + 1; p <= c; p++) {
        if (*p == '|' || *p == ')') { if (L < 1 || n == MAXW) return 0; tw[n][L] = 0; n++; L = 0; continue; }
        if ((*p != '0' && *p != '1') || L == 32) return 0;
        tw[n][L++] = *p;
    }
    qsort(tw, n, sizeof tw[0], wcmp);
    WSet Ws; memset(&Ws, 0, sizeof Ws); Ws.n = n; Ws.rev = rev;
    for (int i = 0; i < n; i++) { int l = strlen(tw[i]); Ws.len[i] = l; for (int j = 0; j < l; j++) Ws.w[i][j] = tw[i][rev ? l - 1 - j : j]; }
    int id = 0; for (int i = 1; i < nws; i++) if (!memcmp(&wsets[i], &Ws, sizeof Ws)) id = i;
    if (!id) { wsets[nws] = Ws; id = nws++; }
    x->sid = id; x->len = 0;
    return pexpr(c + 2, &x->e);
}
static int ptok(const char *t, It *x) {
    memset(x, 0, sizeof *x);
    const char *h = strchr(t, '^'); int L = h ? (int)(h - t) : (int)strlen(t);
    if (L < 1 || L > 32) return 0;
    for (int i = 0; i < L; i++) { if (t[i] != '0' && t[i] != '1') return 0; x->w[i] = t[i]; }
    x->len = L;
    if (h) return pexpr(h + 1, &x->e);
    x->e.k = 1; return 1;
}
static int nq, qacc[MAXQ], qd[MAXQ][2], qacc2[MAXQ];
static int pqset(const char *s, unsigned char *S) {
    memset(S, 0, MAXQ); if (!nq) return 0;
    while (*s) { char *e; long q = strtol(s, &e, 10); if (e == s || q < 0 || q >= nq) return 0; S[q] = 1; s = e; if (*s == ',') s++; else if (*s) return 0; }
    return 1;
}
static int pform(char *s, Cf *c) {
    memset(c, 0, sizeof *c);
    char *tok[4096]; int nt = 0; for (char *p = strtok(s, " \t\r\n"); p; p = strtok(0, " \t\r\n")) tok[nt++] = p;
    if (nt < 2) return 0;
    c->st = tok[0][0] - 'A';
    int bar = -1; for (int i = 1; i < nt; i++) if (!strcmp(tok[i], "|")) bar = i;
    if (bar < 0) return 0;
    int i0 = 1; if (i0 < bar && !strcmp(tok[i0], "$")) { c->L.bnd = 1; i0++; }
    else if (i0 < bar && tok[i0][0] == '@') { if (!pqset(tok[i0] + 1, c->set[0])) return 0; c->ann[0] = 1; i0++; }
    for (int i = i0; i < bar; i++) { It x;
        if (tok[i][0] == '(') { if (!psetblock(tok[i], &x, 0)) return 0; } else if (!ptok(tok[i], &x)) return 0;
        push(&c->L, x); }
    int i1 = nt; if (i1 - 1 > bar && !strcmp(tok[i1 - 1], "$")) { c->R.bnd = 1; i1--; }
    else if (i1 - 1 > bar && tok[i1 - 1][0] == '@') { if (!pqset(tok[i1 - 1] + 1, c->set[1])) return 0; c->ann[1] = 1; i1--; }
    for (int i = i1 - 1; i > bar; i--) {
        It x;
        if (tok[i][0] == '(') { if (!psetblock(tok[i], &x, 1)) return 0; push(&c->R, x); continue; }
        if (!ptok(tok[i], &x)) return 0;
        for (int a = 0, b = x.len - 1; a < b; a++, b--) { char q = x.w[a]; x.w[a] = x.w[b]; x.w[b] = q; }
        push(&c->R, x);
    }
    return 1;
}
static void subst_side(const Side *s, const Ex S[NV], Side *o) {
    *o = (Side){0}; o->bnd = s->bnd;
    for (int i = 0; i < s->n; i++) {
        It x = s->v[i]; Ex e = {{0}, x.e.k};
        for (int v = 0; v < NV; v++) { for (int u = 0; u < NV; u++) e.c[u] += x.e.c[v] * S[v].c[u]; e.k += x.e.c[v] * S[v].k; }
        x.e = e; push(o, x);
    }
    canon(o);
}
static void subst(const Cf *c, const Ex S[NV], Cf *o) { memcpy(o->ann, c->ann, sizeof o->ann); memcpy(o->set, c->set, sizeof o->set); o->st = c->st; subst_side(&c->L, S, &o->L); subst_side(&c->R, S, &o->R); }
static void ident(Ex S[NV]) { memset(S, 0, sizeof(Ex) * NV); for (int v = 0; v < NV; v++) S[v].c[v] = 1; }
static int sideeq(const Side *a, const Side *b) {
    if (a->n != b->n) return 0;
    for (int i = 0; i < a->n; i++) if (!iteq(&a->v[i], &b->v[i])) return 0;
    return 1;
}
static int formeq(Cf *a, Cf *b) {
    ccanon(a); ccanon(b);
    for (int k = 0; k < 2; k++) { if (a->ann[k] != b->ann[k]) return 0; if (a->ann[k] && memcmp(a->set[k], b->set[k], MAXQ)) return 0; }
    return a->st == b->st && a->L.bnd == b->L.bnd && a->R.bnd == b->R.bnd && sideeq(&a->L, &b->L) && sideeq(&a->R, &b->R);
}
static int apply_side(Side *cs, const Side *ps, const Side *qs) {
    if (ps->bnd) {
        if (!cs->bnd) return 0;
        canon(cs); if (!sideeq(cs, ps)) return 0;
        cs->n = 0; for (int i = 0; i < qs->n; i++) push(cs, qs->v[i]);
        return 1;
    }
    for (int pass = 0; pass < 2; pass++) {
        Side raw = {0}; raw.bnd = cs->bnd;
        if (cs->bnd) for (int i = 0; i < ps->n + 64; i++) push(&raw, lit(0));
        for (int i = 0; i < cs->n; i++) push(&raw, cs->v[i]);
        canon2(&raw, pass);
        int lo = raw.n - ps->n - 64; if (lo < 0) lo = 0;
        for (int j = raw.n; j >= lo; j--) {
            Side rest = {0}; for (int i = j; i < raw.n; i++) push(&rest, raw.v[i]);
            canon(&rest); int ok = sideeq(&rest, ps); sfree(&rest);
            if (ok) { raw.n = j; for (int i = 0; i < qs->n; i++) push(&raw, qs->v[i]); sfree(cs); *cs = raw; return 1; }
        }
        sfree(&raw);
    }
    return 0;
}
static int subm(const Side *r, int i, const Side *g, int j);
static int subblk(const Side *r, int i, const Side *g, int j, long cnt, int had, Ex Er) {
    const It *G = &g->v[j]; const WSet *Ws = &wsets[G->sid];
    if (had) { Ex t = Er; t.k += cnt; if (exeq(t, G->e) && subm(r, i, g, j + 1)) return 1; }
    else if (!isvar(G->e) && G->e.k == cnt && subm(r, i, g, j + 1)) return 1;
    if (cnt > G->e.k) return 0;
    if (!had && i < r->n && r->v[i].sid == G->sid && subblk(r, i + 1, g, j, cnt, 1, r->v[i].e)) return 1;
    for (int k = 0; k < Ws->n; k++) {
        int L = Ws->len[k], ok = i + L <= r->n;
        for (int q = 0; q < L && ok; q++) { const It *c = &r->v[i + q]; if (c->sid || isvar(c->e) || c->len != 1 || c->e.k != 1 || c->w[0] != Ws->w[k][q]) ok = 0; }
        if (ok && subblk(r, i + L, g, j, cnt + 1, had, Er)) return 1;
    }
    return 0;
}
static int subm(const Side *r, int i, const Side *g, int j) {
    if (j == g->n) return i == r->n;
    if (g->v[j].sid) return subblk(r, i, g, j, 0, 0, (Ex){{0}, 0});
    return i < r->n && iteq(&r->v[i], &g->v[j]) && subm(r, i + 1, g, j + 1);
}
static int sidesub(const Side *r, const Side *g) { return subm(r, 0, g, 0); }
/* ---- DFA contexts (copied from rule_check.c) ---- */
static void zsat(void) { for (int q = 0; q < nq; q++) { int r = q; qacc2[q] = 0; for (int k = 0; k <= nq; k++) { if (qacc[r]) { qacc2[q] = 1; break; } r = qd[r][0]; } } }
static int incl(int s0, const unsigned char *B0) {
    typedef struct { int a; unsigned char b[MAXQ]; } Nd;
    int cap = 4096, n = 0, h = 0; Nd *v = malloc(sizeof(Nd) * cap); if (!v) exit(3);
    v[n].a = s0; memcpy(v[n].b, B0, nq); n++;
    while (h < n) {
        Nd cu = v[h++];
        int any = 0; for (int q = 0; q < nq; q++) if (cu.b[q] && qacc2[q]) any = 1;
        if (qacc2[cu.a] && !any) { free(v); return 0; }
        for (int x = 0; x < 2; x++) {
            Nd nx; memset(&nx, 0, sizeof nx); nx.a = qd[cu.a][x];
            for (int q = 0; q < nq; q++) if (cu.b[q]) nx.b[qd[q][x]] = 1;
            int seen = 0; for (int i = 0; i < n && !seen; i++) if (v[i].a == nx.a && !memcmp(v[i].b, nx.b, nq)) seen = 1;
            if (seen) continue;
            if (n == 20000) { free(v); return 0; }
            if (n == cap) { cap *= 2; v = realloc(v, sizeof(Nd) * cap); if (!v) exit(3); }
            v[n++] = nx;
        }
    }
    free(v); return 1;
}
typedef struct { unsigned char *v; int n, cap; } FnSet;
static int fnadd(FnSet *S, const unsigned char *f) {
    for (int i = 0; i < S->n; i++) if (!memcmp(S->v + (size_t)i * nq, f, nq)) return 0;
    if (S->n == S->cap) { S->cap = S->cap ? 2 * S->cap : 16; S->v = realloc(S->v, (size_t)S->cap * nq); if (!S->v) exit(3); }
    memcpy(S->v + (size_t)S->n * nq, f, nq); S->n++; return 1;
}
static long gcdl(long a, long b) { while (b) { long t = a % b; a = b; b = t; } return a; }
static void itemfns(const It *x, FnSet *out) {
    unsigned char g[MAXQ], h[MAXQ], t[MAXQ];
    for (int q = 0; q < nq; q++) { int s2 = q; for (int i = x->len - 1; i >= 0; i--) s2 = qd[s2][x->w[i] - '0']; g[q] = s2; }
    long G = 0; for (int v = 0; v < NV; v++) G = gcdl(G, x->e.c[v]);
    for (int q = 0; q < nq; q++) h[q] = q;
    for (long r = 0; r < x->e.k; r++) { for (int q = 0; q < nq; q++) t[q] = g[h[q]]; memcpy(h, t, nq); }
    out->n = 0;
    if (!G) { fnadd(out, h); return; }
    unsigned char gG[MAXQ]; for (int q = 0; q < nq; q++) gG[q] = q;
    for (long r = 0; r < G; r++) { for (int q = 0; q < nq; q++) t[q] = g[gG[q]]; memcpy(gG, t, nq); }
    while (fnadd(out, h)) { for (int q = 0; q < nq; q++) t[q] = gG[h[q]]; memcpy(h, t, nq); }
}
static int ctxok(const Side *X, int j, int kind, const unsigned char *fset, const unsigned char *gset) {
    FnSet T = {0}, U = {0}, I = {0}; unsigned char id[MAXQ], f[MAXQ];
    for (int q = 0; q < nq; q++) id[q] = q;
    fnadd(&T, id);
    for (int i = j - 1; i >= 0; i--) {
        if (X->v[i].sid) { free(T.v); free(U.v); free(I.v); return 0; }
        itemfns(&X->v[i], &I); U.n = 0;
        for (int a = 0; a < T.n; a++) for (int b = 0; b < I.n; b++) {
            for (int q = 0; q < nq; q++) f[q] = I.v[(size_t)b * nq + T.v[(size_t)a * nq + q]];
            fnadd(&U, f);
            if (U.n > 100000) { free(T.v); free(U.v); free(I.v); return 0; }
        }
        FnSet sw = T; T = U; U = sw;
    }
    int ok = 1;
    for (int a = 0; a < T.n && ok; a++) {
        const unsigned char *t = T.v + (size_t)a * nq;
        if (kind == 1) { int any = 0; for (int g = 0; g < nq; g++) if (gset[g] && qacc2[t[g]]) any = 1; ok = any; }
        else {
            unsigned char img[MAXQ]; memset(img, 0, sizeof img); for (int g = 0; g < nq; g++) if (gset[g]) img[t[g]] = 1;
            for (int q = 0; q < nq && ok; q++) if (fset[q] && !img[q] && !incl(q, img)) ok = 0;
        }
    }
    free(T.v); free(U.v); free(I.v);
    return ok;
}
static int gside(const Side *cs0, const Side *gs, int gann, const unsigned char *gset, int fkind, const unsigned char *fset) {
    if (gs->bnd) {
        Side c = scopy(cs0); int ok = cs0->bnd; if (ok) { canon(&c); ok = sidesub(&c, gs); }
        sfree(&c); return ok;
    }
    if (gann && fkind == 0) return 0;
    for (int pass = 0; pass < 2; pass++) {
        Side raw = {0}; raw.bnd = cs0->bnd;
        if (cs0->bnd) for (int i = 0; i < gs->n + 64; i++) push(&raw, lit(0));
        for (int i = 0; i < cs0->n; i++) push(&raw, cs0->v[i]);
        canon2(&raw, pass);
        int lo = raw.n - gs->n - 64; if (lo < 0) lo = 0;
        for (int j = raw.n; j >= lo; j--) {
            Side rest = {0}; for (int i = j; i < raw.n; i++) push(&rest, raw.v[i]);
            canon(&rest); int ok = sidesub(&rest, gs); sfree(&rest);
            if (ok && (!gann || ctxok(&raw, j, fkind, fset, gset))) { sfree(&raw); return 1; }
        }
        sfree(&raw);
    }
    return 0;
}
static int fkindof(const Cf *F, int side) { const Side *s = side ? &F->R : &F->L; return s->bnd ? 1 : F->ann[side] ? 2 : 0; }
/* c (reached from a member of form F) in G instantiated as Gi */
static int member(const Cf *c, const Cf *Gi, const Cf *F) {
    if (c->st != Gi->st) return 0;
    for (int side = 0; side < 2; side++) {
        const Side *cs = side ? &c->R : &c->L, *gs = side ? &Gi->R : &Gi->L;
        if (!gside(cs, gs, Gi->ann[side], Gi->set[side], fkindof(F, side), F->set[side])) return 0;
    }
    return 1;
}
/* ---- printing ---- */
static void pexs(char *o, Ex e) {
    int any = 0; o[0] = 0;
    for (int v = 0; v < NV; v++) if (e.c[v]) { o += sprintf(o, "%s", any ? "+" : ""); if (e.c[v] != 1) o += sprintf(o, "%ld", e.c[v]); o += sprintf(o, "%c", VN[v]); any = 1; }
    if (e.k || !any) sprintf(o, "%s%ld", any ? "+" : "", e.k);
}
static void ptoks(FILE *f, const Side *s, int rev) {   /* rev: R side */
    char cells[40]; int nc = 0;
#define FLUSH() do { if (nc) { cells[nc] = 0; fprintf(f, " %s", cells); nc = 0; } } while (0)
    for (int j = 0; j < s->n; j++) {
        const It *x = &s->v[rev ? s->n - 1 - j : j];
        if (!x->sid && !isvar(x->e)) {
            for (long r = 0; r < x->e.k; r++) for (int i = 0; i < x->len; i++) { cells[nc++] = x->w[rev ? x->len - 1 - i : i]; if (nc == 32) FLUSH(); }
            continue;
        }
        FLUSH();
        char ex[128]; pexs(ex, x->e);
        if (x->sid) { const WSet *Ws = &wsets[x->sid]; fprintf(f, " (");
            for (int k = 0; k < Ws->n; k++) { if (k) fputc('|', f); for (int i = 0; i < Ws->len[k]; i++) fputc(Ws->w[k][Ws->rev ? Ws->len[k] - 1 - i : i], f); }
            fprintf(f, ")^%s", ex); }
        else { fputc(' ', f); for (int i = 0; i < x->len; i++) fputc(x->w[rev ? x->len - 1 - i : i], f); fprintf(f, "^%s", ex); }
    }
    FLUSH();
}
static void pset(FILE *f, const unsigned char *S) { int first = 1; fprintf(f, " @"); for (int q = 0; q < nq; q++) if (S[q]) { fprintf(f, first ? "%d" : ",%d", q); first = 0; } }
static void pcf(FILE *f, const Cf *c) {
    fprintf(f, "%c%s", 'A' + c->st, c->L.bnd ? " $" : ""); if (c->ann[0]) pset(f, c->set[0]); ptoks(f, &c->L, 0); fprintf(f, " |"); ptoks(f, &c->R, 1);
    fprintf(f, "%s", c->R.bnd ? " $" : ""); if (c->ann[1]) pset(f, c->set[1]);
}

/* ---- rules ---- */
typedef struct { char name[32]; Cf P, Q; int dir; char text[4096]; } Rule;
static Rule rules[512]; static int nrules;
static int applyrule(Cf *c, const Rule *r, const Ex S[NV]) {
    Cf P, Q; subst(&r->P, S, &P); subst(&r->Q, S, &Q);
    if (c->st != P.st) return 0;
    Cf d = ccopy(c);
    if (!apply_side(&d.L, &P.L, &Q.L) || !apply_side(&d.R, &P.R, &Q.R)) { cfree(&d); return 0; }
    d.st = Q.st; cfree(c); *c = d; return 1;
}
/* concrete simulation for chain-rule detection.  dir +1: the head is on the block w (R side); behind = L cells (far..near).
   dir -1: the head reads cB[0] with a left move and L ends with the block w.  Returns steps (>0) and fills w2, or 0. */
static int detect(int st, const char *w, int wl, const char *cb, int cl, int dir, char *w2, int *needmore) {
    char tape[512]; int lo = 200, p, hi; int q = st; *needmore = 0;
    memset(tape, 2, sizeof tape);   /* 2 = wall */
    if (dir > 0) {
        for (int i = 0; i < cl; i++) tape[lo + i] = cb[i] - '0';
        p = lo + cl; for (int i = 0; i < wl; i++) tape[p + i] = w[i] - '0'; hi = p + wl;   /* tape[hi] wall */
        for (int s = 1; s < 5000; s++) {
            if (tape[p] == 2) { if (p != hi) { *needmore = (p < lo); return 0; }
                if (q != st) return 0;
                /* L = lo..p-1 must be w2 cB with |w2| = wl ... the cells lo..lo+wl-1 are w2, lo+wl.. = cB */
                for (int i = 0; i < cl; i++) if (tape[lo + wl + i] != cb[i] - '0') return 0;
                for (int i = 0; i < wl; i++) w2[i] = '0' + tape[lo + i];
                w2[wl] = 0; return s - 1; }
            int b = tape[p]; if (HL[q][b]) return 0;
            tape[p] = W[q][b]; p += MV[q][b]; q = NX[q][b];
            if (p < lo) { *needmore = 1; return 0; }
        }
        return 0;
    } else {
        /* tape: [wall] w cB [wall]; head on cB[0] */
        for (int i = 0; i < wl; i++) tape[lo + i] = w[i] - '0';
        p = lo + wl; for (int i = 0; i < cl; i++) tape[p + i] = cb[i] - '0'; hi = p + cl;
        int p0 = p;
        for (int s = 1; s < 5000; s++) {
            if (tape[p] == 2) { *needmore = (p >= hi); return 0; }
            int b = tape[p];
            if (p == lo && MV[q][b] < 0) {   /* would move onto the left wall: check */
                if (q != st || s == 1) return 0;
                for (int i = 0; i < cl; i++) if (tape[lo + i] != cb[i] - '0') return 0;
                for (int i = 0; i < wl; i++) w2[i] = '0' + tape[lo + cl + i];
                w2[wl] = 0; (void)p0; return s - 1; }
            if (HL[q][b]) return 0;
            tape[p] = W[q][b]; p += MV[q][b]; q = NX[q][b];
            if (p >= hi) { *needmore = 1; return 0; }
        }
        return 0;
    }
}
/* find or make a chain rule for configuration c blocked by a var block on side (dir +1: R block, -1: L block) */
static int findrule(const Cf *c, int dir, Ex *eout) {
    const Side *bs = dir > 0 ? &c->R : &c->L, *hs = dir > 0 ? &c->L : &c->R;
    const It *B = &bs->v[bs->n - 1];
    if (B->sid || !isvar(B->e)) return -1;
    char w[40]; int wl = B->len;
    for (int i = 0; i < wl; i++) w[i] = dir > 0 ? B->w[wl - 1 - i] : B->w[i];   /* tape order */
    w[wl] = 0; *eout = B->e;
    char avail[64]; int na = 0;   /* behind cells nearest first */
    for (int j = hs->n - 1; j >= 0 && na < 40; j--) {
        const It *x = &hs->v[j]; if (x->sid || isvar(x->e)) break;
        for (long r = 0; r < x->e.k && na < 40; r++) for (int i = x->len - 1; i >= 0 && na < 40; i--) avail[na++] = x->w[i];
    }
    if (hs->bnd) { int j; for (j = 0; j < hs->n; j++) { const It *x = &hs->v[j]; if (x->sid || isvar(x->e)) break; } if (j == hs->n) while (na < 40) avail[na++] = '0'; }
    /* for dir +1 (behind = L): avail[i] nearest first; tape order cB = reversed prefix.  for dir -1 (behind = R): R stored reversed,
       its items' words are reversed too, so avail is already tape order from the head outward */
    for (int cl = 0; cl <= na && cl <= 24; cl++) {
        char cb[64];
        if (dir > 0) for (int i = 0; i < cl; i++) cb[i] = avail[cl - 1 - i]; else for (int i = 0; i < cl; i++) cb[i] = avail[i];
        cb[cl] = 0;
        char w2[40]; int more; int k = detect(c->st, w, wl, cb, cl, dir, w2, &more);
        if (!k) { if (more) continue; return -1; }
        /* existing rule? */
        char P[256], Q[256];
        if (dir > 0) { snprintf(P, sizeof P, "%c %s | %s^n", 'A' + c->st, cl ? cb : "", w); snprintf(Q, sizeof Q, "%c %s^n %s |", 'A' + c->st, w2, cb); }
        else { snprintf(P, sizeof P, "%c %s^n | %s", 'A' + c->st, w, cb); snprintf(Q, sizeof Q, "%c | %s %s^n", 'A' + c->st, cb, w2); }
        for (int i = 0; i < nrules; i++) { char t[600]; snprintf(t, sizeof t, "P %s\nQ %s\n", P, Q); if (strstr(rules[i].text, t)) return i; }
        Rule *r = &rules[nrules]; snprintf(r->name, sizeof r->name, "C%d", nrules); r->dir = dir;
        snprintf(r->text, sizeof r->text, "RULE %s INDUCTION n\nP %s\nQ %s\nBASE\nINDSTEP\nSTEP %d\nAPPLY %s\nEND\n", r->name, P, Q, k, r->name);
        char b1[256], b2[256]; strcpy(b1, P); strcpy(b2, Q);
        if (!pform(b1, &r->P) || !pform(b2, &r->Q)) { fprintf(stderr, "rule parse\n"); exit(2); }
        ccanon(&r->P); ccanon(&r->Q);
        return nrules++;
    }
    return -1;
}

/* ---- forms ---- */
#define MAXF 8192
typedef struct { char name[64]; Cf F; int tmpl; char *just; int done, reach; char *key; } Form;
static Form forms[MAXF]; static int nforms, ntmpl, nauto, maxauto = 400, nfail;
static char *jbuf; static size_t jlen, jcap;
static void jcat(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void jcat(const char *fmt, ...) {
    char t[1 << 16]; va_list ap; va_start(ap, fmt); int l = vsnprintf(t, sizeof t, fmt, ap); va_end(ap);
    if (jlen + l + 1 > jcap) { jcap = (jlen + l + 1) * 2; jbuf = realloc(jbuf, jcap); }
    memcpy(jbuf + jlen, t, l + 1); jlen += l;
}
static int usedvars(const Cf *c) {
    int m = 0; const Side *s[2] = {&c->L, &c->R};
    for (int k = 0; k < 2; k++) for (int i = 0; i < s[k]->n; i++) for (int v = 0; v < NV; v++) if (s[k]->v[i].e.c[v]) m |= 1 << v;
    return m;
}
/* candidate expressions for a template variable */
static int cands(const Cf *c, Ex *out) {
    int n = 0; const Side *s[2] = {&c->L, &c->R};
    for (long k = 0; k <= 4; k++) { Ex e = {{0}, k}; out[n++] = e; }
    for (int q = 0; q < 2; q++) for (int i = 0; i < s[q]->n; i++) {
        Ex e = s[q]->v[i].e; if (!isvar(e)) continue;
        for (int d = -2; d <= 8; d++) {
            Ex f = e; f.k += d; if (f.k < 0) continue;
            int dup = 0; for (int j = 0; j < n; j++) if (exeq(out[j], f)) dup = 1;
            if (!dup && n < 120) out[n++] = f;
        }
    }
    return n;
}
static const Cf *curF;
/* candidates for template variable v: exponents (+-) of blocks of the same set / word in c, and small constants */
static int cands2(const Cf *c, const Cf *G, int v, Ex *out) {
    int n = 0; const Side *gs[2] = {&G->L, &G->R}, *cs[2] = {&c->L, &c->R};
    for (long k = 0; k <= 8; k++) { Ex e = {{0}, k}; out[n++] = e; }
    for (int a = 0; a < 2; a++) for (int i = 0; i < gs[a]->n; i++) {
        const It *g = &gs[a]->v[i]; if (!g->e.c[v]) continue;
        for (int b = 0; b < 2; b++) for (int j = 0; j < cs[b]->n; j++) {
            const It *x = &cs[b]->v[j]; if (!isvar(x->e)) continue;
            if (g->sid ? x->sid != g->sid : (x->sid || x->len != g->len || memcmp(x->w, g->w, g->len))) {
                /* var blocks may be rotated by the canonical form: same length is enough */
                if (g->sid || x->sid || (x->len % g->len && g->len % x->len)) continue;
            }
            for (int d = -2; d <= 8; d++) {
                Ex f = x->e; f.k += d; if (f.k < 0) continue;
                int dup = 0; for (int q = 0; q < n; q++) if (exeq(out[q], f)) dup = 1;
                if (!dup && n < 120) out[n++] = f;
                /* (agent DC) the template block may have exponent a*v + b with a > 1 (or be a power of the same root): try v := (f - b) / a,
                   with f scaled by the word-length ratio */
                long a = g->e.c[v], lr = g->len && x->len ? x->len : 1, lg = g->len ? g->len : 1;
                if (a >= 1 && (lr != lg || a > 1)) {
                    Ex h = f; int ok = 1; for (int u = 0; u < NV; u++) h.c[u] *= lr; h.k *= lr;
                    for (int u = 0; u < NV; u++) { if (h.c[u] % lg) ok = 0; h.c[u] /= lg; } if (h.k % lg) ok = 0; h.k /= lg;
                    for (int u = 0; u < NV; u++) if (u != v && g->e.c[u]) ok = 0;
                    h.k -= g->e.k; if (h.k < 0) ok = 0;
                    for (int u = 0; u < NV; u++) { if (h.c[u] % a) ok = 0; h.c[u] /= a; } if (h.k % a) ok = 0; h.k /= a;
                    if (ok) { dup = 0; for (int q = 0; q < n; q++) if (exeq(out[q], h)) dup = 1; if (!dup && n < 120) out[n++] = h; }
                }
            }
        }
    }
    return n;
}
static int trymatch(const Cf *c, int g, Ex S[NV]) {
    const Cf *G = &forms[g].F; if (G->st != c->st) return 0;
    if (G->L.bnd && !c->L.bnd) return 0;
    for (int k = 0; k < 2; k++) if (G->ann[k] && !(k ? c->R.bnd : c->L.bnd) && !c->ann[k]) return 0;
    if (G->R.bnd && !c->R.bnd) return 0;
    for (int k = 0; k < 2; k++) {   /* filter: the set blocks of c must be a subsequence of those of G (same side) */
        const Side *cs = k ? &c->R : &c->L, *gs = k ? &G->R : &G->L; int j = 0;
        for (int i = 0; i < cs->n; i++) if (cs->v[i].sid) { while (j < gs->n && gs->v[j].sid != cs->v[i].sid) j++; if (j == gs->n) return 0; j++; }
    }
    for (int k = 0; k < 2; k++) {   /* filter: the cells next to the head (before the first block) must agree */
        const Side *cs = k ? &c->R : &c->L, *gs = k ? &G->R : &G->L;
        if (cs->bnd || gs->bnd) continue;
        int i = cs->n - 1, j = gs->n - 1;
        for (; j >= 0; j--, i--) {
            const It *g = &gs->v[j]; if (g->sid || isvar(g->e) || g->len != 1 || g->e.k != 1) break;
            if (i < 0) return 0;
            const It *x = &cs->v[i]; if (x->sid || isvar(x->e) || x->len != 1 || x->e.k != 1 || x->w[0] != g->w[0]) return 0;
        }
    }
    int um = usedvars(G); static Ex cd[NV][128]; int lim[NV];
    for (int v = 0; v < NV; v++) lim[v] = (um >> v & 1) ? cands2(c, G, v, cd[v]) : 1;
    int idx[NV];
    for (idx[0] = 0; idx[0] < lim[0]; idx[0]++) for (idx[1] = 0; idx[1] < lim[1]; idx[1]++) for (idx[2] = 0; idx[2] < lim[2]; idx[2]++)
    for (idx[3] = 0; idx[3] < lim[3]; idx[3]++) for (idx[4] = 0; idx[4] < lim[4]; idx[4]++) {
        ident(S); for (int v = 0; v < NV; v++) if (um >> v & 1) S[v] = cd[v][idx[v]];
        Cf Gi; subst(G, S, &Gi);
        int ok = member(c, &Gi, curF); cfree(&Gi);
        if (ok) return 1;
    }
    return 0;
}
static int newform(const Cf *c, int tmpl, const char *name) {
    if (nforms == MAXF) { fprintf(stderr, "too many forms\n"); exit(2); }
    Form *f = &forms[nforms]; memset(f, 0, sizeof *f); f->F = ccopy(c); ccanon(&f->F); f->tmpl = tmpl;
    if (name) snprintf(f->name, sizeof f->name, "%s", name); else snprintf(f->name, sizeof f->name, "A%d", ++nauto);
    return nforms++;
}
static char *cfkey(const Cf *c) { char *b = 0; size_t bl = 0; FILE *m = open_memstream(&b, &bl); Cf d = ccopy(c); ccanon(&d); pcf(m, &d); fclose(m); cfree(&d); return b; }
static int findauto(const Cf *c) {
    char *k = cfkey(c); int r = -1;
    for (int i = 0; i < nforms && r < 0; i++) if (!forms[i].tmpl) { if (!forms[i].key) forms[i].key = cfkey(&forms[i].F); if (!strcmp(k, forms[i].key)) r = i; }
    free(k); return r;
}

/* (agent DE) ABSORB: before a GO into a new automatic form, move far-end literal cells of an @ window side back into the
   context: T = { t : delta(t, b) in S }, allowed only if every s in S has such a t (then b C(S) is inside C(T)).
   rule_check re-checks this inclusion at the GO (ctxok).  KEEP = cells kept explicit on that side. */
static int absorbon, absorbkeep; static unsigned char absorbok[MAXQ];   /* ABSORBOK q..: an absorption is done only if the new set lies in these states */
static int setok(const unsigned char *T) { for (int q = 0; q < nq; q++) if (T[q] && !absorbok[q]) return 0; return 1; }
static int incl(int s0, const unsigned char *B0); static unsigned char absorbfree[MAXQ];   /* ABSORBFREE q..: states where an inexact absorption (an over-approximation) is allowed */
static int deadset(const unsigned char *S);
static int deadset0(const unsigned char *S);
static void absorb(Cf *c) {
    if (!absorbon) return;
    for (int side = 0; side < 2; side++) {
        if (!c->ann[side]) continue;
        Side *s = side ? &c->R : &c->L;
        if (side == 0 && !(absorbon & 1)) continue;
        if (side == 1 && !(absorbon & 2)) continue;
        while (s->n > absorbkeep) {
            It *x = &s->v[0]; if (x->sid) break;
            if (isvar(x->e)) {   /* a var block w^e: a state t with a w-loop and C(s) inside C(t) for every s in S gives w^e C(S) inside C(T) */
                if (!(absorbon & 4)) break;
                unsigned char T3[MAXQ]; memset(T3, 0, MAXQ); int all = 1;
                for (int q = 0; q < nq && all; q++) if (c->set[side][q]) {
                    int found = 0;
                    for (int t = 1; t < nq && !found; t++) {
                        int r = t; for (int i = x->len - 1; i >= 0; i--) r = qd[r][x->w[i] - '0'];
                        if (r != t) continue;
                        unsigned char B[MAXQ]; memset(B, 0, MAXQ); B[t] = 1;
                        if (q == t || incl(q, B)) { found = 1; T3[t] = 1; }
                    }
                    if (!found) all = 0;
                }
                if (!all || !setok(T3)) break;
                memcpy(c->set[side], T3, MAXQ); memmove(s->v, s->v + 1, sizeof(It) * (s->n - 1)); s->n--; continue;
            }
            if (x->len != 1 || x->e.k != 1) break;
            int b = x->w[0] - '0'; unsigned char T[MAXQ], cov[MAXQ]; memset(T, 0, MAXQ); memset(cov, 0, MAXQ); int any = 0;
            for (int t = 0; t < nq; t++) if (c->set[side][qd[t][b]] && qd[t][b] != 0) { T[t] = 1; cov[qd[t][b]] = 1; any = 1; }
            int ok = any; for (int q = 0; q < nq; q++) if (c->set[side][q] && !cov[q]) ok = 0;
            int allfree = 1; for (int t = 0; t < nq; t++) if (T[t] && !absorbfree[t]) allfree = 0;
            if (!allfree) for (int t = 0; t < nq && ok; t++) if (T[t]) { unsigned char o[MAXQ]; memset(o, 0, MAXQ); o[qd[t][1 - b]] = 1; if (!deadset0(o)) ok = 0; }   /* exact: C(T) = b C(S) */
            if (!ok && side == 1) break;
            if (!ok) {   /* block absorption into the free (over-approximated) region: for each s in S a free t with x C(s) inside C(t) */
                int done = 0;
                for (int k = s->n - absorbkeep < 12 ? s->n - absorbkeep : 12; k >= 1 && !done; k--) {
                    int lit_ok = 1; for (int j = 0; j < k; j++) { It *y = &s->v[j]; if (y->sid || isvar(y->e) || y->len != 1 || y->e.k != 1) lit_ok = 0; }
                    if (!lit_ok) continue;
                    unsigned char T2[MAXQ]; memset(T2, 0, MAXQ); int all = 1;
                    for (int q = 0; q < nq && all; q++) if (c->set[side][q]) {
                        int found = 0;
                        for (int t = 0; t < nq && !found; t++) if (absorbfree[t]) {
                            int r = t; for (int j = k - 1; j >= 0; j--) r = qd[r][s->v[j].w[0] - '0'];
                            unsigned char B[MAXQ]; memset(B, 0, MAXQ); B[r] = 1;
                            if (incl(q, B)) { found = 1; T2[t] = 1; }
                        }
                        if (!found) all = 0;
                    }
                    if (all && setok(T2)) { memcpy(c->set[side], T2, MAXQ); memmove(s->v, s->v + k, sizeof(It) * (s->n - k)); s->n -= k; done = 1; }
                }
                if (!done) break;
                continue;
            }
            if (!setok(T)) break;
            memcpy(c->set[side], T, MAXQ); memmove(s->v, s->v + 1, sizeof(It) * (s->n - 1)); s->n--;
        }
    }
    ccanon(c);
}
static int nstopany, stopanyside[4]; static unsigned char stopanyset[4][MAXQ];

/* (agent DE) WIDEN K: before a GO into a new automatic form, a maximal run of >= K literal cells alternating 0/1 is replaced by
   a block (ab)^v with a fresh variable v (then the GO carries v:=<count>).  The new form contains the old configuration. */
static int widenk;
static void widen(Cf *c, char *sub) {
    sub[0] = 0; if (!widenk) return;
    if (!c->ann[0] || !setok(c->set[0])) return;   /* only in the excursion: the left context is beyond the marker */
    int used = usedvars(c);
    for (int side = 0; side < 2; side++) {   /* first: literal alternating cells next to an existing block (ab)^v, v used only there, join it */
        Side *s = side ? &c->R : &c->L;
        for (int i = 0; i < s->n; i++) {
            It *x = &s->v[i]; if (x->sid || x->len != 2 || x->w[0] == x->w[1] || x->e.k) continue;
            int v = -1, cnt = 0; for (int u = 0; u < NV; u++) if (x->e.c[u]) { cnt++; v = u; }
            if (cnt != 1 || x->e.c[v] != 1) continue;
            int occ = 0; const Side *ss[2] = {&c->L, &c->R};
            for (int k = 0; k < 2; k++) for (int j = 0; j < ss[k]->n; j++) if (ss[k]->v[j].e.c[v]) occ++;
            if (occ != 1) continue;
            int hi = i + 1; while (hi < s->n) { It *y = &s->v[hi]; if (y->sid || isvar(y->e) || y->len != 1 || y->e.k != 1 || y->w[0] != x->w[(hi - i - 1) % 2]) break; hi++; }
            int np = (hi - i - 1) / 2;
            int lo = i - 1; while (lo >= 0) { It *y = &s->v[lo]; if (y->sid || isvar(y->e) || y->len != 1 || y->e.k != 1 || y->w[0] != x->w[1 - (i - 1 - lo) % 2]) break; lo--; }
            int fp = (i - 1 - lo) / 2;
            if (np + fp == 0) continue;
            Side t = {0}; t.bnd = s->bnd;
            for (int j = 0; j < i - 2 * fp; j++) push(&t, s->v[j]);
            push(&t, *x);
            for (int j = i + 1 + 2 * np; j < s->n; j++) push(&t, s->v[j]);
            sfree(s); *s = t;
            sub += sprintf(sub, " %c:=%c+%d", VN[v], VN[v], np + fp);
            break;
        }
    }
    for (int side = 0; side < 2; side++) {
        Side *s = side ? &c->R : &c->L;
        int best = -1, blen = 0;
        for (int i = 0; i < s->n;) {
            int j = i;
            while (j < s->n) { It *x = &s->v[j]; if (x->sid || isvar(x->e) || x->len != 1 || x->e.k != 1) break;
                if (j > i && s->v[j].w[0] == s->v[j - 1].w[0]) break; j++; }
            if (j - i > blen) { blen = j - i; best = i; }
            i = j > i ? j : i + 1;
        }
        if (blen < widenk) continue;
        int v = -1; for (int u = 2; u < NV; u++) if (!(used >> u & 1)) { v = u; break; }
        if (v < 0) return;
        used |= 1 << v;
        int pairs = blen / 2; It b; memset(&b, 0, sizeof b); b.len = 2; b.w[0] = s->v[best].w[0]; b.w[1] = s->v[best + 1].w[0]; b.e.c[v] = 1;
        Side t = {0}; t.bnd = s->bnd;
        for (int i = 0; i < best; i++) push(&t, s->v[i]);
        push(&t, b);
        for (int i = best + 2 * pairs; i < s->n; i++) push(&t, s->v[i]);
        sfree(s); *s = t;
        sub += sprintf(sub, " %c:=%d", VN[v], pairs);
    }
    ccanon(c);
}
static int stopwrap;   /* STOPWRAP: automatic forms with a blank left context {1} and a right context other than {1} are left as frontier */
static int nstops, stopside[16], stopq[16];   /* STOPSET L|R q (agent DC): an automatic form whose context set on that side is exactly {q} is a frontier */
static int autoform(const Cf *c) {
    int i = findauto(c); if (i >= 0) return i; if (nauto >= maxauto) return -1;
    i = newform(c, 0, 0);
    for (int z = 0; z < nstops; z++) { int sd = stopside[z]; if (!c->ann[sd]) continue; int ex = 1; for (int q = 0; q < nq; q++) if (c->set[sd][q] != (q == stopq[z])) ex = 0; if (ex) forms[i].done = 2; }
    for (int z = 0; z < nstopany; z++) { int sd = stopanyside[z]; if (!c->ann[sd]) continue; int in = 1, ne = 0; for (int q = 0; q < nq; q++) if (c->set[sd][q]) { ne = 1; if (!stopanyset[z][q]) in = 0; } if (in && ne) forms[i].done = 2; }
    if (stopwrap && c->ann[0] && c->ann[1]) { int lb = 1, rb = 1; for (int q = 0; q < nq; q++) { if (c->set[0][q] != (q == 1)) lb = 0; if (c->set[1][q] != (q == 1)) rb = 0; } if (lb && !rb) forms[i].done = 2; }
    return i;
}
static void subs_text(char *o, const Ex S[NV], int um) {
    o[0] = 0; for (int v = 0; v < NV; v++) if (um >> v & 1) { char e[128]; pexs(e, S[v]); o += sprintf(o, " %c:=%s", VN[v], e); }
}
static void failpath(int fi, const char *what, const Cf *c) {
    nfail++; fprintf(stderr, "UNCLOSED from %s: %s at ", forms[fi].name, what);
    { char *b = 0; size_t bl = 0; FILE *m = open_memstream(&b, &bl); pcf(m, c); fclose(m); if (bl > 400) { b[200] = 0; fprintf(stderr, "%s ... %s\n", b, b + bl - 200); } else fprintf(stderr, "%s\n", b); free(b); }
}
/* nearest set-block / var-block on a side: is the near item a block? */
static int blockedsplit(int fi, Cf *c, int side) {   /* the head needs the near item of side (0 L / 1 R) */
    Side *s = side ? &c->R : &c->L; It *B = &s->v[s->n - 1];
    jbuf = 0; jlen = jcap = 0;
    if (B->sid && B->e.k >= 1) {
        const WSet *Ws = &wsets[B->sid];
        jcat("SPLITW %c 0", side ? 'R' : 'L');
        for (int w = 0; w < Ws->n; w++) {
            Cf x = ccopy(c); Side *xs = side ? &x.R : &x.L; It b2 = xs->v[xs->n - 1]; b2.e.k -= 1; xs->n--; push(xs, b2);
            for (int q = 0; q < Ws->len[w]; q++) push(xs, lit(Ws->w[w][q] - '0'));
            ccanon(&x); int k = autoform(&x); cfree(&x);
            if (k < 0) { failpath(fi, "too many automatic forms", c); return 0; }
            jcat(" %s", forms[k].name);
        }
        jcat("\n"); forms[fi].just = jbuf; return 1;
    }
    int v = -1; for (int u = 0; u < NV; u++) if (B->e.c[u]) { v = u; break; }
    if (v < 0) { failpath(fi, "constant block?", c); return 0; }
    Ex S[NV]; ident(S); S[v] = (Ex){{0}, 0};
    Cf x0; subst(c, S, &x0); ident(S); S[v].k = 1; Cf x1; subst(c, S, &x1);
    int k0 = autoform(&x0), k1 = autoform(&x1); cfree(&x0); cfree(&x1);
    if (k0 < 0 || k1 < 0) { failpath(fi, "too many automatic forms", c); return 0; }
    jcat("SPLITVAR %c %s %s\n", VN[v], forms[k0].name, forms[k1].name);
    forms[fi].just = jbuf; return 1;
}
static int deadset0(const unsigned char *S) { return deadset(S); }
static int deadset(const unsigned char *S) {
    unsigned char R[MAXQ]; memcpy(R, S, MAXQ);
    for (int ch = 1; ch;) { ch = 0; for (int q = 0; q < nq; q++) if (R[q]) for (int b = 0; b < 2; b++) if (!R[qd[q][b]]) { R[qd[q][b]] = 1; ch = 1; } }
    for (int q = 0; q < nq; q++) if (R[q] && qacc[q]) return 0;
    return 1;
}
static void splitwin(int fi, Cf *c, int side) {   /* the head reads beyond an @ window side: SPLIT */
    jbuf = 0; jlen = jcap = 0; int kid[2];
    for (int b = 0; b < 2; b++) {
        Cf x = ccopy(c); Side *xs = side ? &x.R : &x.L; Side t = {0}; push(&t, lit(b)); for (int j = 0; j < xs->n; j++) push(&t, xs->v[j]); sfree(xs); *xs = t;
        unsigned char ns[MAXQ]; memset(ns, 0, MAXQ); for (int q = 0; q < nq; q++) if (c->set[side][q]) ns[qd[q][b]] = 1;
        memcpy(x.set[side], ns, MAXQ); ccanon(&x);
        kid[b] = autoform(&x); cfree(&x);
        if (kid[b] < 0) { failpath(fi, "too many automatic forms", c); return; }
        if (deadset(ns)) { forms[kid[b]].just = strdup("EMPTY\n"); forms[kid[b]].done = 1; }
        else if (forms[kid[b]].done == 2 && forms[kid[b]].just) forms[kid[b]].done = 1;
    }
    jcat("SPLIT %c %s %s\n", side ? 'R' : 'L', forms[kid[0]].name, forms[kid[1]].name); forms[fi].just = jbuf;
}
static void justify(int fi) {
    if (forms[fi].done) return;
    Cf c = ccopy(&forms[fi].F); ccanon(&c); curF = &forms[fi].F;
    long pend = 0, total = 0; int napply = 0;
    char *lines = 0; size_t ll = 0, lc = 0;
#define LADD(...) do { char t_[512]; int l_ = snprintf(t_, sizeof t_, __VA_ARGS__); if (ll + l_ + 1 > lc) { lc = (ll + l_ + 1) * 2; lines = realloc(lines, lc); } memcpy(lines + ll, t_, l_ + 1); ll += l_; } while (0)
#define FLUSHSTEP() do { if (pend) { LADD("STEP %ld\n", pend); pend = 0; } } while (0)
    for (int it = 0; it < 200000; it++) {
        /* membership check in a template (after >= 1 step) */
        if (total > 0) {
            Cf c0 = ccopy(&c); ccanon(&c0);
            int rs = c0.R.n == 0 || c0.R.v[c0.R.n - 1].sid || isvar(c0.R.v[c0.R.n - 1].e);
            int ls = c0.L.n == 0 || c0.L.v[c0.L.n - 1].sid || isvar(c0.L.v[c0.L.n - 1].e);
            cfree(&c0);
            if (rs || ls || it % 50 == 0) {
                for (int g = 0; g < nforms; g++) if (forms[g].tmpl) {
                    Ex S[NV]; Cf cc = ccopy(&c); ccanon(&cc);
                    if (trymatch(&cc, g, S)) {
                        FLUSHSTEP(); char st[256]; subs_text(st, S, usedvars(&forms[g].F));
                        jbuf = 0; jlen = jcap = 0; jcat("GO\n%sTO %s%s\n", lines ? lines : "", forms[g].name, st);
                        forms[fi].just = jbuf; free(lines); cfree(&cc); cfree(&c); return;
                    }
                    cfree(&cc);
                }
            }
        }
        int r = step1(&c);
        if (r == 0) { pend++; total++; continue; }
        if (r == 1) { failpath(fi, "HALT", &c); goto out; }
        if ((r == -2 && c.ann[1]) || (r == -4 && c.ann[0])) {
            if (total == 0 && napply == 0) { splitwin(fi, &c, r == -2); free(lines); cfree(&c); return; }
            FLUSHSTEP(); Cf cc = ccopy(&c); ccanon(&cc); absorb(&cc); char wsub[128]; widen(&cc, wsub); int k = autoform(&cc); cfree(&cc);
            if (k < 0) { failpath(fi, "too many automatic forms", &c); goto out; }
            jbuf = 0; jlen = jcap = 0; jcat("GO\n%sTO %s%s\n", lines ? lines : "", forms[k].name, wsub); forms[fi].just = jbuf;
            free(lines); cfree(&c); return;
        }
        if (r == -2 || r == -4) { failpath(fi, r == -2 ? "reads beyond the right window" : "reads beyond the left window", &c); goto out; }
        int side = r == -1 ? 1 : 0; Side *s = side ? &c.R : &c.L; It *B = &s->v[s->n - 1];
        if (!B->sid) {   /* a var block: chain rule */
            Ex e; int ri = findrule(&c, side ? 1 : -1, &e);
            if (ri >= 0) {
                Ex S[NV]; memset(S, 0, sizeof S); for (int v = 0; v < NV; v++) S[v] = (Ex){{0}, 0}; S[0] = e;
                if (applyrule(&c, &rules[ri], S)) { FLUSHSTEP(); char es[128]; pexs(es, e); LADD("APPLY %s n:=%s\n", rules[ri].name, es); napply++; continue; }
            }
        }
        /* blocked: new automatic form (or split this one if it is blocked at its start) */
        if (total == 0 && napply == 0) { blockedsplit(fi, &c, side); free(lines); cfree(&c); return; }
        FLUSHSTEP();
        {
            Cf cc = ccopy(&c); ccanon(&cc); absorb(&cc); char wsub[128]; widen(&cc, wsub); int k = autoform(&cc); cfree(&cc);
            if (k < 0) { failpath(fi, "too many automatic forms", &c); goto out; }
            if (total == 0) {   /* 0-step GO (only APPLYs) into an automatic form: allowed, rule_check checks for 0-step cycles */ }
            jbuf = 0; jlen = jcap = 0; jcat("GO\n%sTO %s%s\n", lines ? lines : "", forms[k].name, wsub); forms[fi].just = jbuf;
            free(lines); cfree(&c); return;
        }
    }
    failpath(fi, "step limit", &c);
out:
    free(lines); cfree(&c); forms[fi].just = 0;
}

int main(int argc, char **argv) {
    if (argc == 5 && !strcmp(argv[1], "-m")) {   /* debug: is form A (identity) included in form B? */
        static char b1[1 << 16], b2[1 << 16]; strcpy(b1, argv[3]); strcpy(b2, argv[4]); Cf a, b; (void)argv[2];
        if (!pform(b1, &a) || !pform(b2, &b)) { printf("parse\n"); return 2; }
        ccanon(&a); ccanon(&b); pcf(stdout, &a); printf("\n"); pcf(stdout, &b); printf("\nmember %d\n", member(&a, &b, &a)); return 0;
    }
    if (argc < 3) { fprintf(stderr, "usage: agCN_gen TEMPLATES OUT [MAXAUTO]\n"); return 2; }
    if (argc > 3) maxauto = atoi(argv[3]);
    FILE *F = fopen(argv[1], "r"); if (!F) { perror("open"); return 2; }
    static char buf[1 << 16], spec[64] = "", init[512] = "", pend[64] = ""; int stopnext = 0;
    while (fgets(buf, sizeof buf, F)) {
        char *h = strchr(buf, '#'); if (h) *h = 0;
        char *s = buf + strspn(buf, " \t"); if (!*s || *s == '\n') continue;
        if (!strncmp(s, "SPEC ", 5)) { sscanf(s + 5, "%63s", spec);
            for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
                if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; } } }
        else if (!strncmp(s, "T ", 2)) { sscanf(s + 2, "%63s", pend); stopnext = 0; }
        else if (!strncmp(s, "STOPWRAP", 8)) stopwrap = 1;
        else if (!strncmp(s, "ABSORBFREE ", 11)) { char *u = s + 11; int q, o2; while (sscanf(u, "%d%n", &q, &o2) == 1) { absorbfree[q] = 1; u += o2; } }
        else if (!strncmp(s, "ABSORBOK ", 9)) { char *u = s + 9; int q, o2; while (sscanf(u, "%d%n", &q, &o2) == 1) { absorbok[q] = 1; u += o2; } }
        else if (!strncmp(s, "WIDEN ", 6)) widenk = atoi(s + 6);
        else if (!strncmp(s, "ABSORB ", 7)) { sscanf(s + 7, "%d %d", &absorbon, &absorbkeep); }
        else if (!strncmp(s, "STOPANY ", 8) && nstopany < 4) { char sd; int off; if (sscanf(s + 8, " %c%n", &sd, &off) == 1) { stopanyside[nstopany] = sd == 'R'; char *u = s + 8 + off; int q, o2; while (sscanf(u, "%d%n", &q, &o2) == 1) { stopanyset[nstopany][q] = 1; u += o2; } nstopany++; } }
        else if (!strncmp(s, "STOPSET ", 8)) { char sd; int q; if (sscanf(s + 8, " %c %d", &sd, &q) == 2 && nstops < 16) { stopside[nstops] = sd == 'R'; stopq[nstops++] = q; } }
        else if (!strncmp(s, "X ", 2)) { sscanf(s + 2, "%63s", pend); stopnext = 1; }
        else if (!strncmp(s, "F ", 2)) { Cf c; if (!pform(s + 2, &c)) { fprintf(stderr, "bad form %s\n", s); return 2; } ccanon(&c); int fi = newform(&c, 1, pend); ntmpl++; if (stopnext) forms[fi].done = 2; }
        else if (!strncmp(s, "INIT ", 5)) snprintf(init, sizeof init, "%s", s);
        else if (!strncmp(s, "DFA ", 4)) { nq = atoi(s + 4);
            for (int q = 0; q < nq; q++) { if (!fgets(buf, sizeof buf, F) || sscanf(buf, "%d %d %d", &qacc[q], &qd[q][0], &qd[q][1]) != 3) { fprintf(stderr, "DFA row\n"); return 2; } }
            zsat(); }
    }
    /* only forms reachable from the INIT form are justified and written */
    { char iname[64] = ""; sscanf(init, "INIT %63s", iname); int st0 = -1;
      for (int i = 0; i < nforms; i++) if (!strcmp(forms[i].name, iname)) st0 = i;
      if (st0 < 0) { fprintf(stderr, "INIT form unknown\n"); return 2; }
      static int q[MAXF]; int qh = 0, qt = 0; q[qt++] = st0; forms[st0].reach = 1;
      while (qh < qt) {
          int i = q[qh++]; justify(i);
          if (!forms[i].just) continue;
          char *b = strdup(forms[i].just), *ln = strtok(b, "\n"), *names[16]; int nn = 0;
          for (; ln; ln = strtok(0, "\n")) {
              char w[8][64]; int k = sscanf(ln, "%63s %63s %63s %63s %63s %63s %63s %63s", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
              int from = !strcmp(w[0], "TO") ? 1 : !strcmp(w[0], "SPLIT") || !strcmp(w[0], "SPLITVAR") ? 2 : !strcmp(w[0], "SPLITW") ? 3 : -1;
              int to = !strcmp(w[0], "TO") ? 2 : k;
              if (from > 0) for (int a = from; a < to && nn < 16; a++) names[nn++] = strdup(w[a]);
          }
          free(b);
          for (int a = 0; a < nn; a++) { for (int j = 0; j < nforms; j++) if (!forms[j].reach && !strcmp(forms[j].name, names[a])) { forms[j].reach = 1; q[qt++] = j; } free(names[a]); }
      }
    }
    FILE *O = fopen(argv[2], "w");
    fprintf(O, "# generated by agDC_gen.c (agent DC, copy of agCN_gen.c) from %s; checked only by rule_check\nSPEC %s\n", argv[1], spec);
    for (int i = 0; i < nrules; i++) fputs(rules[i].text, O);
    if (nq) { fprintf(O, "DFA %d\n", nq); for (int q = 0; q < nq; q++) fprintf(O, "%d %d %d\n", qacc[q], qd[q][0], qd[q][1]); }
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nforms; i++) {   /* unclosed forms last: rule_check then verifies every closed one before it stops */
        if (!forms[i].reach || (forms[i].just != 0) != (pass == 0)) continue;
        fprintf(O, "FORM %s\nF ", forms[i].name); pcf(O, &forms[i].F); fprintf(O, "\n");
        if (forms[i].just) fputs(forms[i].just, O);
        else if (forms[i].done == 2) fprintf(O, "# STOP template (deliberately not explored): FRONTIER placeholder, a 0-step self loop\nGO\nTO %s\n", forms[i].name);
        else fprintf(O, "# UNCLOSED: FRONTIER placeholder (a 0-step self loop; rule_check refuses it at its cycle check, after verifying every other form)\nGO\nTO %s\n", forms[i].name);
    }
    fputs(init, O);
    fclose(O);
    {   /* INIT pre-check with the copied membership code (rule_check repeats it only when every form is closed) */
        char iname[64], ats[256] = ""; long long t = 0; Ex A[NV]; memset(A, 0, sizeof A);
        if (sscanf(init, "INIT %63s START %lld AT %255[^\n]", iname, &t, ats) >= 2) {
            for (char *q = strtok(ats, " "); q; q = strtok(0, " ")) for (int v = 0; v < NV; v++) if (q[0] == VN[v] && q[1] == '=') A[v].k = atol(q + 2);
            long S2 = 1L << 22; unsigned char *tp = calloc(2 * S2, 1); long p = S2, lo = S2, hi = S2; int st = 0, ok = 1;
            for (long long i = 0; i < t; i++) { int b = tp[p]; if (HL[st][b]) { ok = 0; break; } tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b]; if (p < lo) lo = p; if (p > hi) hi = p; }
            Cf c; memset(&c, 0, sizeof c); c.st = st; c.L.bnd = c.R.bnd = 1;
            for (long u = lo; u < p; u++) push(&c.L, lit(tp[u]));
            for (long u = hi; u >= p; u--) push(&c.R, lit(tp[u]));
            int g = -1; for (int i = 0; i < nforms; i++) if (!strcmp(forms[i].name, iname)) g = i;
            if (g >= 0 && ok) { Cf Gi; subst(&forms[g].F, A, &Gi); Cf blank; memset(&blank, 0, sizeof blank); blank.L.bnd = blank.R.bnd = 1;
                fprintf(stderr, "INIT pre-check (copied membership code): %s\n", member(&c, &Gi, &blank) ? "member" : "NOT a member"); }
            free(tp);
        }
    }
    fprintf(stderr, "templates %d, automatic forms %d, rules %d, unclosed %d\n", ntmpl, nauto, nrules, nfail);
    return nfail ? 1 : 0;
}
