/* cert_learn.c (2026-12-18, bear): learn the two side automata for cert_search2 (FILE mode) from a simulation.
 * Run SPEC from the blank tape for T steps; at every step take the left part u (cells left of the head, from
 * the first 1) and the right part v (cells right of the head up to the last 1) read from its FAR end (so the
 * side automaton for v reads it right-to-left).  Each side: a prefix tree of the distinct strings, nodes merged
 * when their k-tails (the subtree to depth k, with end marks) are equal, then merged further until the
 * quotient is deterministic.  Missing transitions go to a sink.  The start state loops on 0 (padding).
 * The output is only a guess: cert_search2 builds the abstract reachable set and cert_check decides.
 *   ./_build/cert_learn SPEC T K LFILE RFILE [HIST]   (HIST: also keep apart nodes whose last HIST symbols differ)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct { int ch[2]; int end; } Node;
typedef struct { Node *v; int n, cap; } Trie;
static int tnew(Trie *t) { if (t->n == t->cap) { t->cap = t->cap ? 2 * t->cap : 1024; t->v = realloc(t->v, t->cap * sizeof(Node)); } t->v[t->n].ch[0] = t->v[t->n].ch[1] = -1; t->v[t->n].end = 0; return t->n++; }
static void tinsert(Trie *t, const unsigned char *s, long len) {
    int q = 0;
    for (long i = 0; i < len; i++) { int x = s[i]; if (t->v[q].ch[x] < 0) { int r = tnew(t); t->v[q].ch[x] = r; } q = t->v[q].ch[x]; }
    t->v[q].end = 1;
}
static int *uf;
static int find(int x) { while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; } return x; }
static int unite(int a, int b) { a = find(a); b = find(b); if (a == b) return 0; if (a > b) { int t = a; a = b; b = t; } uf[b] = a; return 1; }

static int LH = 0;   /* history length */
static void learn(Trie *t, int K, const char *out) {
    int n = t->n;
    /* k-tail signatures, level by level */
    uint64_t *sig = malloc(sizeof(uint64_t) * n), *nsig = malloc(sizeof(uint64_t) * n);
    for (int i = 0; i < n; i++) sig[i] = t->v[i].end ? 0x9e3779b97f4a7c15ULL : 0x632be59bd9b4e019ULL;
    for (int k = 0; k < K; k++) {
        for (int i = 0; i < n; i++) {
            uint64_t h = (t->v[i].end ? 7 : 3);
            for (int x = 0; x < 2; x++) { int c = t->v[i].ch[x]; h = (h * 1099511628211ULL) ^ (c < 0 ? 0x1234567ULL + x : sig[c] * (x ? 31 : 17)); }
            nsig[i] = h ^ (h >> 29);
        }
        uint64_t *tmp = sig; sig = nsig; nsig = tmp;
    }
    /* history: the last LH symbols on the path from the root (padded with 0) */
    uint64_t *histk = calloc(n, 8);
    { uint64_t *hist = histk; int *qq = malloc(sizeof(int) * n), qh = 0, qt = 0; qq[qt++] = 0;
      uint64_t hm = LH >= 63 ? ~0ULL : ((1ULL << LH) - 1);
      while (qh < qt) { int i = qq[qh++]; for (int x = 0; x < 2; x++) { int c = t->v[i].ch[x]; if (c < 0) continue; hist[c] = ((hist[i] << 1) | x) & hm; qq[qt++] = c; } }
      for (int i = 0; i < n; i++) sig[i] = (sig[i] * 0x100000001b3ULL) ^ (hist[i] * 0x9e3779b97f4a7c15ULL) ^ (hist[i] >> 7);
      free(qq); }
    uf = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) uf[i] = i;
    /* merge equal signatures (root 0 stays apart) via sort */
    int *ord = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) ord[i] = i;
    /* simple hash bucketing */
    size_t HS = 1; while (HS < (size_t)n * 2) HS <<= 1;
    int *ht = malloc(sizeof(int) * HS); for (size_t i = 0; i < HS; i++) ht[i] = -1;
    for (int i = 1; i < n; i++) {
        size_t s = sig[i] & (HS - 1);
        for (;;) { if (ht[s] < 0) { ht[s] = i; break; } if (sig[ht[s]] == sig[i]) { unite(ht[s], i); break; } s = (s + 1) & (HS - 1); }
    }
    /* determinise: congruence closure; the root's 0-transition is the root itself */
    for (int changed = 1; changed;) {
        changed = 0;
        int *rep0 = malloc(sizeof(int) * n), *rep1 = malloc(sizeof(int) * n);
        for (int i = 0; i < n; i++) rep0[i] = rep1[i] = -1;
        for (int i = 0; i < n; i++) {
            int c = find(i);
            for (int x = 0; x < 2; x++) {
                int ch = t->v[i].ch[x]; if (i == 0 && x == 0) ch = 0;
                if (ch < 0) continue;
                int *rep = x ? rep1 : rep0;
                if (rep[c] < 0) rep[c] = find(ch); else if (find(rep[c]) != find(ch)) { unite(rep[c], ch); changed = 1; }
            }
        }
        free(rep0); free(rep1);
    }
    /* number the classes; root class -> 0; sink = last */
    int *id = malloc(sizeof(int) * n), m = 0; for (int i = 0; i < n; i++) id[i] = -1;
    id[find(0)] = m++;
    for (int i = 0; i < n; i++) if (id[find(i)] < 0) id[find(i)] = m++;
    int sink = m++;
    int (*d)[2] = malloc(sizeof(int[2]) * m); for (int i = 0; i < m; i++) d[i][0] = d[i][1] = sink;
    for (int i = 0; i < n; i++) for (int x = 0; x < 2; x++) { int ch = t->v[i].ch[x]; if (i == 0 && x == 0) ch = 0; if (ch >= 0) d[id[find(i)]][x] = id[find(ch)]; }
    /* fill missing transitions: go to a class whose nodes have history (hist(q)<<1|x) (the most common one) */
    { uint64_t hm = LH >= 63 ? ~0ULL : ((1ULL << LH) - 1); int fills = 0, sinks = 0;
      uint64_t *chist = calloc(m, 8); int *cnt = calloc(m, sizeof(int));
      for (int i = 0; i < n; i++) { int c = id[find(i)]; if (!cnt[c]++) chist[c] = histk[i]; }
      for (int c = 0; c < m - 1; c++) for (int x = 0; x < 2; x++) if (d[c][x] == sink) {
          uint64_t want = ((chist[c] << 1) | x) & hm; int best = -1;
          for (int e = 0; e < m - 1; e++) if (cnt[e] && chist[e] == want && (best < 0 || cnt[e] > cnt[best])) best = e;
          if (best >= 0 && LH > 0) { d[c][x] = best; fills++; } else sinks++; }
      printf("%s: filled %d missing transitions by history, %d left to the sink\n", out, fills, sinks); }
    FILE *F = fopen(out, "w"); fprintf(F, "%d\n", m); for (int i = 0; i < m; i++) fprintf(F, "%d %d\n", d[i][0], d[i][1]); fclose(F);
    printf("%s: trie %d nodes -> %d states (incl. sink)\n", out, n, m);
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: cert_learn SPEC T K LFILE RFILE [HIST]\n"); return 2; }
    if (argc > 6) LH = atoi(argv[6]);
    const char *spec = argv[1]; long long T = atoll(argv[2]); int K = atoi(argv[3]);
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *s = spec + 7 * f + 3 * b; H[f][b] = s[0] == '-'; if (!H[f][b]) { W[f][b] = s[0] - '0'; M[f][b] = s[1] == 'R' ? 1 : -1; X[f][b] = s[2] - 'A'; } }
    long S = 1 << 20; unsigned char *tp = calloc(2 * S, 1), *buf = malloc(2 * S);
    long p = S, lo = S, hi = S; int st = 0;
    Trie L = {0}, R = {0}; tnew(&L); tnew(&R);
    /* dedupe whole configurations' sides by hash to keep the tries small */
    size_t HS = 1 << 22; uint64_t *seenL = calloc(HS, 8), *seenR = calloc(HS, 8);
    for (long long i = 0; i < T; i++) {
        /* u: from the first 1 in [lo, p) to p-1 */
        long a = lo; while (a < p && !tp[a]) a++;
        uint64_t h = 1469598103934665603ULL; for (long u = a; u < p; u++) h = (h ^ tp[u]) * 1099511628211ULL;
        size_t s = h & (HS - 1); int dup = 0; while (seenL[s]) { if (seenL[s] == (h | 1)) { dup = 1; break; } s = (s + 1) & (HS - 1); }
        if (!dup) { seenL[s] = h | 1; tinsert(&L, tp + a, p - a); }
        /* v reversed: from the last 1 in (p, hi] down to p+1 */
        long z = hi; while (z > p && !tp[z]) z--;
        long len = 0; for (long u = z; u > p; u--) buf[len++] = tp[u];
        h = 1469598103934665603ULL; for (long u = 0; u < len; u++) h = (h ^ buf[u]) * 1099511628211ULL;
        s = h & (HS - 1); dup = 0; while (seenR[s]) { if (seenR[s] == (h | 1)) { dup = 1; break; } s = (s + 1) & (HS - 1); }
        if (!dup) { seenR[s] = h | 1; tinsert(&R, buf, len); }
        int b = tp[p]; if (H[st][b]) { printf("HALT at %lld\n", i); return 1; }
        tp[p] = W[st][b]; p += M[st][b]; st = X[st][b];
        if (p < lo) lo = p;
        if (p > hi) hi = p;
        if (p < 2 || p > 2 * S - 2) break;
    }
    learn(&L, K, argv[4]); learn(&R, K, argv[5]);
    return 0;
}
