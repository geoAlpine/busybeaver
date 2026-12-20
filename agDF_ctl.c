/* agDF_ctl.c (agent DF, 2026-12-20): closed-language search by abstract interpretation with RUN-WINDOW DFAs.
 *
 * Usage: agDF_ctl MACHINE START R M1 M0      (env DFPATH=1: print one abstract path to a halt)
 *
 * Each half of the tape (left half: read from the blank far end toward the head; right half: likewise from its
 * blank far end toward the head) is abstracted by a DFA whose state is
 *     (last R closed runs, current open run),  a run = (symbol, length class),
 * length class: exact up to M (M1 for 1-runs, M0 for 0-runs), then the residue mod 3 above M; the blank far end is an
 * infinite 0-run (class INF).  A closed-run window of R+1 runs that is not in the set W is sent to an absorbing BAD
 * state.  W starts empty and grows: whenever the abstract exploration pushes a cell that closes a run whose window
 * is not in W, the window is added and everything is recomputed (iterated to a fixpoint).
 *
 * Abstract configuration = (qL, machine state, head symbol, qR).  Right move: qL := dL(qL, written), the new head
 * symbol and qR are any (x, r) with dR(r, x) = qR (all preimages).  Left move symmetric.  This over-approximates
 * the reachable configurations for ANY pair of blank-closed DFAs (soundness does not depend on W), so if no
 * abstract configuration reads a halting transition, the language
 *     K = { u h(f,b) v : (dL(u), f, b, dR(reverse v)) reachable }
 * is closed (a result would still have to be exported and judged by cert_check.c; not implemented, since every
 * tried parameter set FAILS for F15).  No machine is simulated: this is a finite graph search.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int WR[6][2], MVv[6][2], NX[6][2];
static int R, M1, M0;
#define INF 255
#define MAXRUN 12
typedef struct { unsigned char n; unsigned char s[MAXRUN]; unsigned char c[MAXRUN]; } runs_t; /* closed runs then open run last */

/* ---------- generic hash of byte strings -> id ---------- */
typedef struct { char **key; int *len; int n, cap; int *tab; int tcap; } hmap;
static uint64_t hsh(const char *k, int l) { uint64_t h = 1469598103934665603ULL; for (int i = 0; i < l; i++) { h ^= (unsigned char)k[i]; h *= 1099511628211ULL; } return h; }
static void hinit(hmap *m) { m->n = 0; m->cap = 1024; m->key = malloc(sizeof(char *) * m->cap); m->len = malloc(sizeof(int) * m->cap); m->tcap = 1 << 12; m->tab = malloc(sizeof(int) * m->tcap); memset(m->tab, -1, sizeof(int) * m->tcap); }
static void hfree(hmap *m) { for (int i = 0; i < m->n; i++) free(m->key[i]); free(m->key); free(m->len); free(m->tab); }
static int hget(hmap *m, const char *k, int l, int ins) {
    uint64_t h = hsh(k, l);
    int i = h & (m->tcap - 1);
    while (m->tab[i] >= 0) { int j = m->tab[i]; if (m->len[j] == l && !memcmp(m->key[j], k, l)) return j; i = (i + 1) & (m->tcap - 1); }
    if (!ins) return -1;
    if (m->n == m->cap) { m->cap *= 2; m->key = realloc(m->key, sizeof(char *) * m->cap); m->len = realloc(m->len, sizeof(int) * m->cap); }
    int id = m->n++; m->key[id] = malloc(l); memcpy(m->key[id], k, l); m->len[id] = l; m->tab[i] = id;
    if (m->n * 2 > m->tcap) {
        m->tcap *= 2; free(m->tab); m->tab = malloc(sizeof(int) * m->tcap); memset(m->tab, -1, sizeof(int) * m->tcap);
        for (int j = 0; j < m->n; j++) { int p = hsh(m->key[j], m->len[j]) & (m->tcap - 1); while (m->tab[p] >= 0) p = (p + 1) & (m->tcap - 1); m->tab[p] = j; }
    }
    return id;
}

static int nextc(int sym, int c) { int M = sym ? M1 : M0; if (c == INF) return INF; if (c < M + 1) return c + 1; return M + 1 + ((c - (M + 1) + 1) % 3); }

/* one DFA side */
typedef struct {
    hmap st;            /* state key -> id ; id 0 = start, id 1 = BAD */
    int *d[2];          /* transitions */
    int dcap;
    int **pre[2]; int *npre[2];   /* preimages */
    hmap W;             /* allowed windows */
} side_t;

static int keyof(const runs_t *r, char *buf) { buf[0] = r->n; for (int i = 0; i < r->n; i++) { buf[1 + 2 * i] = r->s[i]; buf[2 + 2 * i] = r->c[i]; } return 1 + 2 * r->n; }
static void unkey(const char *k, runs_t *r) { r->n = k[0]; for (int i = 0; i < r->n; i++) { r->s[i] = k[1 + 2 * i]; r->c[i] = (unsigned char)k[2 + 2 * i]; } }

/* transition; returns new runs in *o; returns 0 ok, 1 if BAD (window *wk/wl filled) */
static int step_runs(const runs_t *r, int x, runs_t *o, char *wk, int *wl) {
    *o = *r;
    int last = o->n - 1;
    if (o->s[last] == x) { o->c[last] = nextc(x, o->c[last]); return 0; }
    /* close run 'last'; window = all closed runs (up to R+1) */
    int nclosed = o->n; /* runs 0..last are now closed */
    int st = nclosed > R + 1 ? nclosed - (R + 1) : 0;
    runs_t w; w.n = nclosed - st; for (int i = st; i < nclosed; i++) { w.s[i - st] = o->s[i]; w.c[i - st] = o->c[i]; }
    *wl = keyof(&w, wk);
    /* keep last R closed runs + new open */
    int keep = nclosed > R ? R : nclosed; int from = nclosed - keep;
    runs_t n2; n2.n = keep + 1; for (int i = 0; i < keep; i++) { n2.s[i] = o->s[from + i]; n2.c[i] = o->c[from + i]; }
    n2.s[keep] = x; n2.c[keep] = 1; *o = n2;
    return 1; /* caller checks window */
}

static void build_side(side_t *S) {
    if (S->st.cap) hfree(&S->st);
    hinit(&S->st);
    char k[64]; runs_t r0; r0.n = 1; r0.s[0] = 0; r0.c[0] = INF;
    int l = keyof(&r0, k); hget(&S->st, k, l, 1);       /* id 0 */
    char bad[2] = {(char)200, 0}; hget(&S->st, bad, 2, 1);  /* id 1 BAD */
    int cap = 1024; S->d[0] = malloc(sizeof(int) * cap); S->d[1] = malloc(sizeof(int) * cap);
    for (int i = 0; i < S->st.n; i++) {
        if (i >= cap) { cap *= 2; S->d[0] = realloc(S->d[0], sizeof(int) * cap); S->d[1] = realloc(S->d[1], sizeof(int) * cap); }
        if (i == 1) { S->d[0][1] = S->d[1][1] = 1; continue; }
        runs_t r, o; unkey(S->st.key[i], &r);
        for (int x = 0; x < 2; x++) {
            char wk[64]; int wl = 0;
            int closed = step_runs(&r, x, &o, wk, &wl);
            if (closed && hget(&S->W, wk, wl, 0) < 0) { S->d[x][i] = 1; continue; }
            char nk[64]; int nl = keyof(&o, nk);
            S->d[x][i] = hget(&S->st, nk, nl, 1);
        }
    }
    int n = S->st.n;
    for (int x = 0; x < 2; x++) {
        S->npre[x] = calloc(n, sizeof(int)); S->pre[x] = malloc(sizeof(int *) * n);
        for (int i = 0; i < n; i++) S->npre[x][S->d[x][i]]++;
        for (int i = 0; i < n; i++) { S->pre[x][i] = malloc(sizeof(int) * (S->npre[x][i] + 1)); S->npre[x][i] = 0; }
        for (int i = 0; i < n; i++) { int j = S->d[x][i]; S->pre[x][j][S->npre[x][j]++] = i; }
    }
}

static side_t SL, SRt; static int iter_pr = 1;
static void prside(side_t *S, int q, int rev) { if (q == 1) { printf("BAD"); return; } runs_t r; unkey(S->st.key[q], &r);
  for (int i = 0; i < r.n; i++) { int j = rev ? r.n - 1 - i : i; if (r.c[j] == INF) printf("%c* ", r.s[j] ? 'a' : '.'); else printf("%c%d%s ", r.s[j] ? 'a' : '.', r.c[j], (j == r.n - 1) ? "o" : ""); } }
static void prabs(uint64_t id, int nr) { int c = id % nr; uint64_t t = id / nr; int b = t % 2; t /= 2; int f = t % 6; int a = t / 6;
  prside(&SL, a, 0); printf(" [%c%d] ", 'A' + f, b); prside(&SRt, c, 1); printf("\n"); }
static int nW_new;
/* push symbol x onto side S from state q; record missing window; returns new state or -1 (pruned) */
static int push(side_t *S, int q, int x) {
    int t = S->d[x][q];
    if (t == 1 && q != 1) {
        runs_t r, o; unkey(S->st.key[q], &r); char wk[64]; int wl;
        if (step_runs(&r, x, &o, wk, &wl)) { if (hget(&S->W, wk, wl, 0) < 0) { hget(&S->W, wk, wl, 1); nW_new++; } }
        return -1;
    }
    return t;
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: agDF_ctl MACHINE START R M1 M0 [CERTOUT]\n"); return 1; }
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { NX[q][r] = -1; continue; }
        WR[q][r] = p[0] - '0'; MVv[q][r] = p[1] == 'R' ? 1 : -1; NX[q][r] = p[2] - 'A';
    }
    int start = argv[2][0] - 'A'; R = atoi(argv[3]); M1 = atoi(argv[4]); M0 = atoi(argv[5]);
    if (R + 2 > MAXRUN) { fprintf(stderr, "R too big\n"); return 1; }
    memset(&SL, 0, sizeof SL); memset(&SRt, 0, sizeof SRt); hinit(&SL.W); hinit(&SRt.W);
    for (int iter = 0;; iter++) {
        build_side(&SL); build_side(&SRt);
        int nl = SL.st.n, nr = SRt.st.n;
        uint64_t tot = (uint64_t)nl * nr * 12;
        uint8_t *seen = calloc((tot + 7) / 8, 1);
        uint64_t *stk = malloc(sizeof(uint64_t) * (1 << 20)); size_t sp = 0, scap = 1 << 20, qh = 0; int64_t *par = getenv("DFPATH") ? malloc(sizeof(int64_t) * tot) : NULL; uint64_t curid = (uint64_t)-1;
#define ID(a, f, b, c) ((((uint64_t)(a) * 6 + (f)) * 2 + (b)) * nr + (c))
#define PUSHS(a, f, b, c) do { uint64_t _i = ID(a, f, b, c); if (!(seen[_i >> 3] & (1 << (_i & 7)))) { seen[_i >> 3] |= 1 << (_i & 7); if (sp == scap) { scap *= 2; stk = realloc(stk, sizeof(uint64_t) * scap); } stk[sp++] = _i; if (par) par[_i] = (int64_t)curid; } } while (0)
        PUSHS(0, start, 0, 0);
        nW_new = 0; int halt = 0; uint64_t nreach = 0; int badL = 0, badR = 0;
        while (qh < sp) {
            uint64_t id = stk[qh++]; curid = id; nreach++;
            int c = id % nr; uint64_t t = id / nr; int b = t % 2; t /= 2; int f = t % 6; int a = t / 6;
            if (a == 1) badL = 1; if (c == 1) badR = 1;
            if (NX[f][b] < 0) { if (!halt && par && iter_pr) { int64_t z = id; while (z >= 0) { prabs(z, nr); z = par[z]; } } halt++; continue; }
            int w = WR[f][b], g = NX[f][b];
            if (MVv[f][b] > 0) {
                int a2 = push(&SL, a, w); if (a2 < 0) continue;
                for (int x = 0; x < 2; x++) for (int k = 0; k < SRt.npre[x][c]; k++) PUSHS(a2, g, x, SRt.pre[x][c][k]);
            } else {
                int c2 = push(&SRt, c, w); if (c2 < 0) continue;
                for (int x = 0; x < 2; x++) for (int k = 0; k < SL.npre[x][a]; k++) PUSHS(SL.pre[x][a][k], g, x, c2);
            }
        }
        printf("iter %d: left states %d right states %d W %d/%d reach %llu halt %d newW %d badL %d badR %d\n", iter, nl, nr, SL.W.n, SRt.W.n,
               (unsigned long long)nreach, halt, nW_new, badL, badR);
        fflush(stdout);
        if (halt) { printf("RESULT FAIL (halting reachable)\n"); return 2; }
        if (nW_new == 0) {
            printf("RESULT CLOSED (no halting abstract configuration)\n");
            /* certificate output (cert_check format) was not implemented: no run reached this point. */
            return 0;
        }
        free(seen); free(stk);
        for (int x = 0; x < 2; x++) { for (int i = 0; i < nl; i++) free(SL.pre[x][i]); free(SL.pre[x]); free(SL.npre[x]); free(SL.d[x]);
                                       for (int i = 0; i < nr; i++) free(SRt.pre[x][i]); free(SRt.pre[x]); free(SRt.npre[x]); free(SRt.d[x]); }
    }
}
