/* agE_pds.c (agent E, 2026-12-18): certificate search with the RIGHT side kept exact as a pushdown stack.
 *
 * Abstraction: the left side u is summarised by a window DFA Lw (last k cells, k = env LWIN, default 0 =
 * "anything"); the right side v (cells right of the head, nearest first) is a stack, kept exactly.
 * Control = (left window l, state f, head symbol x).  Bottom marker B stands for the infinite blank part.
 *   right move (f,x)->(w,R,g): l' = Lw(l,w); pop y (or at B read 0 and keep B); control (l',g,y)
 *   left  move (f,x)->(w,L,g): any (l',x') with Lw(l',x') = l; control (l',g,x'); push w
 * The reachable configurations of a pushdown system form a regular set (post*, Schwoon's saturation
 * algorithm), computed here exactly.  If no halting control is reachable, the certificate is
 *   K = { u h(f,x) v : with l = Lw(u),  strip(v) 0^k B  is in post*(l,f,x) for some k }
 * (strip = drop trailing 0s), written as a DFA in cert_check format: Lw for u, then a subset construction
 * for v that also remembers whether the prefix up to the last 1 can be completed by 0^k B.
 * Nothing here is trusted: the certificate goes through cert_check and cert_simcheck.
 *
 *   ./_build/agE_pds SPEC OUTFILE           env LWIN=k (0..12) or LFILE=left DFA file or LREGEX=tape_regex DFA
 *     (left side kept inside the prefixes of that language; a write that leaves it is a leak), START_T=t
 * Output: FOUND n=<dfa states> / HALTREACH / TOOBIG
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NL 14
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int k, nl, NC, NQ, QF;
#define CTRL(l, f, x) ((((l) * 6) + (f)) * 2 + (x))
static int (*ldfa)[2];   /* left DFA from LFILE (else the window) */
static char *ldead; static size_t leaks;   /* LREGEX: states of the regex DFA that cannot reach acceptance */
static int **predv; static int *predn;   /* predecessors (l1*2+x1) of each left state */
static int lw(int l, int x) { if (ldfa) return ldfa[l][x]; return k == 0 ? 0 : ((l << 1) | x) & (nl - 1); }

/* ---- transition relation: hash set of (from, sym, to), sym 0,1,2(=B),3(=eps) ---- */
typedef struct { int from, to; int8_t sym; } Tr;
static uint64_t *hkeys; static size_t hcap, hcount;
static uint64_t key(int a, int s, int b) { return ((uint64_t)a << 34) | ((uint64_t)s << 32) | (uint32_t)b; }
static int hins(uint64_t kk) {   /* 1 if new */
    if (2 * (hcount + 1) > hcap) {
        size_t oc = hcap; uint64_t *ok = hkeys; hcap = hcap ? hcap * 2 : 1 << 16; hkeys = calloc(hcap, 8); hcount = 0;
        for (size_t i = 0; i < oc; i++) if (ok[i]) { size_t h = (ok[i] * 0x9E3779B97F4A7C15ULL) & (hcap - 1); while (hkeys[h]) h = (h + 1) & (hcap - 1); hkeys[h] = ok[i]; hcount++; }
        free(ok);
    }
    kk += 1;   /* avoid 0 */
    size_t h = (kk * 0x9E3779B97F4A7C15ULL) & (hcap - 1);
    while (hkeys[h]) { if (hkeys[h] == kk) return 0; h = (h + 1) & (hcap - 1); }
    hkeys[h] = kk; hcount++; return 1;
}
/* adjacency of rel */
typedef struct { int *to; int8_t *sym; int n, cap; } Adj;
static Adj *out;            /* outgoing rel transitions per state */
typedef struct { int *v; int n, cap; } List;
static List *epsin;         /* sources p of rel eps-transitions (p, eps, q), per q */
static void adjadd(Adj *a, int s, int t) { if (a->n == a->cap) { a->cap = a->cap ? 2 * a->cap : 4; a->to = realloc(a->to, a->cap * sizeof(int)); a->sym = realloc(a->sym, a->cap); } a->to[a->n] = t; a->sym[a->n++] = s; }
static void ladd(List *l, int v) { if (l->n == l->cap) { l->cap = l->cap ? 2 * l->cap : 4; l->v = realloc(l->v, l->cap * sizeof(int)); } l->v[l->n++] = v; }

static Tr *wl; static size_t wlh, wlt, wlcap;
static void push_trans(int a, int s, int b) { if (wlt == wlcap) { wlcap = wlcap ? 2 * wlcap : 1 << 16; wl = realloc(wl, wlcap * sizeof(Tr)); } wl[wlt].from = a; wl[wlt].sym = s; wl[wlt++].to = b; }
static int addrel(int a, int s, int b) {   /* 1 if new */
    if (!hins(key(a, s, b))) return 0;
    adjadd(&out[a], s, b); if (s == 3) ladd(&epsin[b], a); return 1;
}
static int qpush(int p, int w) { return NC + p * 2 + w; }

/* enumerate the pushdown rules for (control p, top g): callback style */
static void rules(int p, int g, int q) {
    int x = p & 1, f = (p >> 1) % 6, l = p / 12;
    if (HL[f][x]) return;
    int w = W[f][x], nx = NX[f][x];
    if (MV[f][x] > 0) {
        int l2 = lw(l, w);
        if (ldead && ldead[l2]) { leaks++; if (getenv("WITNESS") && leaks <= 5) printf("  leak: l=%d %c%d writes %d -> dead\n", l, 'A' + f, x, w); return; }
        if (g < 2) push_trans(CTRL(l2, nx, g), 3, q);          /* pop */
        else push_trans(CTRL(l2, nx, 0), 2, q);                /* at the bottom: read 0, keep B (swap) */
    } else {
        for (int pi = 0; pi < predn[l]; pi++) { int l1 = predv[l][pi] >> 1, x1 = predv[l][pi] & 1;
            if (ldead && ldead[l1]) continue;
            int p2 = CTRL(l1, nx, x1), qq = qpush(p2, w);
            push_trans(p2, w, qq);
            if (addrel(qq, g, q)) {
                for (int i = 0; i < epsin[qq].n; i++) push_trans(epsin[qq].v[i], g, q);
            }
        }
    }
}

/* ---- subsets for the DFA ---- */
typedef struct { int *v; int n; } Set;
static Set *sets; static int nsets, capsets; static int *shash; static size_t shcap;
static uint64_t sethash(const int *v, int n) { uint64_t h = 1469598103934665603ULL; for (int i = 0; i < n; i++) { h ^= (uint64_t)v[i]; h *= 1099511628211ULL; } return h ^ n; }
static int cmpint(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; return (x > y) - (x < y); }
static int setid(int *v, int n) {
    qsort(v, n, sizeof(int), cmpint); int m = 0; for (int i = 0; i < n; i++) if (!m || v[m - 1] != v[i]) v[m++] = v[i]; n = m;
    if (2 * (nsets + 1) > (int)shcap) {
        size_t nc = shcap ? 2 * shcap : 1 << 12; free(shash); shash = malloc(nc * sizeof(int)); for (size_t i = 0; i < nc; i++) shash[i] = -1; shcap = nc;
        for (int s = 0; s < nsets; s++) { size_t h = sethash(sets[s].v, sets[s].n) & (shcap - 1); while (shash[h] >= 0) h = (h + 1) & (shcap - 1); shash[h] = s; }
    }
    size_t h = sethash(v, n) & (shcap - 1);
    while (shash[h] >= 0) { Set *S = &sets[shash[h]]; if (S->n == n && !memcmp(S->v, v, n * sizeof(int))) return shash[h]; h = (h + 1) & (shcap - 1); }
    if (nsets == capsets) { capsets = capsets ? 2 * capsets : 1024; sets = realloc(sets, capsets * sizeof(Set)); }
    sets[nsets].v = malloc((n ? n : 1) * sizeof(int)); memcpy(sets[nsets].v, v, n * sizeof(int)); sets[nsets].n = n; shash[h] = nsets;
    return nsets++;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agE_pds SPEC OUTFILE  (env LWIN, START_T)\n"); return 2; }
    const char *spec = argv[1];
    if (strlen(spec) != 41) { fprintf(stderr, "bad SPEC (need 41 characters)\n"); return 2; }
    for (int i = 0; i < 41; i++) { char ch = spec[i]; int k = i % 7; if (k == 6 ? ch != (i == 41 ? 0 : 0x5f) : k == 0 || k == 3 ? !(ch == 0x30 || ch == 0x31 || ch == 0x2d) : k == 1 || k == 4 ? !(ch == 0x4c || ch == 0x52 || ch == 0x2d) : !((ch >= 0x41 && ch <= 0x46) || ch == 0x2d)) { fprintf(stderr, "bad SPEC at %d\n", i); return 2; } }
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
    }
    k = getenv("LWIN") ? atoi(getenv("LWIN")) : 0; nl = 1 << k;
    if (getenv("LFILE")) {   /* left DFA: "n" then n lines "d0 d1"; state 0 = start, must loop on 0 */
        FILE *F = fopen(getenv("LFILE"), "r"); if (!F || fscanf(F, "%d", &nl) != 1) return 2;
        ldfa = malloc(sizeof(int[2]) * nl); for (int i = 0; i < nl; i++) if (fscanf(F, "%d %d", &ldfa[i][0], &ldfa[i][1]) != 2) return 2;
        if (ldfa[0][0] != 0) { fprintf(stderr, "LFILE: start must loop on 0\n"); return 2; }
    }
    if (getenv("LREGEX")) {   /* left side restricted to prefixes of a tape_regex.py language (read from the far end) */
        FILE *F = fopen(getenv("LREGEX"), "r"); if (!F || fscanf(F, "%d", &nl) != 1) return 2;
        static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) return 2;
        char *acc = calloc(nl, 1); { char *p = line; for (;;) { char *e; long v = strtol(p, &e, 10); if (e == p) break; acc[v] = 1; p = e; } }
        ldfa = malloc(sizeof(int[2]) * nl); for (int i = 0; i < nl; i++) if (fscanf(F, "%d %d", &ldfa[i][0], &ldfa[i][1]) != 2) return 2;
        ldead = calloc(nl, 1); char *live = calloc(nl, 1); memcpy(live, acc, nl);
        for (int ch = 1; ch;) { ch = 0; for (int i = 0; i < nl; i++) if (!live[i] && (live[ldfa[i][0]] || live[ldfa[i][1]])) live[i] = ch = 1; }
        for (int i = 0; i < nl; i++) ldead[i] = !live[i];
        if (ldfa[0][0] != 0) { fprintf(stderr, "LREGEX: start must loop on 0\n"); return 2; }
    }
    predv = calloc(nl, sizeof(int *)); predn = calloc(nl, sizeof(int));
    for (int l1 = 0; l1 < nl; l1++) for (int x1 = 0; x1 < 2; x1++) { int l = lw(l1, x1); predv[l] = realloc(predv[l], (predn[l] + 1) * sizeof(int)); predv[l][predn[l]++] = l1 * 2 + x1; }
    NC = nl * 12;
    long long startT = getenv("START_T") ? atoll(getenv("START_T")) : 0;
    /* initial configuration */
    int c0; unsigned char *vinit = NULL; long vn = 0;
    {
        long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
        for (long long i = 0; i < startT; i++) {
            int b = tp[p]; if (HL[st][b]) { printf("HALTS before START_T\n"); return 1; }
            tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b];
            if (p < lo) lo = p;
            if (p > hi) hi = p;
        }
        int l = 0; for (long u = lo; u < p; u++) l = lw(l, tp[u]);
        long b = hi; while (b > p && !tp[b]) b--;
        vn = b - p; vinit = malloc(vn + 1); for (long i = 0; i < vn; i++) vinit[i] = tp[p + 1 + i];
        c0 = CTRL(l, st, tp[p]); free(tp);
    }
    QF = 3 * NC; NQ = QF + 1 + (int)vn;
    out = calloc(NQ, sizeof(Adj)); epsin = calloc(NQ, sizeof(List));
    /* initial automaton: c0 -v1-> s1 -v2-> ... -B-> QF (chain states QF+1..) ; rel gets non-control transitions */
    {
        int prev = c0;
        for (long i = 0; i < vn; i++) { int nxt = QF + 1 + (int)i; if (prev == c0) push_trans(prev, vinit[i], nxt); else addrel(prev, vinit[i], nxt); prev = nxt; }
        if (prev == c0) push_trans(prev, 2, QF); else addrel(prev, 2, QF);
    }
    size_t maxrel = getenv("MAXREL") ? (size_t)atoll(getenv("MAXREL")) : 200000000;
    while (wlh < wlt) {
        Tr t = wl[wlh++];
        if (wlh > (1u << 24) && wlh * 2 > wlt) { memmove(wl, wl + wlh, (wlt - wlh) * sizeof(Tr)); wlt -= wlh; wlh = 0; }
        if (!addrel(t.from, t.sym, t.to)) continue;
        if (hcount > maxrel) { printf("TOOBIG rel=%zu\n", hcount); return 1; }
        if (t.sym != 3) rules(t.from, t.sym, t.to);
        else for (int i = 0; i < out[t.to].n; i++) push_trans(t.from, out[t.to].sym[i], out[t.to].to[i]);
    }
    /* reachable controls and halting */
    int halt = 0;
    for (int c = 0; c < NC; c++) if (out[c].n) { int x = c & 1, f = (c >> 1) % 6; if (HL[f][x]) { halt = 1; if (getenv("WITNESS")) printf("  reachable halting control: l=%d %c%d\n", c / 12, 'A' + f, x); } }
    if (halt) { printf("HALTREACH rel=%zu leaks=%zu\n", hcount, leaks); return 1; }
    /* Z0: states from which 0* B reaches QF */
    char *z0 = calloc(NQ, 1);
    for (int ch = 1; ch;) { ch = 0; for (int q = 0; q < NQ; q++) if (!z0[q]) for (int i = 0; i < out[q].n; i++) { int s = out[q].sym[i], t = out[q].to[i]; if ((s == 2 && t == QF) || ((s == 0 || s == 3) && z0[t])) { z0[q] = 1; ch = 1; break; } } }
    /* DFA: states 0..nl-1 = left windows; then right-part states (set id, flag); then a dead state */
    int *buf = malloc(sizeof(int) * (size_t)NQ * 2 + 16);
    #define CLOSE(n_) do { for (int i_ = 0; i_ < (n_); i_++) { int q_ = buf[i_]; for (int j_ = 0; j_ < out[q_].n; j_++) if (out[q_].sym[j_] == 3) buf[(n_)++] = out[q_].to[j_]; } } while (0)
    /* right-part states as pairs; enumerate by BFS */
    int cap = 1 << 16, nr = 0; int *rs = malloc(cap * sizeof(int)), *rf = malloc(cap * sizeof(int)); int (*rd)[2] = malloc(cap * sizeof(int[2]));
    int *pidx = NULL; size_t pcap = 0;   /* map (set, flag) -> right state */
    #define PAIRID(s_, f_, out_) do { size_t kk_ = 2 * (size_t)(s_) + (f_); if (kk_ >= pcap) { size_t nc_ = pcap ? pcap : 1024; while (nc_ <= kk_) nc_ *= 2; pidx = realloc(pidx, nc_ * sizeof(int)); for (size_t i_ = pcap; i_ < nc_; i_++) pidx[i_] = -1; pcap = nc_; } \
        if (pidx[kk_] < 0) { if (nr == cap) { cap *= 2; rs = realloc(rs, cap * sizeof(int)); rf = realloc(rf, cap * sizeof(int)); rd = realloc(rd, cap * sizeof(int[2])); } rs[nr] = (s_); rf[nr] = (f_); pidx[kk_] = nr++; } (out_) = pidx[kk_]; } while (0)
    int (*headto)[12] = malloc(sizeof(int[12]) * nl);
    for (int l = 0; l < nl; l++) for (int h = 0; h < 12; h++) {
        int n = 0; buf[n++] = CTRL(l, h / 2, h % 2); CLOSE(n);
        int fl = 0; for (int i = 0; i < n; i++) if (z0[buf[i]]) fl = 1;
        int sid = setid(buf, n); int r; PAIRID(sid, fl, r); headto[l][h] = r;
    }
    for (int r = 0; r < nr; r++) {
        if (nr > 60000) { printf("TOOBIG dfa\n"); return 1; }
        for (int x = 0; x < 2; x++) {
            Set *S = &sets[rs[r]]; int n = 0;
            for (int i = 0; i < S->n; i++) { int q = S->v[i]; for (int j = 0; j < out[q].n; j++) if (out[q].sym[j] == x) buf[n++] = out[q].to[j]; }
            CLOSE(n);
            int fl = rf[r]; if (x == 1) { fl = 0; for (int i = 0; i < n; i++) if (z0[buf[i]]) fl = 1; }
            int sid = setid(buf, n); int r2; PAIRID(sid, fl, r2); rd[r][x] = r2;
        }
    }
    int dead = nl + nr, n = nl + nr + 1;
    FILE *O = fopen(argv[2], "w");
    fprintf(O, "%s\n%d\n", spec, n); if (startT) fprintf(O, "START %lld\n", startT);
    for (int l = 0; l < nl; l++) { fprintf(O, "0 %d %d", lw(l, 0), lw(l, 1)); for (int h = 0; h < 12; h++) fprintf(O, " %d", nl + headto[l][h]); fprintf(O, "\n"); }
    for (int r = 0; r < nr; r++) { fprintf(O, "%d %d %d", rf[r], nl + rd[r][0], nl + rd[r][1]); for (int h = 0; h < 12; h++) fprintf(O, " %d", dead); fprintf(O, "\n"); }
    fprintf(O, "0"); for (int a = 0; a < NL; a++) fprintf(O, " %d", dead); fprintf(O, "\n"); fclose(O);
    printf("FOUND n=%d rel=%zu sets=%d leaks=%zu\n", n, hcount, nsets, leaks);
    return 0;
}
