/* agCE_ctl.c (agent CE, 2026-12-20): cert_search2's FILE mode (side automata from files) with a SPARSE set of
 * abstract configurations, so that large side automata (window DFAs) can be used.  The abstraction, the moves and
 * the certificate construction are the same as in cert_search2.c (copied, not changed in meaning):
 *   abstract configuration (qL, f, b, qR); L read left-to-right on u, R read from the far end of v.
 *   right move (f,b)->(w,R,g): qL' = L(qL,w); pop the first cell x of v: any (qR',x) with R(qR',x) = qR
 *   left  move (f,b)->(w,L,g): qR' = R(qR,w); pop the last cell x of u: any (qL',x) with L(qL',x) = qL
 *   certificate K = { u h(f,b) v : (L(u), f, b, R(rev v)) reachable }, built as a DFA (L, then a subset
 *   construction for v), minimised; it must then pass cert_check (nothing here is trusted).
 *   ./_build/agCE_ctl SPEC LFILE RFILE OUTFILE      env START_T=t, WITNESS=1, MAXABS=n (default 4e8)
 * Side file: "n" then n lines "d0 d1"; state 0 = start with d0 = 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define NL 14
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static uint64_t *hs; static size_t hcap, hn;           /* open addressing set of keys+1 */
static uint64_t mix(uint64_t x) { x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33; return x; }
static int hadd(uint64_t k) {                           /* 1 if new */
    if (2 * (hn + 1) > hcap) { size_t oc = hcap; uint64_t *o = hs; hcap = oc ? 2 * oc : 1 << 20; hs = calloc(hcap, 8); hn = 0;
        for (size_t i = 0; i < oc; i++) if (o[i]) { size_t s = mix(o[i]) & (hcap - 1); while (hs[s]) s = (s + 1) & (hcap - 1); hs[s] = o[i]; hn++; } free(o); }
    size_t s = mix(k + 1) & (hcap - 1);
    while (hs[s]) { if (hs[s] == k + 1) return 0; s = (s + 1) & (hcap - 1); }
    hs[s] = k + 1; hn++; return 1;
}
static int nst, capst; static int *acc; static int (*dl)[NL];
static int newstate(int a) { if (nst == capst) { capst = capst ? 2 * capst : 1024; acc = realloc(acc, capst * sizeof *acc); dl = realloc(dl, capst * sizeof *dl); } acc[nst] = a; for (int i = 0; i < NL; i++) dl[nst][i] = -1; return nst++; }
static int cmpu64(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: agCE_ctl SPEC LFILE RFILE OUT\n"); return 2; }
    const char *spec = argv[1];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
    }
    int (*rd)[2] = 0, (*rdR)[2] = 0, n = 0, nR = 0;
    for (int side = 0; side < 2; side++) {
        FILE *F = fopen(argv[2 + side], "r"); int m; if (!F || fscanf(F, "%d", &m) != 1) return 2;
        int (*t)[2] = malloc(sizeof(int[2]) * m);
        for (int i = 0; i < m; i++) if (fscanf(F, "%d %d", &t[i][0], &t[i][1]) != 2) return 2;
        fclose(F);
        if (t[0][0] != 0) { fprintf(stderr, "side %d: start must loop on 0\n", side); return 2; }
        if (side == 0) { rd = t; n = m; } else { rdR = t; nR = m; }
    }
    int *pcL = calloc(n + 1, sizeof(int)), *pqL = malloc(sizeof(int) * 2 * n), *pxL = malloc(sizeof(int) * 2 * n);
    int *pcR = calloc(nR + 1, sizeof(int)), *pqR = malloc(sizeof(int) * 2 * nR), *pxR = malloc(sizeof(int) * 2 * nR);
    { for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) pcL[rd[q][x] + 1]++;
      for (int q = 0; q < n; q++) pcL[q + 1] += pcL[q];
      int *fill = calloc(n, sizeof(int)); for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) { int r = rd[q][x]; int k = pcL[r] + fill[r]++; pqL[k] = q; pxL[k] = x; } free(fill); }
    { for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) pcR[rdR[q][x] + 1]++;
      for (int q = 0; q < nR; q++) pcR[q + 1] += pcR[q];
      int *fill = calloc(nR, sizeof(int)); for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) { int r = rdR[q][x]; int k = pcR[r] + fill[r]++; pqR[k] = q; pxR[k] = x; } free(fill); }
    size_t maxabs = getenv("MAXABS") ? (size_t)atof(getenv("MAXABS")) : (size_t)4e8;
    size_t qcap = 1 << 20, qh = 0, qt = 0; uint64_t *queue = malloc(qcap * 8); uint64_t *par = malloc(qcap * 8); size_t curk = (size_t)-1;
#define IDX(l, h, r) (((uint64_t)(l) * 12 + (h)) * (uint64_t)nR + (r))
#define PUSH(l, h, r) do { uint64_t _k = IDX(l, h, r); if (hadd(_k)) { if (qt == qcap) { qcap *= 2; queue = realloc(queue, qcap * 8); par = realloc(par, qcap * 8); } par[qt] = curk; queue[qt++] = _k; if (qt > maxabs) { printf("TOOBIG abstract>%zu\n", maxabs); return 1; } } } while (0)
    long long startT = getenv("START_T") ? atoll(getenv("START_T")) : 0;
    if (startT == 0) PUSH(0, 0, 0);
    else {
        long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
        for (long long i = 0; i < startT; i++) {
            int b = tp[p]; if (HL[st][b]) { printf("HALTS before START_T\n"); return 1; }
            tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b];
            if (p < lo) lo = p;
            if (p > hi) hi = p;
        }
        long a = lo, bb = hi; while (a < p && !tp[a]) a++; while (bb > p && !tp[bb]) bb--;
        int ql = 0; for (long u = a; u < p; u++) ql = rd[ql][tp[u]];
        int qr = 0; for (long u = bb; u > p; u--) qr = rdR[qr][tp[u]];
        PUSH(ql, 2 * st + tp[p], qr); free(tp);
    }
    while (qh < qt) {
        curk = qh; uint64_t k = queue[qh++]; int r = k % nR; uint64_t t = k / nR; int h = t % 12; int l = (int)(t / 12);
        int f = h / 2, b = h % 2;
        if (HL[f][b]) {
            printf("HALTREACH abstract=%zu", qt);
            if (getenv("WITNESS")) {
                printf("\n"); size_t e = curk; int len = 0;
                while (e != (size_t)-1 && len < 400) { uint64_t kk = queue[e]; int rr = kk % nR; uint64_t tt = kk / nR; printf("  L%d %c%d R%d\n", (int)(tt / 12), 'A' + (int)(tt % 12) / 2, (int)(tt % 12) % 2, rr); e = par[e]; len++; }
            }
            printf("\n"); return 1; }
        int w = W[f][b], g = NX[f][b];
        if (MV[f][b] > 0) { int l2 = rd[l][w]; for (int i = pcR[r]; i < pcR[r + 1]; i++) PUSH(l2, 2 * g + pxR[i], pqR[i]); }
        else              { int r2 = rdR[r][w]; for (int i = pcL[l]; i < pcL[l + 1]; i++) PUSH(pqL[i], 2 * g + pxL[i], r2); }
    }
    fprintf(stderr, "closed: abstract=%zu; building certificate\n", qt);
    /* ---- certificate DFA (as in cert_search2) ---- */
    free(hs); free(par);
    qsort(queue, qt, 8, cmpu64);          /* grouped by (l,h), r ascending */
    int DEAD = newstate(0);
    for (int i = 0; i < NL; i++) dl[DEAD][i] = DEAD;
    int L0 = nst; for (int q = 0; q < n; q++) newstate(0);
    for (int q = 0; q < n; q++) { dl[L0 + q][0] = L0 + rd[q][0]; dl[L0 + q][1] = L0 + rd[q][1]; for (int h = 0; h < 12; h++) dl[L0 + q][2 + h] = DEAD; }
    int words = (nR + 63) / 64;
    size_t zcap = 1024, zn = 0; uint64_t *zs = malloc(zcap * words * 8); int *zid = malloc(zcap * sizeof(int));
    size_t zhs = 1 << 20; int *zh = malloc(zhs * sizeof(int)); for (size_t i = 0; i < zhs; i++) zh[i] = -1;
    int *zstack = malloc(sizeof(int) * 1024), zsp = 0, zstcap = 1024;
    uint64_t *tmp = malloc(words * 8);
    #define ZFIND(Z, out) do { uint64_t _h = 1469598103934665603ULL; for (int _i = 0; _i < words; _i++) { _h = (_h ^ (Z)[_i]) * 1099511628211ULL; } \
        size_t _s = _h & (zhs - 1); int _found = -1; for (;;) { int _e = zh[_s]; if (_e < 0) break; if (!memcmp(zs + (size_t)_e * words, (Z), words * 8)) { _found = _e; break; } _s = (_s + 1) & (zhs - 1); } \
        if (_found < 0) { if (zn == zcap) { zcap *= 2; zs = realloc(zs, zcap * words * 8); zid = realloc(zid, zcap * sizeof(int)); } \
            memcpy(zs + zn * words, (Z), words * 8); zid[zn] = newstate(((Z)[0] & 1) ? 1 : 0); zh[_s] = (int)zn; _found = (int)zn++; \
            if (zsp == zstcap) { zstcap *= 2; zstack = realloc(zstack, zstcap * sizeof(int)); } zstack[zsp++] = _found; \
            if (zn * 2 > zhs || nst > 20000000) { printf("TOOBIG subsets\n"); return 1; } } \
        (out) = zid[_found]; } while (0)
    for (size_t i = 0; i < qt;) {
        uint64_t t = queue[i] / nR; size_t j = i; memset(tmp, 0, words * 8);
        while (j < qt && queue[j] / nR == t) { int r = queue[j] % nR; tmp[r >> 6] |= 1ULL << (r & 63); j++; }
        int q = (int)(t / 12), h = (int)(t % 12); int s; ZFIND(tmp, s); dl[L0 + q][2 + h] = s; i = j;
    }
    while (zsp) {
        int e = zstack[--zsp]; int s = zid[e];
        for (int x = 0; x < 2; x++) {
            memset(tmp, 0, words * 8);
            uint64_t *Z = zs + (size_t)e * words;
            for (int p = 0; p < nR; p++) { int r = rdR[p][x]; if (Z[r >> 6] >> (r & 63) & 1) tmp[p >> 6] |= 1ULL << (p & 63); }
            int t2; ZFIND(tmp, t2); dl[s][x] = t2;
        }
        for (int a = 2; a < NL; a++) dl[s][a] = DEAD;
    }
    int start = L0;
    int *rid = malloc(sizeof(int) * nst), *order = malloc(sizeof(int) * nst), *stk = malloc(sizeof(int) * nst), sp = 0, nr = 0;
    for (int i = 0; i < nst; i++) rid[i] = -1;
    rid[start] = nr; order[nr++] = start; stk[sp++] = start;
    while (sp) { int q = stk[--sp]; for (int i = 0; i < NL; i++) { int r = dl[q][i]; if (rid[r] < 0) { rid[r] = nr; order[nr++] = r; stk[sp++] = r; } } }
    int *cls = malloc(sizeof(int) * nr), *ncls = malloc(sizeof(int) * nr), ncl = 2;
    for (int i = 0; i < nr; i++) cls[i] = acc[order[i]];
    size_t HS = 1; while (HS < (size_t)nr * 2) HS <<= 1;
    int *htab = malloc(sizeof(int) * HS); int (*sig)[NL + 1] = malloc(sizeof(int[NL + 1]) * nr);
    for (;;) {
        for (int i = 0; i < nr; i++) { sig[i][0] = cls[i]; for (int a = 0; a < NL; a++) sig[i][a + 1] = cls[rid[dl[order[i]][a]]]; }
        for (size_t i = 0; i < HS; i++) htab[i] = -1;
        int m = 0;
        for (int i = 0; i < nr; i++) {
            uint64_t hv = 1469598103934665603ULL; for (int a = 0; a <= NL; a++) { hv ^= (uint64_t)(uint32_t)sig[i][a]; hv *= 1099511628211ULL; }
            size_t s = hv & (HS - 1);
            for (;;) { if (htab[s] < 0) { htab[s] = i; ncls[i] = m++; break; } if (!memcmp(sig[htab[s]], sig[i], sizeof sig[i])) { ncls[i] = ncls[htab[s]]; break; } s = (s + 1) & (HS - 1); }
        }
        int same = (m == ncl); memcpy(cls, ncls, sizeof(int) * nr); ncl = m;
        if (same) break;
    }
    int *map = malloc(sizeof(int) * ncl), nx = 0; for (int i = 0; i < ncl; i++) map[i] = -1;
    map[cls[0]] = nx++; for (int i = 0; i < nr; i++) if (map[cls[i]] < 0) map[cls[i]] = nx++;
    int *rep = malloc(sizeof(int) * ncl); for (int i = 0; i < nr; i++) rep[map[cls[i]]] = i;
    FILE *O = fopen(argv[4], "w");
    fprintf(O, "%s\n%d\n", spec, ncl); if (startT) fprintf(O, "START %lld\n", startT);
    for (int s = 0; s < ncl; s++) { int q = order[rep[s]]; fprintf(O, "%d", acc[q]); for (int a = 0; a < NL; a++) fprintf(O, " %d", map[cls[rid[dl[q][a]]]]); fprintf(O, "\n"); }
    fclose(O);
    printf("FOUND n=%d abstract=%zu sides=%d,%d\n", ncl, qt, n, nR);
    return 0;
}
