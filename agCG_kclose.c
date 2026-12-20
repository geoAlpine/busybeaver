/* agCG_kclose.c (agent CG, 2026-12-20): closure search for a "run-token K-gram" tape language.
 *
 * Tape language L(G): cut the tape (outer zeros removed) into maximal runs; a run of symbol s and length n is the token
 * (s, n) if n <= C_s, else (s, big, n mod M).  A tape is in L(G) iff every window of K consecutive tokens of
 * BEGIN^(K-1) runs END is in the set G.  L(G) is closed under adding 0s at both ends.
 * Search: G starts as the windows of the orbit tapes at steps T0..T1 (machine run here, in C).  Then repeat:
 * build the DFA of L(G), do cert_search2's TAPE-mode abstract search (same abstraction: (left DFA state, head, right
 * reverse-subset)); for every abstract move that leaves L(G), build a concrete member of the source class (shortest
 * words), apply the move to it (one machine step, C) and add the windows of the resulting tape to G.  G only grows and
 * the token alphabet is finite, so this ends: CLOSED (no move leaves L(G) and no halting head is reachable) or
 * HALTREACH.  On CLOSED the DFA is written in tape_regex.py format; cert_search2 TAPE and cert_check then decide
 * (nothing here is trusted).
 *   ./_build/agCG_kclose SPEC T0 T1 K C1 C0 M OUTDFA [MAXIT]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int K, C1, C0, M, CM, NT;
static unsigned char *G; static size_t GS;
static int tokid(int s, long n) { int C = s ? C1 : C0; int cid = n <= C ? (int)n - 1 : C + (int)(n % M); return 2 + s * CM + cid; }
static size_t gidx(const int *w) { size_t x = 0; for (int i = 0; i < K; i++) x = x * NT + w[i]; return x; }
static long nadd;
static void addtape(const unsigned char *t, long a, long b) {   /* cells t[a..b] */
    while (a <= b && !t[a]) a++; while (b >= a && !t[b]) b--;
    static int *tk = 0; static long cap = 0; long n = 0;
    if (cap < (b - a + 2) + 2 * K) { cap = (b - a + 2) + 2 * K + 1024; tk = realloc(tk, sizeof(int) * cap); }
    for (int i = 0; i < K - 1; i++) tk[n++] = 0;
    for (long r = a; r <= b;) { long e = r; while (e <= b && t[e] == t[r]) e++; tk[n++] = tokid(t[r], e - r); r = e; }
    tk[n++] = 1;
    for (long i = 0; i + K <= n; i++) { size_t g = gidx(tk + i); if (!G[g]) { G[g] = 1; nadd++; } }
}
/* ---- DFA of L(G) ---- states: key = hist (K-1 tokens), sym (0 Z, 1 zero-run, 2 one-run), cid */
typedef struct { int h[4]; int sym, cid; } St;
static St *sv; static int ns, cs; static int (*dd)[2]; static int *acc;
static size_t HT; static int *ht;
static uint64_t skey(const St *s) { uint64_t x = s->sym * 64 + s->cid; for (int i = 0; i < K - 1; i++) x = x * 64 + s->h[i]; return x; }
static int sfind(const St *s) {
    uint64_t k = skey(s); size_t i = (k * 0x9E3779B97F4A7C15ULL) >> 20 & (HT - 1);
    for (;;) { int e = ht[i]; if (e < 0) break; if (skey(&sv[e]) == k) return e; i = (i + 1) & (HT - 1); }
    if (ns == cs) { cs = cs ? 2 * cs : 4096; sv = realloc(sv, sizeof(St) * cs); dd = realloc(dd, sizeof(int[2]) * cs); acc = realloc(acc, sizeof(int) * cs); }
    sv[ns] = *s; ht[i] = ns; return ns++;
}
static int allowedh(const int *h, int t) { int w[5]; for (int i = 0; i < K - 1; i++) w[i] = h[i]; w[K - 1] = t; return G[gidx(w)]; }
static int nextcid(int sym1, int cid) { int C = sym1 ? C1 : C0; if (cid < C - 1) return cid + 1; if (cid == C - 1) return C + (C + 1) % M; return C + ((cid - C) + 1) % M; }
static int build(void) {
    ns = 0; HT = 1 << 22; if (!ht) ht = malloc(sizeof(int) * HT); for (size_t i = 0; i < HT; i++) ht[i] = -1;
    St dead; memset(&dead, 0, sizeof dead); dead.sym = 3; St st; memset(&st, 0, sizeof st); st.sym = 0;
    sfind(&st); int D = sfind(&dead);
    for (int i = 0; i < ns; i++) {
        St s = sv[i];
        if (s.sym == 3) { dd[i][0] = dd[i][1] = D; acc[i] = 0; continue; }
        for (int b = 0; b < 2; b++) {
            St r = s; int ok = 1;
            if (s.sym == 0) { if (b) { r.sym = 2; r.cid = 0; } }
            else if ((s.sym == 2) == b) r.cid = nextcid(b, s.cid);
            else { int t = 2 + (s.sym == 2) * CM + s.cid; if (!allowedh(s.h, t)) ok = 0;
                   else { for (int j = 0; j < K - 2; j++) r.h[j] = s.h[j + 1]; if (K >= 2) r.h[K - 2] = t; r.sym = b ? 2 : 1; r.cid = 0; } }
            int id = ok ? sfind(&r) : D; dd[i][b] = id;
            if (ns > 3000000) return -1;
        }
        if (s.sym == 0 || s.sym == 1) acc[i] = allowedh(s.h, 1);
        else { int t = 2 + CM + s.cid; int h2[5]; for (int j = 0; j < K - 2; j++) h2[j] = s.h[j + 1]; if (K >= 2) h2[K - 2] = t;
               acc[i] = allowedh(s.h, t) && allowedh(h2, 1); }
    }
    return ns;
}
int main(int c, char **v) {
    if (c < 9) { fprintf(stderr, "usage\n"); return 2; }
    const char *spec = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]); K = atoi(v[4]); C1 = atoi(v[5]); C0 = atoi(v[6]); M = atoi(v[7]);
    int maxit = c > 9 ? atoi(v[9]) : 100000;
    CM = (C1 > C0 ? C1 : C0) + M; NT = 2 + 2 * CM; if (K < 1 || K > 5 || NT > 63) { fprintf(stderr, "bad K/NT\n"); return 2; }
    GS = 1; for (int i = 0; i < K; i++) GS *= NT; G = calloc(GS, 1);
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; } }
    /* seed: orbit tapes T0..T1; remember the configuration at T0 */
    long S = 1L << 22; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    unsigned char *t0tape = 0; long t0p = 0, t0lo = 0, t0hi = 0; int t0st = 0;
    for (long long i = 0; i <= T1; i++) {
        if (i == T0) { t0tape = malloc(2 * S); memcpy(t0tape, tp, 2 * S); t0p = p; t0lo = lo; t0hi = hi; t0st = st; }
        if (i >= T0) addtape(tp, lo, hi);
        int b = tp[p]; if (HL[st][b]) { printf("HALTS at %lld\n", i); return 1; }
        tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    printf("seed windows %ld\n", nadd); fflush(stdout);
    unsigned char *wk = calloc(1 << 20, 1);
    for (int it = 0; it < maxit; it++) {
        int n = build(); if (n < 0) { printf("TOOBIG dfa\n"); return 1; }
        /* reverse subsets */
        int aw = (n + 63) / 64; size_t scap = 1024, sn = 0; uint64_t *sets = malloc(scap * aw * 8); int (*sd)[2] = malloc(sizeof(int[2]) * scap);
        int *spar = malloc(sizeof(int) * scap), *sbit = malloc(sizeof(int) * scap);
        uint64_t *cur = calloc(aw, 8);
        for (int a = 0; a < n; a++) if (acc[a]) cur[a >> 6] |= 1ULL << (a & 63);
        memcpy(sets, cur, aw * 8); sn = 1; spar[0] = -1; sbit[0] = 0;
        int toobig = 0;
        for (size_t i = 0; i < sn && !toobig; i++) for (int x = 0; x < 2; x++) {
            memset(cur, 0, aw * 8);
            for (int a = 0; a < n; a++) { int r = dd[a][x]; if (sets[i * aw + (r >> 6)] >> (r & 63) & 1) cur[a >> 6] |= 1ULL << (a & 63); }
            size_t j; for (j = 0; j < sn; j++) if (!memcmp(sets + j * aw, cur, aw * 8)) break;
            if (j == sn) { if (sn == scap) { scap *= 2; sets = realloc(sets, scap * aw * 8); sd = realloc(sd, sizeof(int[2]) * scap); spar = realloc(spar, sizeof(int) * scap); sbit = realloc(sbit, sizeof(int) * scap); }
                memcpy(sets + sn * aw, cur, aw * 8); spar[sn] = (int)i; sbit[sn] = x; sn++; if (sn > 60000) { toobig = 1; break; } }
            sd[i][x] = (int)j;
        }
        if (toobig) { printf("TOOBIG reverse (dfa %d)\n", n); return 1; }
        int nR = (int)sn;
        /* shortest words for left states: BFS over dd from 0 */
        int *lpar = malloc(sizeof(int) * n), *lbit = malloc(sizeof(int) * n), *lq = malloc(sizeof(int) * n), lh = 0, lt = 0;
        for (int i = 0; i < n; i++) lpar[i] = -2; lpar[0] = -1; lq[lt++] = 0;
        while (lh < lt) { int q = lq[lh++]; for (int x = 0; x < 2; x++) { int r = dd[q][x]; if (lpar[r] == -2) { lpar[r] = q; lbit[r] = x; lq[lt++] = r; } } }
        /* predecessor lists */
        int *pcL = calloc(n + 1, sizeof(int)), *pqL = malloc(sizeof(int) * 2 * n), *pxL = malloc(sizeof(int) * 2 * n);
        int *pcR = calloc(nR + 1, sizeof(int)), *pqR = malloc(sizeof(int) * 2 * nR), *pxR = malloc(sizeof(int) * 2 * nR);
        { for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) pcL[dd[q][x] + 1]++; for (int q = 0; q < n; q++) pcL[q + 1] += pcL[q];
          int *fill = calloc(n, sizeof(int)); for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) { int r = dd[q][x]; int k = pcL[r] + fill[r]++; pqL[k] = q; pxL[k] = x; } free(fill); }
        { for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) pcR[sd[q][x] + 1]++; for (int q = 0; q < nR; q++) pcR[q + 1] += pcR[q];
          int *fill = calloc(nR, sizeof(int)); for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) { int r = sd[q][x]; int k = pcR[r] + fill[r]++; pqR[k] = q; pxR[k] = x; } free(fill); }
        size_t N = (size_t)n * 12 * nR; uint8_t *seen = calloc((N + 7) / 8, 1);
        size_t qcap = 1 << 20, qh = 0, qt = 0; uint64_t *queue = malloc(qcap * 8);
#define IDX(l, h, r) (((size_t)(l) * 12 + (h)) * (size_t)nR + (r))
#define TOK(l, h, r) (sets[(size_t)(r) * aw + (dd[l][(h) & 1] >> 6)] >> (dd[l][(h) & 1] & 63) & 1)
        /* start triple from the T0 configuration */
        { long a = t0lo, bb = t0hi; while (a < t0p && !t0tape[a]) a++; while (bb > t0p && !t0tape[bb]) bb--;
          int ql = 0; for (long u = a; u < t0p; u++) ql = dd[ql][t0tape[u]];
          int qr = 0; for (long u = bb; u > t0p; u--) qr = sd[qr][t0tape[u]];
          int h = 2 * t0st + t0tape[t0p]; if (!TOK(ql, h, qr)) { printf("start outside\n"); return 1; }
          size_t k = IDX(ql, h, qr); seen[k >> 3] |= 1 << (k & 7); queue[qt++] = k; }
        long leaks = 0; int halt = 0;
        /* build a concrete word: left word of state l into buf (returns length) */
        while (qh < qt) {
            size_t k = queue[qh++]; int r = k % nR; size_t tt = k / nR; int h = tt % 12; int l = (int)(tt / 12); int f = h / 2, b = h % 2;
            if (HL[f][b]) { halt = 1;
                long n2 = 0; int stk[1 << 16], sp = 0; for (int q = l; q > 0 && lpar[q] >= 0; q = lpar[q]) stk[sp++] = lbit[q];
                printf("halting member: "); while (sp) putchar('0' + stk[--sp]); putchar('A' + f); putchar('0' + b);
                for (int q = r; q > 0; q = spar[q]) putchar('0' + sbit[q]); putchar('\n'); (void)n2;
                break; }
            int w = W[f][b], g = NX[f][b];
            for (int side = 0; side < 1; side++) {
                if (MV[f][b] > 0) { int l2 = dd[l][w];
                    for (int i = pcR[r]; i < pcR[r + 1]; i++) { int h2 = 2 * g + pxR[i], r2 = pqR[i];
                        if (!TOK(l2, h2, r2)) { leaks++;
                            /* concrete successor: u(l) w x v(r2) */
                            long n2 = 0; int stk[1 << 16], sp = 0; for (int q = l; q > 0 && lpar[q] >= 0; q = lpar[q]) stk[sp++] = lbit[q];
                            while (sp) wk[n2++] = stk[--sp]; wk[n2++] = w; wk[n2++] = pxR[i];
                            for (int q = r2; q > 0; q = spar[q]) wk[n2++] = sbit[q];   /* near -> far: path from r2 back to 0 reads far end last */
                            addtape(wk, 0, n2 - 1); continue; }
                        size_t kk = IDX(l2, h2, r2); if (!(seen[kk >> 3] & (1 << (kk & 7)))) { seen[kk >> 3] |= 1 << (kk & 7); if (qt == qcap) { qcap *= 2; queue = realloc(queue, qcap * 8); } queue[qt++] = kk; } }
                } else { int r2 = sd[r][w];
                    for (int i = pcL[l]; i < pcL[l + 1]; i++) { int l2 = pqL[i], h2 = 2 * g + pxL[i];
                        if (!TOK(l2, h2, r2)) { leaks++;
                            long n2 = 0; int stk[1 << 16], sp = 0; for (int q = l2; q > 0 && lpar[q] >= 0; q = lpar[q]) stk[sp++] = lbit[q];
                            while (sp) wk[n2++] = stk[--sp]; wk[n2++] = pxL[i]; wk[n2++] = w;
                            for (int q = r; q > 0; q = spar[q]) wk[n2++] = sbit[q];
                            addtape(wk, 0, n2 - 1); continue; }
                        size_t kk = IDX(l2, h2, r2); if (!(seen[kk >> 3] & (1 << (kk & 7)))) { seen[kk >> 3] |= 1 << (kk & 7); if (qt == qcap) { qcap *= 2; queue = realloc(queue, qcap * 8); } queue[qt++] = kk; } }
                }
            }
        }
        printf("it %d dfa %d rev %d abstract %zu leaks %ld windows %ld%s\n", it, n, nR, qt, leaks, nadd, halt ? " HALTREACH" : ""); fflush(stdout);
        if (halt) return 1;
        if (!leaks) {
            FILE *O = fopen(v[8], "w"); fprintf(O, "%d\n", n); for (int i = 0; i < n; i++) if (acc[i]) fprintf(O, "%d ", i); fprintf(O, "\n");
            for (int i = 0; i < n; i++) fprintf(O, "%d %d\n", dd[i][0], dd[i][1]); fclose(O);
            printf("CLOSED dfa=%d -> %s\n", n, v[8]); return 0;
        }
        free(sets); free(sd); free(spar); free(sbit); free(cur); free(lpar); free(lbit); free(lq); free(pcL); free(pqL); free(pxL); free(pcR); free(pqR); free(pxR); free(seen); free(queue);
    }
    printf("MAXIT\n"); return 1;
}
