/* agH_gen.c (2026-12-18, bear, agent H): build a rule_check certificate of FORMs with DFA contexts by an
 * abstract search.  A node is a form   q @SL Lwin | Rwin @SR   (windows of concrete cells, at most K on the
 * left and K+1 on the right, the head reads Rwin[0]).  From a node:
 *   Rwin empty                        -> SPLIT R   (children: Rwin = b, SR' = delta(SR, b))
 *   head moves left with Lwin empty   -> SPLIT L
 *   otherwise                         -> GO: run the machine on the window (C) until the head leaves it to the
 *                                        right or must move left past it; then push the window cells beyond the
 *                                        bound into the contexts (SL' = states whose action on the pushed word
 *                                        lands in SL; every state of SL must have such a predecessor) -> TO node.
 * A node whose set reaches no accepting state is EMPTY.  The output is checked by rule_check (nothing here is
 * trusted).   The machine is stepped only here, in C.
 *
 *   ./agH_gen SPEC DFAFILE K START SL SR OUTFILE [MAXNODES]
 *   DFAFILE: n, then n rows "acc d0 d1" (read AWAY from the head; one DFA, both sides use it).
 *   SL, SR: comma lists of states for the INIT form's contexts (the cells beyond the windows at START).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int nq, acc[256], dd[256][2], live[256];
typedef struct { unsigned long long w[4]; } Set;
static int sin_(const Set *s, int q) { return s->w[q >> 6] >> (q & 63) & 1; }
static void sadd(Set *s, int q) { s->w[q >> 6] |= 1ULL << (q & 63); }
typedef struct { int st; char L[64], R[64]; int nl, nr; Set SL, SR; int par; char how[200]; int kind; char just[4096]; } Node;
static Node *nodes; static int nn, maxn = 512, K;

static int setlive(const Set *s) { for (int q = 0; q < nq; q++) if (sin_(s, q) && live[q]) return 1; return 0; }
static int find(const Node *x) {
    for (int i = 0; i < nn; i++) {
        const Node *y = &nodes[i];
        if (y->st == x->st && y->nl == x->nl && y->nr == x->nr && !memcmp(y->L, x->L, x->nl) && !memcmp(y->R, x->R, x->nr) &&
            !memcmp(&y->SL, &x->SL, sizeof(Set)) && !memcmp(&y->SR, &x->SR, sizeof(Set))) return i;
    }
    return -1;
}
static int add(Node *x, int par, const char *how) {
    int i = find(x); if (i >= 0) return i;
    if (nn == maxn) { fprintf(stderr, "too many nodes (%d)\n", maxn); return -2; }
    x->par = par; snprintf(x->how, sizeof x->how, "%s", how); x->kind = 0; x->just[0] = 0;
    nodes[nn] = *x; return nn++;
}
static void pset(FILE *f, const Set *s) { int any = 0; for (int q = 0; q < nq; q++) if (sin_(s, q)) { fprintf(f, "%s%d", any ? "," : "", q); any = 1; } }
static void pnode(FILE *f, const Node *x) {
    fprintf(f, "%c @", 'A' + x->st); pset(f, &x->SL);
    for (int i = 0; i < x->nl; i++) fprintf(f, " %d", x->L[i]);
    fprintf(f, " |");
    for (int i = 0; i < x->nr; i++) fprintf(f, " %d", x->R[i]);
    fprintf(f, " @"); pset(f, &x->SR);
}
static void path(int i) { if (i < 0) return; path(nodes[i].par); printf("  N%d [%s]: ", i, nodes[i].how); pnode(stdout, &nodes[i]); printf("\n"); }
/* C(s) inside union of C(b), b in B ? (acc2 = zero-saturated acceptance; subset construction) */
static int acc2[256];
typedef struct { int a; Set B; } Pr;
static int incl(int a0, const Set *B0) {
    static Pr *st = 0; static int cap = 0; int n = 0;
    if (!cap) { cap = 1 << 16; st = malloc(sizeof(Pr) * cap); }
    st[n].a = a0; st[n].B = *B0; n++;
    for (int i = 0; i < n; i++) {
        Pr p = st[i]; int any = 0; for (int q = 0; q < nq; q++) if (sin_(&p.B, q) && acc2[q]) any = 1;
        if (acc2[p.a] && !any) return 0;
        if (!live[p.a]) continue;
        for (int b = 0; b < 2; b++) {
            Pr r; r.a = dd[p.a][b]; memset(&r.B, 0, sizeof r.B);
            for (int q = 0; q < nq; q++) if (sin_(&p.B, q)) sadd(&r.B, dd[q][b]);
            int seen = 0; for (int j = 0; j < n && !seen; j++) if (st[j].a == r.a && !memcmp(&st[j].B, &r.B, sizeof(Set))) seen = 1;
            if (!seen) { if (n == cap) return 0; st[n++] = r; }
        }
    }
    return 1;
}
static int nlst = 256;
static double lsz[256];   /* language size: accepted words of length 24 (0-saturated) */
static void sizes(void) { double a[256], b[256]; for (int q = 0; q < nq; q++) a[q] = acc2[q];
    for (int L = 0; L < 24; L++) { for (int q = 0; q < nq; q++) b[q] = a[dd[q][0]] + a[dd[q][1]]; memcpy(a, b, sizeof a); }
    for (int q = 0; q < nq; q++) lsz[q] = a[q]; }
static int cover(const Set *S, const Set *img) { for (int q = 0; q < nq; q++) if (sin_(S, q) && !sin_(img, q) && !incl(q, img)) return q; return -1; }
/* push the word X (listed from the head outward) onto contexts in S: choose T with C(S) inside U C(t.X);
   start from T = { t : C(t.X) inside C(S) }, then drop states greedily while it still covers */
static int pushw(const Set *S, const char *X, int nx, Set *T) {
    memset(T, 0, sizeof *T); int f[256];
    for (int t = 0; t < nq; t++) { int s = t; for (int i = 0; i < nx; i++) s = dd[s][(int)X[i]]; f[t] = s; }
    for (int t = 0; t < nq; t++) if (live[f[t]] && (sin_(S, f[t]) || incl(f[t], S))) sadd(T, t);
    Set img; memset(&img, 0, sizeof img); for (int t = 0; t < nq; t++) if (sin_(T, t)) sadd(&img, f[t]);
    int bad = cover(S, &img);
    if (bad >= 0) {   /* fall back: also states whose language is larger (less precise) */
        if (getenv("STRICT")) return bad;
        int sd = 0; for (int q = 0; q < nq; q++) if (sin_(S, q)) sd = q >= nlst;
        for (int t = 0; t < nq; t++) if (live[f[t]] && (t >= nlst) == sd) sadd(T, t);
        memset(&img, 0, sizeof img); for (int t = 0; t < nq; t++) if (sin_(T, t)) sadd(&img, f[t]);
        bad = cover(S, &img); if (bad >= 0) return bad;
        if (getenv("VERB")) fprintf(stderr, "imprecise push\n");
    }
    int ord[256]; for (int i = 0; i < nq; i++) ord[i] = i;
    for (int i = 0; i < nq; i++) for (int j = i + 1; j < nq; j++) if (lsz[ord[j]] > lsz[ord[i]]) { int z = ord[i]; ord[i] = ord[j]; ord[j] = z; }
    for (int oi = 0; oi < nq; oi++) { int t = ord[oi]; if (!sin_(T, t)) continue;
        Set T2 = *T; T2.w[t >> 6] &= ~(1ULL << (t & 63));
        Set im2; memset(&im2, 0, sizeof im2); for (int u = 0; u < nq; u++) if (sin_(&T2, u)) sadd(&im2, f[u]);
        int any = 0; for (int q = 0; q < nq; q++) if (sin_(&T2, q)) any = 1;
        if (any && cover(S, &im2) < 0) *T = T2;
    }
    return -1;
}
int main(int argc, char **argv) {
    if (argc < 8) { fprintf(stderr, "usage\n"); return 2; }
    const char *spec = argv[1]; K = atoi(argv[3]); long long START = atoll(argv[4]);
    if (argc > 8) maxn = atoi(argv[8]);
    nodes = calloc(maxn + 1, sizeof(Node));
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) {
        const char *f = spec + s * 7 + 3 * b; HL[s][b] = f[0] == '-';
        W[s][b] = HL[s][b] ? 0 : f[0] - '0'; MV[s][b] = f[1] == 'R' ? 1 : -1; NX[s][b] = HL[s][b] ? 0 : f[2] - 'A';
    }
    FILE *df = fopen(argv[2], "r"); if (!df || fscanf(df, "%d", &nq) != 1) { fprintf(stderr, "dfa\n"); return 2; }
    for (int q = 0; q < nq; q++) if (fscanf(df, "%d %d %d", &acc[q], &dd[q][0], &dd[q][1]) != 3) { fprintf(stderr, "dfa row\n"); return 2; }
    fclose(df);
    for (int q = 0; q < nq; q++) live[q] = acc[q];
    for (int q = 0; q < nq; q++) { int s2 = q; acc2[q] = 0; for (int k = 0; k <= nq; k++) { if (acc[s2]) acc2[q] = 1; s2 = dd[s2][0]; } }
    sizes(); if (getenv("LSTATES")) nlst = atoi(getenv("LSTATES"));
    for (int ch = 1; ch;) { ch = 0; for (int q = 0; q < nq; q++) if (!live[q] && (live[dd[q][0]] || live[dd[q][1]])) live[q] = ch = 1; }
    Set SL0, SR0; memset(&SL0, 0, sizeof SL0); memset(&SR0, 0, sizeof SR0);
    int ordL[256], nol = 0, ordR[256], nor = 0;
    for (char *p = strtok(argv[5], ","); p; p = strtok(0, ",")) { sadd(&SL0, atoi(p)); ordL[nol++] = atoi(p); }
    for (char *p = strtok(argv[6], ","); p; p = strtok(0, ",")) { sadd(&SR0, atoi(p)); ordR[nor++] = atoi(p); }
    /* the configuration after START */
    long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i < START; i++) {
        int b = tp[p]; if (HL[st][b]) { printf("halts at %lld\n", i); return 1; }
        tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    Node x; memset(&x, 0, sizeof x); x.st = st;
    long l0 = p - K; if (l0 < lo) l0 = lo;
    for (long u = l0; u < p; u++) x.L[x.nl++] = tp[u];
    long r1 = p + K; if (r1 > hi) r1 = hi;
    for (long u = p; u <= r1; u++) x.R[x.nr++] = tp[u];
    x.SL = SL0; x.SR = SR0;
    if (getenv("KGRAM")) {   /* agH_learn KGRAM numbering: the state is the k-1 window cells next to the context */
        int k = atoi(getenv("KGRAM")), n1 = 1 << (k - 1); unsigned bl = 0, br = 0;
        if (x.nl < k - 1 || x.nr < k - 1) { printf("window shorter than k-1\n"); return 1; }
        for (int j = x.nl - 1; j >= x.nl - (k - 1); j--) bl = (bl << 1) | x.L[x.nl - 1 - (x.nl - 1 - j)];
        bl = 0; for (int j = 0; j < k - 1; j++) bl = (bl << 1) | x.L[x.nl - 1 - (x.nl - (k - 1)) - j + 0 * j];
        /* reading outward from the head the window L cells are L[nl-1], ..., L[0]; the last k-1 read are L[k-2] .. L[0] */
        bl = 0; for (int j = k - 2; j >= 0; j--) bl = (bl << 1) | x.L[j];
        br = 0; for (int j = x.nr - (k - 1); j < x.nr; j++) br = (br << 1) | x.R[j];
        memset(&SL0, 0, sizeof SL0); memset(&SR0, 0, sizeof SR0); sadd(&SL0, 1 + bl); sadd(&SR0, 1 + n1 + br); x.SL = SL0; x.SR = SR0;
    }
    /* "auto" sets: the first state (from the listed ones) that accepts the actual context */
    if (getenv("AUTOSET")) { Set a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b); int fa = 0, fb = 0;
      for (int i = 0; i < nol && !fa; i++) { int q = ordL[i], s = q; for (long u = l0 - 1; u >= lo; u--) s = dd[s][tp[u]]; if (acc2[s]) { sadd(&a, q); fa = 1; } }
      for (int i = 0; i < nor && !fb; i++) { int q = ordR[i], s = q; for (long u = r1 + 1; u <= hi; u++) s = dd[s][tp[u]]; if (acc2[s]) { sadd(&b, q); fb = 1; } }
      SL0 = a; SR0 = b; x.SL = a; x.SR = b; }
    /* do the contexts at START lie in C(SL), C(SR)? (blank beyond) */
    { int okL = 0, okR = 0;
      for (int q = 0; q < nq; q++) if (sin_(&SL0, q)) { int s = q; for (long u = l0 - 1; u >= lo; u--) s = dd[s][tp[u]]; if (acc2[s]) okL = 1; }
      for (int q = 0; q < nq; q++) if (sin_(&SR0, q)) { int s = q; for (long u = r1 + 1; u <= hi; u++) s = dd[s][tp[u]]; if (acc2[s]) okR = 1; }
      if (!okL || !okR) { printf("INIT contexts not in the given sets (L %d R %d)\n", okL, okR); return 1; } }
    add(&x, -1, "init");
    int fail = 0;
    for (int i = 0; i < nn && !fail; i++) {
        Node c = nodes[i]; char *J = nodes[i].just;
        if (!setlive(&c.SL) || !setlive(&c.SR)) { strcpy(J, "EMPTY"); continue; }
        if (c.nr == 0) {   /* SPLIT R */
            int ch[2];
            for (int b = 0; b < 2; b++) {
                Node y = c; y.R[0] = b; y.nr = 1; memset(&y.SR, 0, sizeof y.SR);
                for (int q = 0; q < nq; q++) if (sin_(&c.SR, q)) sadd(&y.SR, dd[q][b]);
                ch[b] = add(&y, i, b ? "splitR1" : "splitR0"); if (ch[b] == -2) { fail = 1; break; }
            }
            if (!fail) sprintf(J, "SPLIT R N%d N%d", ch[0], ch[1]);
            continue;
        }
        if (c.nl == 0 && !HL[c.st][(int)c.R[0]] && MV[c.st][(int)c.R[0]] < 0) {   /* SPLIT L */
            int ch[2];
            for (int b = 0; b < 2; b++) {
                Node y = c; y.L[0] = b; y.nl = 1; memset(&y.SL, 0, sizeof y.SL);
                for (int q = 0; q < nq; q++) if (sin_(&c.SL, q)) sadd(&y.SL, dd[q][b]);
                ch[b] = add(&y, i, b ? "splitL1" : "splitL0"); if (ch[b] == -2) { fail = 1; break; }
            }
            if (!fail) sprintf(J, "SPLIT L N%d N%d", ch[0], ch[1]);
            continue;
        }
        /* GO: run on the window */
        char T[400]; int n = 0; for (int j = 0; j < c.nl; j++) T[n++] = c.L[j];
        int h = n; for (int j = 0; j < c.nr; j++) T[n++] = c.R[j];
        int q = c.st; long k = 0;
        for (;;) {
            if (h >= n) break;                                   /* left the window to the right */
            int b = T[h];
            if (HL[q][b]) { printf("HALT reached from node N%d (state %c reads %d)\n", i, 'A' + q, b); path(i); fail = 1; break; }
            if (MV[q][b] < 0 && h == 0) break;                   /* must move left past the window */
            T[h] = W[q][b]; h += MV[q][b]; q = NX[q][b]; k++;
            if (k > 1000000) { printf("loop inside the window at N%d\n", i); fail = 1; break; }
            if (h > 300) { printf("window too long\n"); fail = 1; break; }
        }
        if (fail) break;
        Node y; memset(&y, 0, sizeof y); y.st = q;
        /* left part T[0..h-1], right part T[h..n-1] */
        int nl = h, nr = n - h;
        int pl = nl > K ? nl - K : 0, pr = nr > K + 1 ? nr - (K + 1) : 0;
        char X[400]; int bad;
        /* left pushed cells: T[pl-1], ..., T[0] in order outward from the head */
        for (int j = 0; j < pl; j++) X[j] = T[pl - 1 - j];
        if ((bad = pushw(&c.SL, X, pl, &y.SL)) >= 0) { printf("PUSH-L fails at N%d: state %d has no predecessor (pushed %d cells)\n", i, bad, pl); path(i); fail = 1; break; }
        for (int j = 0; j < pr; j++) X[j] = T[h + K + 1 + j];
        if ((bad = pushw(&c.SR, X, pr, &y.SR)) >= 0) { printf("PUSH-R fails at N%d: state %d has no predecessor (pushed %d cells)\n", i, bad, pr); path(i); fail = 1; break; }
        for (int j = pl; j < nl; j++) y.L[y.nl++] = T[j];
        for (int j = 0; j < nr - pr; j++) y.R[y.nr++] = T[h + j];
        int t = add(&y, i, "go"); if (t == -2) { fail = 1; break; }
        sprintf(J, "GO\nSTEP %ld\nTO N%d", k, t);
    }
    printf("nodes %d %s\n", nn, fail ? "FAILED" : "closed");
    if (fail) return 1;
    FILE *o = fopen(argv[7], "w");
    fprintf(o, "# generated by agH_gen.c (K=%d)\nSPEC %s\nDFA %d\n", K, spec, nq);
    for (int q = 0; q < nq; q++) fprintf(o, "%d %d %d\n", acc[q], dd[q][0], dd[q][1]);
    for (int i = 0; i < nn; i++) { fprintf(o, "FORM N%d\nF ", i); pnode(o, &nodes[i]); fprintf(o, "\n%s\n", nodes[i].just); }
    fprintf(o, "INIT N0 START %lld AT\n", START);
    fclose(o);
    return 0;
}
