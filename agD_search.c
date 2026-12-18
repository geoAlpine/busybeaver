/* agD_search.c = copy of cert_search2.c (agent D): TAPE mode x RLE window with modular run lengths
 *   env RLEK=K RLEC=C MOD0=m0 MOD1=m1: each side is the product (regex side, last K runs; a run longer than C
 *   cycles mod m (m=0: capped to OMEGA)).  Everything else as cert_search2.
 * cert_search2.c (2026-12-18, bear): certificate search with general side automata, here run-length windows.
 *
 * Left side u is summarised by a DFA L read left-to-right, right side v by a DFA R read right-to-left (from the
 * far end).  Both are "RLE windows": the state is the list of the last K runs (symbol, length capped: a length
 * > C is the single value OMEGA), the newest run still growing.  Start = one infinite run of 0 (so reading 0
 * keeps the start state: padding).
 * Abstract configuration (qL, f, b, qR).  Moves:
 *   right (f,b)->(w,R,g):  qL' = L(qL, w);  pop the first cell x of v: any (qR', x) with R(qR', x) = qR
 *   left  (f,b)->(w,L,g):  qR' = R(qR, w);  pop the last cell x of u: any (qL', x) with L(qL', x) = qL
 * If the abstract reachable set has no halting (f,b), the certificate is
 *        K = { u h(f,b) v : (L(u), f, b, R(reverse v)) reachable }
 * built as a DFA: L itself, then after the head letter a subset construction for v (Z = R-states p with
 * R(p, reverse of the part of v read so far) in the allowed set; accept iff R's start is in Z), then minimised.
 * Every certificate goes through cert_check and cert_simcheck; nothing here is trusted.
 *
 *   ./_build/cert_search2 SPEC K C OUTFILE        -> FOUND n=.. / HALTREACH / TOOBIG
 *   ./_build/cert_search2 SPEC FILE LFILE RFILE OUTFILE   (side automata from files)
 *   ./_build/cert_search2 SPEC TAPE AFILE OUTFILE         (tape regex DFA from tape_regex.py; leaks = moves that leave it)
 *   env START_T=t: start from the configuration after t steps (the certificate gets a START t line)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define NL 14
#define OMEGA 255

static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int K, C, MOD[2];
static int (*tapeA)[2]; static int tapeAm; static uint64_t *tapeSets; static int tapeAw;
static size_t leaks; static int *Lc, *Rc, *Le, *Re;   /* successors dropped because the tape left the regex */

/* ---------- RLE window DFA (same shape for L and R) ---------- */
typedef struct { uint8_t n; uint8_t sym[16]; uint8_t len[16]; uint8_t fl; } Rle;   /* fl: real runs were dropped (env FLAG=1) */   /* runs oldest..newest */
static Rle *RS[2];
static Rle *rs; static int nrs, caprs; static int (*rd)[2];
static int *rh; static size_t rhs;
static uint64_t rhash(const Rle *r) { uint64_t h = 1469598103934665603ULL ^ r->n ^ ((uint64_t)r->fl << 40); for (int i = 0; i < r->n; i++) { h = (h ^ (r->sym[i] * 256u + r->len[i])) * 1099511628211ULL; } return h; }
static int rfind(const Rle *r, int add) {
    size_t s = rhash(r) & (rhs - 1);
    for (;;) {
        int id = rh[s];
        if (id < 0) { if (!add) return -1; if (nrs == caprs) { caprs *= 2; rs = realloc(rs, caprs * sizeof *rs); rd = realloc(rd, caprs * sizeof *rd); } rs[nrs] = *r; rd[nrs][0] = rd[nrs][1] = -1; rh[s] = nrs; return nrs++; }
        if (rs[id].n == r->n && rs[id].fl == r->fl && !memcmp(rs[id].sym, r->sym, r->n) && !memcmp(rs[id].len, r->len, r->n)) return id;
        s = (s + 1) & (rhs - 1);
    }
}
static Rle rstep(Rle r, int x) {
    if (r.sym[r.n - 1] == x) { if (r.len[r.n - 1] != OMEGA) { r.len[r.n - 1]++; if (MOD[x] ? r.len[r.n - 1] > C + MOD[x] : r.len[r.n - 1] > C) r.len[r.n - 1] = MOD[x] ? r.len[r.n - 1] - MOD[x] : OMEGA; } }
    else {
        if (r.n == K) { if (r.len[0] != OMEGA && getenv("FLAG")) r.fl = 1; memmove(r.sym, r.sym + 1, K - 1); memmove(r.len, r.len + 1, K - 1); r.n--; }
        r.sym[r.n] = x; r.len[r.n] = 1; r.n++;
    }
    return r;
}
static void build_rle(void) {
    caprs = 1024; rs = malloc(caprs * sizeof *rs); rd = malloc(caprs * sizeof *rd);
    rhs = 1 << 22; rh = malloc(rhs * sizeof(int)); for (size_t i = 0; i < rhs; i++) rh[i] = -1;
    Rle s0 = { 1, {0}, {OMEGA}, 0 }; rfind(&s0, 1);
    for (int i = 0; i < nrs; i++) for (int x = 0; x < 2; x++) { Rle t = rstep(rs[i], x); int j = rfind(&t, 1); rd[i][x] = j; if (nrs > (int)(rhs / 2)) { fprintf(stderr, "rle too big\n"); exit(3); } }
}

/* ---------- certificate DFA ---------- */
static int nst, capst; static int *acc; static int (*dl)[NL];
static int newstate(int a) { if (nst == capst) { capst = capst ? 2 * capst : 1024; acc = realloc(acc, capst * sizeof *acc); dl = realloc(dl, capst * sizeof *dl); } acc[nst] = a; for (int i = 0; i < NL; i++) dl[nst][i] = -1; return nst++; }

static void pside(int side, int q) {
    if (!RS[side]) { printf("%c%d", side ? 'R' : 'L', q); return; }
    Rle *r = &RS[side][side ? Re[q] : Le[q]];
    printf("%s%d%s:", side ? "R" : "L", side ? Rc[q] : Lc[q], r->fl ? "+" : "");
    if (!side) { for (int i = 0; i < r->n; i++) { if (r->len[i] == OMEGA) printf(" %d^w", r->sym[i]); else printf(" %d^%d", r->sym[i], r->len[i]); } }
    else { for (int i = r->n - 1; i >= 0; i--) { if (r->len[i] == OMEGA) printf(" %d^w", r->sym[i]); else printf(" %d^%d", r->sym[i], r->len[i]); } }
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: cert_search2 SPEC K C OUT | cert_search2 SPEC FILE LFILE RFILE OUT\n"); return 2; }
    const char *spec = argv[1]; int fromfile = !strcmp(argv[2], "FILE"), tapemode = !strcmp(argv[2], "TAPE");
    if (tapemode) fromfile = 1;
    if (!fromfile) { K = atoi(argv[2]); C = atoi(argv[3]); if (K < 1 || K > 15 || C < 1 || C > 200) return 2; }
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
    }
    int n, nR_ = 0; int (*rdR)[2] = NULL;
    if (!fromfile) { build_rle(); n = nrs; }
    else if (tapemode) {
        /* TAPE mode: argv[3] = DFA A of the allowed tape contents (tape_regex.py).  L = A itself; R = the
           deterministic automaton of reversed suffixes: state = set S of A-states from which the rest of the
           tape (v, read from its far end inward) is accepted; start S0 = accepting set.  A triple
           (qL, f, b, S) is kept only if A(qL, b) is in S, i.e. the whole tape u b v is allowed. */
        FILE *F = fopen(argv[3], "r"); int m; if (!F || fscanf(F, "%d", &m) != 1) return 2;
        static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) { fprintf(stderr, "TAPE: bad accepting line\n"); return 2; }
        int *Aacc = calloc(m, sizeof(int)); { char *p = line; for (;;) { char *e; long v = strtol(p, &e, 10); if (e == p) break; Aacc[v] = 1; p = e; } }
        int (*A)[2] = malloc(sizeof(int[2]) * m);
        for (int i = 0; i < m; i++) if (fscanf(F, "%d %d", &A[i][0], &A[i][1]) != 2) { fprintf(stderr, "TAPE: bad row %d\n", i); return 2; }
        fclose(F);
        rd = A; nrs = m; n = m; tapeA = A; tapeAm = m;
        int aw = (m + 63) / 64; size_t scap = 256, sn = 0; uint64_t *sets = malloc(scap * aw * 8);
        int (*sd)[2] = malloc(sizeof(int[2]) * scap);
        uint64_t *cur = calloc(aw, 8);
        for (int a = 0; a < m; a++) if (Aacc[a]) cur[a >> 6] |= 1ULL << (a & 63);
        memcpy(sets, cur, aw * 8); sn = 1;
        for (size_t i = 0; i < sn; i++) for (int x = 0; x < 2; x++) {
            memset(cur, 0, aw * 8);
            for (int a = 0; a < m; a++) { int r = A[a][x]; if (sets[i * aw + (r >> 6)] >> (r & 63) & 1) cur[a >> 6] |= 1ULL << (a & 63); }
            size_t j; for (j = 0; j < sn; j++) if (!memcmp(sets + j * aw, cur, aw * 8)) break;
            if (j == sn) { if (sn == scap) { scap *= 2; sets = realloc(sets, scap * aw * 8); sd = realloc(sd, sizeof(int[2]) * scap); } memcpy(sets + sn * aw, cur, aw * 8); sn++; if (sn > 200000) { printf("TOOBIG reverse\n"); return 1; } }
            sd[i][x] = (int)j;
        }
        if (sd[0][0] != 0) { fprintf(stderr, "reverse start does not loop on 0\n"); return 2; }
        rdR = sd; nR_ = (int)sn; tapeSets = sets; tapeAw = aw; n = m;
        if (!getenv("START_T") && !(sets[0 + (A[0][0] >> 6)] >> (A[0][0] & 63) & 1)) { printf("TAPE: the blank tape is not allowed by the regex\n"); return 1; }
        Lc = malloc(sizeof(int) * m); for (int i = 0; i < m; i++) Lc[i] = i;
        Rc = malloc(sizeof(int) * sn); for (size_t i = 0; i < sn; i++) Rc[i] = (int)i;
        if (getenv("RLEK")) {
            K = atoi(getenv("RLEK")); C = atoi(getenv("RLEC")); MOD[0] = getenv("MOD0") ? atoi(getenv("MOD0")) : 0; MOD[1] = getenv("MOD1") ? atoi(getenv("MOD1")) : 0;
            int KL = getenv("RLEKL") ? atoi(getenv("RLEKL")) : K, KR = getenv("RLEKR") ? atoi(getenv("RLEKR")) : K;
            int (*EE[2])[2]; int nee[2];
            K = KL; nrs = 0; build_rle(); EE[0] = rd; nee[0] = nrs; RS[0] = rs;
            K = KR; nrs = 0; build_rle(); EE[1] = rd; nee[1] = nrs; RS[1] = rs;
            int (*E)[2] = EE[0]; int ne = nee[0]; fprintf(stderr, "rle %d states, start -> %d %d, A0 -> %d %d\n", ne, E[0][0], E[0][1], A[0][0], A[0][1]);
            for (int side = 0; side < 2; side++) {
                int (*G)[2] = side ? sd : A; size_t ng = side ? sn : (size_t)m; E = EE[side]; ne = nee[side];
                size_t pc = 1024, pn = 1; int *pg = malloc(pc * sizeof(int)), *pe = malloc(pc * sizeof(int)); int (*pd)[2] = malloc(pc * sizeof(int[2]));
                size_t hs = 1 << 24; int *ht = malloc(hs * sizeof(int)); for (size_t i = 0; i < hs; i++) ht[i] = -1;
                pg[0] = 0; pe[0] = 0; ht[((size_t)0 * 2654435761u) & (hs - 1)] = 0;
                for (size_t i = 0; i < pn; i++) for (int x = 0; x < 2; x++) {
                    int g2 = G[pg[i]][x], e2 = E[pe[i]][x]; size_t key = (size_t)g2 * ne + e2; size_t h = (key * 11400714819323198485ULL) >> 40 & (hs - 1); int id;
                    for (;;) { id = ht[h]; if (id < 0 || ((size_t)pg[id] * ne + pe[id]) == key) break; h = (h + 1) & (hs - 1); }
                    if (id < 0) { if (pn == pc) { pc *= 2; pg = realloc(pg, pc * sizeof(int)); pe = realloc(pe, pc * sizeof(int)); pd = realloc(pd, pc * sizeof(int[2])); } pg[pn] = g2; pe[pn] = e2; id = ht[h] = (int)pn++; if (pn > hs / 2) { printf("TOOBIG product\n"); return 1; } }
                    pd[i][x] = id;
                }
                (void)ng;
                if (side == 0) { rd = pd; nrs = (int)pn; n = (int)pn; Lc = pg; Le = pe; } else { rdR = pd; nR_ = (int)pn; Rc = pg; Re = pe; }
                fprintf(stderr, "side %d: %zu states (start -> %d %d)\n", side, pn, pd[0][0], pd[0][1]);
            }
        }
    }
    else {   /* side automata from files: "n" then n lines "d0 d1"; state 0 = start, must have d0 = 0 */
        for (int side = 0; side < 2; side++) {
            FILE *F = fopen(argv[3 + side], "r"); int m; if (!F || fscanf(F, "%d", &m) != 1) return 2;
            int (*t)[2] = malloc(sizeof(int[2]) * m);
            for (int i = 0; i < m; i++) if (fscanf(F, "%d %d", &t[i][0], &t[i][1]) != 2) return 2;
            fclose(F);
            if (t[0][0] != 0) { fprintf(stderr, "side %d: start must loop on 0\n", side); return 2; }
            if (side == 0) { rd = t; nrs = m; } else { rdR = t; nR_ = m; }
        }
        n = nrs;
    }
    if (!rdR) { rdR = rd; nR_ = n; }
    int nR = nR_;
    /* predecessor lists: L (rd, n states) and R (rdR, nR states) */
    int *pcL = calloc(n + 1, sizeof(int)), *pqL = malloc(sizeof(int) * 2 * n), *pxL = malloc(sizeof(int) * 2 * n);
    int *pcR = calloc(nR + 1, sizeof(int)), *pqR = malloc(sizeof(int) * 2 * nR), *pxR = malloc(sizeof(int) * 2 * nR);
    { for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) pcL[rd[q][x] + 1]++;
      for (int q = 0; q < n; q++) pcL[q + 1] += pcL[q];
      int *fill = calloc(n, sizeof(int)); for (int q = 0; q < n; q++) for (int x = 0; x < 2; x++) { int r = rd[q][x]; int k = pcL[r] + fill[r]++; pqL[k] = q; pxL[k] = x; } free(fill); }
    { for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) pcR[rdR[q][x] + 1]++;
      for (int q = 0; q < nR; q++) pcR[q + 1] += pcR[q];
      int *fill = calloc(nR, sizeof(int)); for (int q = 0; q < nR; q++) for (int x = 0; x < 2; x++) { int r = rdR[q][x]; int k = pcR[r] + fill[r]++; pqR[k] = q; pxR[k] = x; } free(fill); }
    size_t N = (size_t)n * 12 * nR;
    if (N > (size_t)(getenv("MAXN") ? atof(getenv("MAXN")) : 6e9)) { printf("TOOBIG\n"); return 1; }
    uint8_t *seen = calloc((N + 7) / 8, 1);
    size_t qcap = 1 << 20, qh = 0, qt = 0; uint64_t *queue = malloc(qcap * 8); uint64_t *par = malloc(qcap * 8); size_t curk = (size_t)-1;
#define IDX(l, h, r) (((size_t)(l) * 12 + (h)) * (size_t)nR + (r))
#define TAPEOK(l, h, r) (!tapeA || (tapeSets[(size_t)(Rc[r]) * tapeAw + (tapeA[Lc[l]][(h) & 1] >> 6)] >> (tapeA[Lc[l]][(h) & 1] & 63) & 1))
#define PUSH(l, h, r) do { if (!TAPEOK(l, h, r)) { leaks++; if (getenv("LEAKPATH") && leaks == 1) { printf("LEAK -> "); pside(0, l); printf(" [%c%d] ", 'A' + (h) / 2, (h) % 2); pside(1, r); printf("\n"); size_t e = curk; int len = 0; while (e != (size_t)-1 && len < atoi(getenv("LEAKPATH"))) { size_t kk = queue[e]; int rr = kk % nR; size_t tt = kk / nR; printf("   "); pside(0, (int)(tt / 12)); printf(" [%c%d] ", 'A' + (int)(tt % 12) / 2, (int)(tt % 12) % 2); pside(1, rr); printf("\n"); e = par[e]; len++; } } if (getenv("WITNESS") && leaks <= 5) printf("  leak: from L%d %c%d R%d by rule -> L%d %c%d R%d\n", (int)(curk == (size_t)-1 ? 0 : (queue[curk] / nR) / 12), 'A' + (int)((queue[curk] / nR) % 12) / 2, (int)((queue[curk] / nR) % 12) % 2, (int)(queue[curk] % nR), (int)(l), 'A' + (h) / 2, (h) % 2, (int)(r)); break; } size_t _k = IDX(l, h, r); if (!(seen[_k >> 3] & (1 << (_k & 7)))) { seen[_k >> 3] |= 1 << (_k & 7); if (qt == qcap) { qcap *= 2; queue = realloc(queue, qcap * 8); par = realloc(par, qcap * 8); } par[qt] = curk; queue[qt++] = _k; } } while (0)
    long long startT = getenv("START_T") ? atoll(getenv("START_T")) : 0;
    if (startT == 0) PUSH(0, 0, 0);
    else {   /* start from the configuration reached after START_T steps (cert_check re-runs these steps itself) */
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
        if (!TAPEOK(ql, 2 * st + tp[p], qr)) { printf("START configuration is outside the tape regex\n"); return 1; }
        PUSH(ql, 2 * st + tp[p], qr); free(tp);
    }
    while (qh < qt) {
        curk = qh; size_t k = queue[qh++]; int r = k % nR; size_t t = k / nR; int h = t % 12; int l = (int)(t / 12);
        int f = h / 2, b = h % 2;
        if (HL[f][b] && getenv("NOHALT")) { static int said; if (!said++) printf("(halting abstract configuration kept, NOHALT)\n"); continue; }
        if (HL[f][b]) {
            printf("HALTREACH abstract=%zu", qt);
            if (getenv("WITNESS")) {   /* the abstract path back to the start, newest first: L-state h R-state */
                printf("\n"); size_t e = curk; int len = 0;
                while (e != (size_t)-1 && len < 400) { size_t kk = queue[e]; int rr = kk % nR; size_t tt = kk / nR; printf("  L%d %c%d R%d\n", (int)(tt / 12), 'A' + (int)(tt % 12) / 2, (int)(tt % 12) % 2, rr); e = par[e]; len++; }
            }
            printf(" leaks=%zu\n", leaks); return 1; }
        int w = W[f][b], g = NX[f][b];
        if (MV[f][b] > 0) { int l2 = rd[l][w]; for (int i = pcR[r]; i < pcR[r + 1]; i++) PUSH(l2, 2 * g + pxR[i], pqR[i]); }
        else              { int r2 = rdR[r][w]; for (int i = pcL[l]; i < pcL[l + 1]; i++) PUSH(pqL[i], 2 * g + pxL[i], r2); }
    }
    /* ---- certificate DFA ---- */
    int DEAD = newstate(0);
    for (int i = 0; i < NL; i++) dl[DEAD][i] = DEAD;
    int L0 = nst; for (int q = 0; q < n; q++) newstate(0);
    for (int q = 0; q < n; q++) { dl[L0 + q][0] = L0 + rd[q][0]; dl[L0 + q][1] = L0 + rd[q][1]; }
    /* subset states for the v part */
    int words = (nR + 63) / 64;
    size_t zcap = 1024, zn = 0; uint64_t *zs = malloc(zcap * words * 8); int *zid = malloc(zcap * sizeof(int));
    size_t zhs = 1 << 20; int *zh = malloc(zhs * sizeof(int)); for (size_t i = 0; i < zhs; i++) zh[i] = -1;
    int *zstack = malloc(sizeof(int) * 1024), zsp = 0, zstcap = 1024;
    uint64_t *tmp = malloc(words * 8);
    /* find-or-add subset; returns DFA state id */
    #define ZFIND(Z, out) do { uint64_t _h = 1469598103934665603ULL; for (int _i = 0; _i < words; _i++) { _h = (_h ^ (Z)[_i]) * 1099511628211ULL; } \
        size_t _s = _h & (zhs - 1); int _found = -1; for (;;) { int _e = zh[_s]; if (_e < 0) break; if (!memcmp(zs + (size_t)_e * words, (Z), words * 8)) { _found = _e; break; } _s = (_s + 1) & (zhs - 1); } \
        if (_found < 0) { if (zn == zcap) { zcap *= 2; zs = realloc(zs, zcap * words * 8); zid = realloc(zid, zcap * sizeof(int)); } \
            memcpy(zs + zn * words, (Z), words * 8); zid[zn] = newstate(((Z)[0] & 1) ? 1 : 0); zh[_s] = (int)zn; _found = (int)zn++; \
            if (zsp == zstcap) { zstcap *= 2; zstack = realloc(zstack, zstcap * sizeof(int)); } zstack[zsp++] = _found; \
            if (zn * 2 > zhs || nst > 20000000) { printf("TOOBIG subsets\n"); return 1; } } \
        (out) = zid[_found]; } while (0)
    for (int q = 0; q < n; q++) for (int h = 0; h < 12; h++) {
        memset(tmp, 0, words * 8); int any = 0;
        for (int r = 0; r < nR; r++) { size_t k = IDX(q, h, r); if (seen[k >> 3] & (1 << (k & 7))) { tmp[r >> 6] |= 1ULL << (r & 63); any = 1; } }
        if (!any) { dl[L0 + q][2 + h] = DEAD; continue; }
        int s; ZFIND(tmp, s); dl[L0 + q][2 + h] = s;
    }
    while (zsp) {
        int e = zstack[--zsp]; int s = zid[e];
        for (int x = 0; x < 2; x++) {
            memset(tmp, 0, words * 8);
            uint64_t *Z = zs + (size_t)e * words;
            for (int p = 0; p < nR; p++) { int r = rdR[p][x]; if (Z[r >> 6] >> (r & 63) & 1) tmp[p >> 6] |= 1ULL << (p & 63); }
            int t2; ZFIND(tmp, t2); Z = zs + (size_t)e * words; dl[s][x] = t2;
        }
        for (int a = 2; a < NL; a++) dl[s][a] = DEAD;
    }
    /* ---- minimise (Moore) over states reachable from L0 (start) ---- */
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
    FILE *O = fopen((fromfile && !tapemode) ? argv[5] : argv[4], "w");
    fprintf(O, "%s\n%d\n", spec, ncl); if (startT) fprintf(O, "START %lld\n", startT);
    for (int s = 0; s < ncl; s++) { int q = order[rep[s]]; fprintf(O, "%d", acc[q]); for (int a = 0; a < NL; a++) fprintf(O, " %d", map[cls[rid[dl[q][a]]]]); fprintf(O, "\n"); }
    fclose(O);
    printf("FOUND n=%d abstract=%zu sides=%d,%d leaks=%zu\n", ncl, qt, n, nR, leaks);
    return 0;
}
