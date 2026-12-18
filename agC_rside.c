/* agC_rside.c (agent C, 2026-12-18): side automata for cert_search2 FILE mode, learned at the level of RUNS.
 * Left side u (from the first 1 to the cell left of the head, read left to right) and right side v (from the last 1
 * to the cell right of the head, read right to left) become token sequences: run tokens (symbol, length class with
 * 1..5 exact and >= 6 by length mod 10).  Distinct sequences seen in [T0,T1) -> prefix tree -> k-tails (+ the last
 * HIST tokens) -> deterministic; missing transitions -> one sink.  Expanded to a bit DFA: state = (token state,
 * current run symbol, run counter); the start loops on 0.  Only a guess for the abstraction: cert_search2 + cert_check decide.
 *   ./agC_rside SPEC T0 T1 K HIST LFILE RFILE [STRIDE] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define NT 30
typedef struct { int nn, ncap, *ends; size_t ehs, nedges; uint64_t *ekey; int *eval; uint64_t *seen; size_t SH; long nseq; } Tr;
static int child(Tr *t, int q, int k_) { uint64_t k = ((uint64_t)q << 6 | k_) + 1; size_t s = (k * 0x9e3779b97f4a7c15ULL) >> 20 & (t->ehs - 1);
    while (t->ekey[s]) { if (t->ekey[s] == k) return t->eval[s]; s = (s + 1) & (t->ehs - 1); } return -1; }
static void setchild(Tr *t, int q, int k_, int c) { uint64_t k = ((uint64_t)q << 6 | k_) + 1; size_t s = (k * 0x9e3779b97f4a7c15ULL) >> 20 & (t->ehs - 1);
    while (t->ekey[s]) s = (s + 1) & (t->ehs - 1); t->ekey[s] = k; t->eval[s] = c; t->nedges++; }
static int newnode(Tr *t) { if (t->nn == t->ncap) { t->ncap = t->ncap ? 2 * t->ncap : 1 << 16; t->ends = realloc(t->ends, t->ncap * sizeof(int)); } t->ends[t->nn] = 0; return t->nn++; }
static void tinit(Tr *t) { memset(t, 0, sizeof *t); t->ehs = 1 << 25; t->ekey = calloc(t->ehs, 8); t->eval = malloc(t->ehs * sizeof(int)); t->SH = 1 << 23; t->seen = calloc(t->SH, 8); newnode(t); }
static int add(Tr *t, const int *tok, int n) {
    uint64_t h = 1469598103934665603ULL; for (int j = 0; j < n; j++) h = (h ^ (tok[j] + 1)) * 1099511628211ULL; h |= 1;
    size_t s = h & (t->SH - 1); while (t->seen[s]) { if (t->seen[s] == h) return 0; s = (s + 1) & (t->SH - 1); }
    t->seen[s] = h; t->nseq++; int q = 0; for (int j = 0; j < n; j++) { int c = child(t, q, tok[j]); if (c < 0) { c = newnode(t); setchild(t, q, tok[j], c); } q = c; } t->ends[q] = 1;
    if (t->nseq > (long)(t->SH / 2) || t->nedges > t->ehs / 2) { fprintf(stderr, "too many\n"); exit(1); } return 1; }
static int *uf; static int find(int x) { while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; } return x; }
static int unite(int a, int b) { a = find(a); b = find(b); if (a == b) return 0; if (a > b) { int t = a; a = b; b = t; } uf[b] = a; return 1; }
static int cls(long L) { return L <= 5 ? (int)L - 1 : 5 + (int)(L % 10); }
static void learn(Tr *t, int K, int LH, const char *out) {
    int nn = t->nn; int *ec = calloc(nn + 1, sizeof(int)); for (size_t s = 0; s < t->ehs; s++) if (t->ekey[s]) ec[((t->ekey[s] - 1) >> 6) + 1]++;
    for (int i = 0; i < nn; i++) ec[i + 1] += ec[i];
    int *et = malloc(sizeof(int) * t->nedges), *ech = malloc(sizeof(int) * t->nedges), *fill = calloc(nn, sizeof(int));
    for (size_t s = 0; s < t->ehs; s++) if (t->ekey[s]) { int q = (t->ekey[s] - 1) >> 6; int k = ec[q] + fill[q]++; et[k] = (t->ekey[s] - 1) & 63; ech[k] = t->eval[s]; }
    for (int i = 0; i < nn; i++) for (int a = ec[i] + 1; a < ec[i + 1]; a++) for (int b = a; b > ec[i] && et[b - 1] > et[b]; b--) { int x = et[b]; et[b] = et[b - 1]; et[b - 1] = x; x = ech[b]; ech[b] = ech[b - 1]; ech[b - 1] = x; }
    uint64_t *sig = malloc(8 * nn), *ns = malloc(8 * nn);
    for (int i = 0; i < nn; i++) sig[i] = t->ends[i] ? 0x9e3779b97f4a7c15ULL : 0x632be59bd9b4e019ULL;
    for (int k = 0; k < K; k++) { for (int i = 0; i < nn; i++) { uint64_t h = t->ends[i] ? 7 : 3; for (int e = ec[i]; e < ec[i + 1]; e++) h = (h * 1099511628211ULL) ^ ((uint64_t)(et[e] + 1) * 0x100000001b3ULL) ^ (sig[ech[e]] * 31); ns[i] = h ^ (h >> 29); } uint64_t *x = sig; sig = ns; ns = x; }
    if (LH > 0) { uint64_t *hist = calloc(nn, 8); int *qq = malloc(sizeof(int) * nn), qh = 0, qt = 0; qq[qt++] = 0; uint64_t mask = LH >= 10 ? ~0ULL : ((1ULL << (6 * LH)) - 1);
        while (qh < qt) { int i = qq[qh++]; for (int e = ec[i]; e < ec[i + 1]; e++) { int c = ech[e]; hist[c] = ((hist[i] << 6) | (uint64_t)(et[e] + 1)) & mask; qq[qt++] = c; } }
        for (int i = 0; i < nn; i++) sig[i] = (sig[i] * 0x100000001b3ULL) ^ (hist[i] * 0x9e3779b97f4a7c15ULL) ^ (hist[i] >> 11); free(hist); free(qq); }
    uf = malloc(sizeof(int) * nn); for (int i = 0; i < nn; i++) uf[i] = i;
    { size_t HS = 1; while (HS < (size_t)nn * 2) HS <<= 1; int *ht = malloc(sizeof(int) * HS); memset(ht, -1, sizeof(int) * HS);
      for (int i = 1; i < nn; i++) { size_t s = sig[i] & (HS - 1); for (;;) { if (ht[s] < 0) { ht[s] = i; break; } if (sig[ht[s]] == sig[i]) { unite(ht[s], i); break; } s = (s + 1) & (HS - 1); } } free(ht); }
    int *rep = malloc(sizeof(int) * (size_t)nn * NT);
    for (int changed = 1; changed;) { changed = 0; for (size_t z = 0; z < (size_t)nn * NT; z++) rep[z] = -1;
        for (int i = 0; i < nn; i++) { int c = find(i); for (int e = ec[i]; e < ec[i + 1]; e++) { size_t z = (size_t)c * NT + et[e]; if (rep[z] < 0) rep[z] = find(ech[e]); else if (find(rep[z]) != find(ech[e])) { unite(rep[z], ech[e]); changed = 1; } } } }
    int *id = malloc(sizeof(int) * nn), m = 0; for (int i = 0; i < nn; i++) id[i] = -1; id[find(0)] = m++;
    for (int i = 0; i < nn; i++) if (id[find(i)] < 0) id[find(i)] = m++;
    int SINK = m++; int (*D)[NT] = malloc(sizeof(int[NT]) * m); for (int q = 0; q < m; q++) for (int k = 0; k < NT; k++) D[q][k] = SINK;
    for (int i = 0; i < nn; i++) { int c = id[find(i)]; for (int e = ec[i]; e < ec[i + 1]; e++) D[c][et[e]] = id[find(ech[e])]; }
    /* bit DFA, reachable part from (0,2,0) */
#define BID(q, s, c) (((q) * 3 + (s)) * 16 + (c))
    int NB = m * 48; int *rid = malloc(sizeof(int) * NB), *ord = malloc(sizeof(int) * NB), nr = 0; for (int i = 0; i < NB; i++) rid[i] = -1;
    int (*B)[2] = malloc(sizeof(int[2]) * NB);
    for (int q = 0; q < m; q++) for (int s = 0; s < 3; s++) for (int c = 0; c < 16; c++) { int me = BID(q, s, c); int tc = s < 2 && c ? (c <= 5 ? c - 1 : 5 + (c - 6)) : 0;
        for (int x = 0; x < 2; x++) { int to;
            if (s == 2) to = (x == 0) ? (q == 0 ? BID(0, 2, 0) : BID(q, 0, 1)) : BID(q, 1, 1);
            else if (x == s) { int nc = c < 5 ? c + 1 : (c == 5 ? 6 + 6 : 6 + ((c - 6) + 1) % 10); to = BID(q, s, nc); }
            else to = BID(D[q][s * 15 + tc], x, 1);
            B[me][x] = to; } }
    int st0 = BID(0, 2, 0); rid[st0] = nr; ord[nr++] = st0;
    for (int h = 0; h < nr; h++) for (int x = 0; x < 2; x++) { int r = B[ord[h]][x]; if (rid[r] < 0) { rid[r] = nr; ord[nr++] = r; } }
    FILE *F = fopen(out, "w"); fprintf(F, "%d\n", nr); for (int i = 0; i < nr; i++) fprintf(F, "%d %d\n", rid[B[ord[i]][0]], rid[B[ord[i]][1]]); fclose(F);
    fprintf(stderr, "%s: %ld sequences, trie %d, tokens %d states, bit DFA %d states\n", out, t->nseq, nn, m, nr);
    free(ec); free(et); free(ech); free(fill); free(sig); free(ns); free(uf); free(rep); free(id); free(D); free(rid); free(ord); free(B);
}
int main(int argc, char **argv) {
    const char *spec = argv[1]; long long T0 = atoll(argv[2]), T1 = atoll(argv[3]); int K = atoi(argv[4]), LH = atoi(argv[5]); long stride = argc > 8 ? atol(argv[8]) : 1;
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *s = spec + 7 * f + 3 * b; H[f][b] = s[0] == '-'; if (!H[f][b]) { W[f][b] = s[0] - '0'; M[f][b] = s[1] == 'R' ? 1 : -1; X[f][b] = s[2] - 'A'; } }
    static Tr L, R; tinit(&L); tinit(&R);
    long S = 1 << 20; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0; int tok[8192];
    for (long long i = 0; i < T1; i++) {
        if (i >= T0 && (i - T0) % stride == 0) {
            long a = lo; while (a < p && !tp[a]) a++; long b = hi; while (b > p && !tp[b]) b--; int n = 0;
            for (long u = a; u < p;) { long e = u; while (e < p && tp[e] == tp[u]) e++; tok[n++] = tp[u] * 15 + cls(e - u); u = e; }
            add(&L, tok, n); n = 0;
            for (long u = b; u > p;) { long e = u; while (e > p && tp[e] == tp[u]) e--; tok[n++] = tp[u] * 15 + cls(u - e); u = e; }
            add(&R, tok, n);
        }
        int x = tp[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        tp[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    learn(&L, K, LH, argv[6]); learn(&R, K, LH, argv[7]); return 0;
}
