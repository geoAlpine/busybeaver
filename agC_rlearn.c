/* agC_rlearn.c (agent C, 2026-12-18): learn a certificate from the orbit at the level of RUNS.
 * A configuration is a token sequence: the runs of the tape left of the head (from the first 1), the head letter,
 * the runs right of the head (up to the last 1).  A run token = (symbol, length class): 1..5 exact, >= 6 by length
 * mod 10 (keeps parity and mod 5).  The distinct sequences seen in steps [T0, T1) go into a prefix tree; nodes with
 * equal k-tails are merged, then merged until deterministic (missing transitions reject).  The token automaton is
 * expanded to a bit-level DFA over the 14 certificate letters (blanks at both ends allowed), minimised, and written
 * in cert_check format with "START T0".  A guess only: cert_check decides.
 *   ./agC_rlearn SPEC T0 T1 K OUT [STRIDE [HIST]]   (HIST: merge only nodes whose last HIST tokens agree)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define NT 42      /* 30 run tokens + 12 heads */
#define NL 14
static int nn, ncap; static int *ends;                  /* trie nodes */
static size_t ehs; static uint64_t *ekey; static int *eval;   /* edge hash: key = node*64+tok+1 */
static int child(int q, int t) { uint64_t k = ((uint64_t)q << 6 | t) + 1; size_t s = (k * 0x9e3779b97f4a7c15ULL) >> 20 & (ehs - 1);
    while (ekey[s]) { if (ekey[s] == k) return eval[s]; s = (s + 1) & (ehs - 1); } return -1; }
static size_t nedges;
static void setchild(int q, int t, int c) { uint64_t k = ((uint64_t)q << 6 | t) + 1; size_t s = (k * 0x9e3779b97f4a7c15ULL) >> 20 & (ehs - 1);
    while (ekey[s]) { if (ekey[s] == k) { eval[s] = c; return; } s = (s + 1) & (ehs - 1); } ekey[s] = k; eval[s] = c; nedges++; }
static int newnode(void) { if (nn == ncap) { ncap = ncap ? 2 * ncap : 1 << 16; ends = realloc(ends, ncap * sizeof(int)); } ends[nn] = 0; return nn++; }
static int *uf; static int find(int x) { while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; } return x; }
static int unite(int a, int b) { a = find(a); b = find(b); if (a == b) return 0; if (a > b) { int t = a; a = b; b = t; } uf[b] = a; return 1; }
static int cls(int L) { return L <= 5 ? L - 1 : 5 + L % 10; }
int main(int argc, char **argv) {
    const char *spec = argv[1]; long long T0 = atoll(argv[2]), T1 = atoll(argv[3]); int K = atoi(argv[4]); long stride = argc > 6 ? atol(argv[6]) : 1;
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *s = spec + 7 * f + 3 * b; H[f][b] = s[0] == '-'; if (!H[f][b]) { W[f][b] = s[0] - '0'; M[f][b] = s[1] == 'R' ? 1 : -1; X[f][b] = s[2] - 'A'; } }
    ehs = 1 << 26; ekey = calloc(ehs, 8); eval = malloc(ehs * sizeof(int)); newnode();
    size_t SH = 1 << 24; uint64_t *seen = calloc(SH, 8); long nseq = 0;
    long S = 1 << 20; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0; int tok[8192];
    for (long long i = 0; i < T1; i++) {
        if (i >= T0 && (i - T0) % stride == 0) {
            long a = lo; while (a < p && !tp[a]) a++; long b = hi; while (b > p && !tp[b]) b--;
            int n = 0;
            for (long u = a; u < p;) { long e = u; while (e < p && tp[e] == tp[u]) e++; tok[n++] = tp[u] * 15 + cls(e - u); u = e; }
            tok[n++] = 30 + 2 * st + tp[p];
            for (long u = p + 1; u <= b;) { long e = u; while (e <= b && tp[e] == tp[u]) e++; tok[n++] = tp[u] * 15 + cls(e - u); u = e; }
            uint64_t h = 1469598103934665603ULL; for (int j = 0; j < n; j++) h = (h ^ (tok[j] + 1)) * 1099511628211ULL; h |= 1;
            size_t s = h & (SH - 1); int dup = 0; while (seen[s]) { if (seen[s] == h) { dup = 1; break; } s = (s + 1) & (SH - 1); }
            if (!dup) { seen[s] = h; nseq++; int q = 0; for (int j = 0; j < n; j++) { int c = child(q, tok[j]); if (c < 0) { c = newnode(); setchild(q, tok[j], c); } q = c; } ends[q] = 1;
                if (nseq > (long)(SH / 2) || nedges > ehs / 2) { fprintf(stderr, "too many sequences\n"); return 1; } }
        }
        int x = tp[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        tp[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    /* CSR of edges */
    int *ec = calloc(nn + 1, sizeof(int)); for (size_t s = 0; s < ehs; s++) if (ekey[s]) ec[(ekey[s] - 1) >> 6]++;
    for (int i = 0; i < nn; i++) ec[i + 1] += ec[i];
    int *et = malloc(sizeof(int) * nedges), *ech = malloc(sizeof(int) * nedges); int *fill = calloc(nn, sizeof(int));
    for (int i = nn - 1; i >= 0; i--) ;
    { int *pos = malloc(sizeof(int) * (nn + 1)); pos[0] = 0; for (int i = 0; i < nn; i++) pos[i + 1] = ec[i]; /* ec is now cumulative end; start of i = ec[i-1] */
      for (int i = 0; i < nn; i++) pos[i] = i ? ec[i - 1] : 0;
      for (size_t s = 0; s < ehs; s++) if (ekey[s]) { int q = (ekey[s] - 1) >> 6, t = (ekey[s] - 1) & 63; int k = pos[q] + fill[q]++; et[k] = t; ech[k] = eval[s]; }
      for (int i = 0; i < nn; i++) { int s0 = pos[i], s1 = pos[i] + fill[i]; for (int a = s0 + 1; a < s1; a++) for (int b2 = a; b2 > s0 && et[b2 - 1] > et[b2]; b2--) { int t = et[b2]; et[b2] = et[b2 - 1]; et[b2 - 1] = t; t = ech[b2]; ech[b2] = ech[b2 - 1]; ech[b2 - 1] = t; } }
      for (int i = nn; i > 0; i--) ec[i] = ec[i - 1]; ec[0] = 0; free(pos); }
    /* k-tails */
    uint64_t *sig = malloc(8 * nn), *ns = malloc(8 * nn);
    for (int i = 0; i < nn; i++) sig[i] = ends[i] ? 0x9e3779b97f4a7c15ULL : 0x632be59bd9b4e019ULL;
    for (int k = 0; k < K; k++) { for (int i = 0; i < nn; i++) { uint64_t h = ends[i] ? 7 : 3; for (int e = ec[i]; e < ec[i + 1]; e++) h = (h * 1099511628211ULL) ^ ((uint64_t)(et[e] + 1) * 0x100000001b3ULL) ^ (sig[ech[e]] * 31); ns[i] = h ^ (h >> 29); } uint64_t *t = sig; sig = ns; ns = t; }
    { int LH = argc > 7 ? atoi(argv[7]) : 0; if (LH > 0) {
        uint64_t *hist = calloc(nn, 8); int *dep = calloc(nn, sizeof(int)); int *qq = malloc(sizeof(int) * nn), qh = 0, qt = 0; qq[qt++] = 0;
        uint64_t mask = LH >= 10 ? ~0ULL : ((1ULL << (6 * LH)) - 1);
        while (qh < qt) { int i = qq[qh++]; for (int e = ec[i]; e < ec[i + 1]; e++) { int c = ech[e]; hist[c] = ((hist[i] << 6) | (uint64_t)(et[e] + 1)) & mask; qq[qt++] = c; } }
        for (int i = 0; i < nn; i++) sig[i] = (sig[i] * 0x100000001b3ULL) ^ (hist[i] * 0x9e3779b97f4a7c15ULL) ^ (hist[i] >> 11);
        free(hist); free(dep); free(qq); } }
    uf = malloc(sizeof(int) * nn); for (int i = 0; i < nn; i++) uf[i] = i;
    { size_t HS = 1; while (HS < (size_t)nn * 2) HS <<= 1; int *ht = malloc(sizeof(int) * HS); memset(ht, -1, sizeof(int) * HS);
      for (int i = 1; i < nn; i++) { size_t s = sig[i] & (HS - 1); for (;;) { if (ht[s] < 0) { ht[s] = i; break; } if (sig[ht[s]] == sig[i]) { unite(ht[s], i); break; } s = (s + 1) & (HS - 1); } } free(ht); }
    /* congruence closure */
    int *rep = malloc(sizeof(int) * (size_t)nn * NT);
    for (int changed = 1; changed;) { changed = 0; for (size_t z = 0; z < (size_t)nn * NT; z++) rep[z] = -1;
        for (int i = 0; i < nn; i++) { int c = find(i); for (int e = ec[i]; e < ec[i + 1]; e++) { size_t z = (size_t)c * NT + et[e]; if (rep[z] < 0) rep[z] = find(ech[e]); else if (find(rep[z]) != find(ech[e])) { unite(rep[z], ech[e]); changed = 1; } } } }
    int *id = malloc(sizeof(int) * nn), m = 0; for (int i = 0; i < nn; i++) id[i] = -1; id[find(0)] = m++;
    for (int i = 0; i < nn; i++) if (id[find(i)] < 0) id[find(i)] = m++;
    int SINK = m++; int (*D)[NT] = malloc(sizeof(int[NT]) * m); int *Dacc = calloc(m, sizeof(int));
    for (int q = 0; q < m; q++) for (int t = 0; t < NT; t++) D[q][t] = SINK;
    for (int i = 0; i < nn; i++) { int c = id[find(i)]; if (ends[i]) Dacc[c] = 1; for (int e = ec[i]; e < ec[i + 1]; e++) D[c][et[e]] = id[find(ech[e])]; }
    fprintf(stderr, "sequences %ld, trie %d nodes, token automaton %d states\n", nseq, nn, m);
    /* bit-level DFA: state (q, s, c): s=2 no current run (c=0); s=0/1 run of s with counter c (1..5 exact, 6..15 = 6 + L mod 10) */
#define BID(q, s, c) (((q) * 3 + (s)) * 16 + (c))
    int NB = m * 48; int (*B)[NL] = malloc(sizeof(int[NL]) * NB); int *Bacc = calloc(NB, sizeof(int));
    int START = BID(0, 2, 0);
    for (int q = 0; q < m; q++) for (int s = 0; s < 3; s++) for (int c = 0; c < 16; c++) {
        int me = BID(q, s, c);
        int L = c <= 5 ? c : -1;   /* class index of current run */
        int tc = s < 2 ? (c <= 5 ? c - 1 : 5 + (c - 6)) : -1;
        for (int x = 0; x < NL; x++) {
            int to;
            if (s == 2 && c != 0) { to = BID(SINK, 2, 0); B[me][x] = to; continue; }
            if (x < 2) {
                if (s == 2) { if (me == START && x == 0) to = START; else to = BID(q, x, 1); }
                else if (x == s) { int nc = c < 5 ? c + 1 : (c == 5 ? 6 + 6 % 10 : 6 + ((c - 6) + 1) % 10); to = BID(q, s, nc); }
                else { int q2 = D[q][s * 15 + tc]; to = BID(q2, x, 1); }
            } else {
                int q2 = q; if (s < 2) q2 = D[q][s * 15 + tc];
                if (me == START) q2 = q;
                to = BID(D[q2][30 + (x - 2)], 2, 0);
            }
            B[me][x] = to;
        }
        (void)L;
        if (s == 2) Bacc[me] = c == 0 && Dacc[q] && me != START;
        else if (s == 1) Bacc[me] = c >= 1 && Dacc[D[q][15 + tc]];
        else Bacc[me] = c >= 1 && Dacc[q];
    }
    /* reachable + Moore */
    int *rid = malloc(sizeof(int) * NB), *ord = malloc(sizeof(int) * NB), nr = 0; for (int i = 0; i < NB; i++) rid[i] = -1;
    rid[START] = nr; ord[nr++] = START; for (int h = 0; h < nr; h++) for (int x = 0; x < NL; x++) { int r = B[ord[h]][x]; if (rid[r] < 0) { rid[r] = nr; ord[nr++] = r; } }
    int *cl = malloc(sizeof(int) * nr), *nc = malloc(sizeof(int) * nr), ncl = 2; for (int i = 0; i < nr; i++) cl[i] = Bacc[ord[i]];
    for (;;) { int hc = 1; while (hc < 4 * nr) hc <<= 1; int *tab = malloc(sizeof(int) * hc); memset(tab, -1, sizeof(int) * hc); int k2 = 0;
        for (int i = 0; i < nr; i++) { uint64_t hh = cl[i] * 1469598103934665603ULL + 1; for (int x = 0; x < NL; x++) hh = (hh ^ cl[rid[B[ord[i]][x]]]) * 1099511628211ULL;
            unsigned s = hh & (hc - 1); for (;;) { int j = tab[s]; if (j < 0) { tab[s] = i; nc[i] = k2++; break; } int same = cl[j] == cl[i]; for (int x = 0; same && x < NL; x++) same = cl[rid[B[ord[j]][x]]] == cl[rid[B[ord[i]][x]]]; if (same) { nc[i] = nc[j]; break; } s = (s + 1) & (hc - 1); } }
        free(tab); int stable = k2 == ncl; memcpy(cl, nc, sizeof(int) * nr); ncl = k2; if (stable) break; }
    int *rp = malloc(sizeof(int) * ncl); for (int i = nr - 1; i >= 0; i--) rp[cl[i]] = i;
    /* class of START must be 0: renumber */
    int *rn = malloc(sizeof(int) * ncl); for (int i = 0; i < ncl; i++) rn[i] = -1; int r2 = 0; rn[cl[0]] = r2++; for (int i = 0; i < nr; i++) if (rn[cl[i]] < 0) rn[cl[i]] = r2++;
    int *inv = malloc(sizeof(int) * ncl); for (int c = 0; c < ncl; c++) inv[rn[c]] = rp[c];
    FILE *O = fopen(argv[5], "w"); fprintf(O, "%s\n%d\n", spec, ncl); if (T0 > 0) fprintf(O, "START %lld\n", T0);
    for (int q = 0; q < ncl; q++) { int i = inv[q]; fprintf(O, "%d", Bacc[ord[i]]); for (int x = 0; x < NL; x++) fprintf(O, " %d", rn[cl[rid[B[ord[i]][x]]]]); fprintf(O, "\n"); }
    fclose(O); fprintf(stderr, "certificate %d states\n", ncl); return 0;
}
