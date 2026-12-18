/* cert_search.c (2026-12-18, bear): search a forward closed-language certificate (cert_check.c format) by the
 * window abstraction: an abstract configuration remembers the last KL cells left of the head (a), the head
 * state and symbol (f,b), and the first KR cells right of the head (c); cells further out are "anything".
 * The abstract reachable set from (0, A,0, 0) is explored; if it contains no halting (f,b), the language
 *        K = { u h(f,b) v :  (last_KL(0^KL u), f, b, first_KR(v 0^KR)) is reachable }
 * is written as a minimised DFA.  Nothing here is trusted: every certificate goes through cert_check.
 *
 *   ./_build/cert_search SPEC KL KR OUTFILE       -> "FOUND n=<states>" / "HALTREACH" / "TOOBIG"
 *   cc -O2 -o _build/cert_search cert_search.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define NL 14
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int KL, KR;
static uint8_t *seen;              /* index ((a << KR) | c) * 12 + h */
static uint64_t *queue; static size_t qh, qt, qcap;

static inline size_t idx(uint32_t a, uint32_t c, int h) { return ((((size_t)a << KR) | c) * 12) + h; }
static int push(uint32_t a, uint32_t c, int h) {
    size_t k = idx(a, c, h);
    if (seen[k]) return 0;
    seen[k] = 1;
    if (qt == qcap) { qcap *= 2; queue = realloc(queue, qcap * sizeof *queue); }
    queue[qt++] = k;
    return 1;
}

/* ---- DFA under construction ---- */
static int nst, cap; static int *acc; static int (*dl)[NL];
static int newstate(int a) { if (nst == cap) { cap = cap ? 2 * cap : 1024; acc = realloc(acc, cap * sizeof *acc); dl = realloc(dl, cap * sizeof *dl); } acc[nst] = a; for (int i = 0; i < NL; i++) dl[nst][i] = -1; return nst++; }

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: cert_search SPEC KL KR OUT\n"); return 2; }
    const char *spec = argv[1]; KL = atoi(argv[2]); KR = atoi(argv[3]);
    if (KL < 1 || KR < 1 || KL + KR > 26) { printf("TOOBIG\n"); return 1; }
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
    }
    uint32_t mL = (1u << KL) - 1, mR = (1u << KR) - 1;
    size_t N = ((size_t)1 << (KL + KR)) * 12;
    seen = calloc(N, 1); qcap = 1 << 16; queue = malloc(qcap * sizeof *queue);
    /* a: bit 0 = the cell just left of the head;  c: bit 0 = the cell just right of the head */
    push(0, 0, 0);
    while (qh < qt) {
        size_t k = queue[qh++]; int h = k % 12; size_t ac = k / 12; uint32_t c = ac & mR, a = (uint32_t)(ac >> KR);
        int f = h / 2, b = h % 2;
        if (HL[f][b]) { printf("HALTREACH\n"); return 1; }
        int w = W[f][b], g = NX[f][b];
        if (MV[f][b] > 0) {   /* u w | head on c0 | c1.. + unknown */
            uint32_t a2 = ((a << 1) | w) & mL; int x = c & 1; uint32_t cs = c >> 1;
            for (int nb = 0; nb < 2; nb++) push(a2, cs | ((uint32_t)nb << (KR - 1)), 2 * g + x);
        } else {               /* unknown + a1.. | head on a0 | w c */
            int x = a & 1; uint32_t as = a >> 1; uint32_t c2 = ((c << 1) | w) & mR;
            for (int nb = 0; nb < 2; nb++) push(as | ((uint32_t)nb << (KL - 1)), c2, 2 * g + x);
        }
    }
    /* ---- build the DFA ----
     * L part: state = window a (last KL cells, newest in bit 0); start = a = 0 (all blank).  Reading x: (a<<1|x)&mL.
     * After the head letter h: a trie over the first KR cells of v (cell j -> bit j of c); acceptance at depth d
     * pads the rest with 0.  Depth KR: ACC/DEAD sink for the remaining v. */
    int DEAD = newstate(0), ACC = newstate(1);
    for (int i = 0; i < NL; i++) { dl[DEAD][i] = DEAD; dl[ACC][i] = (i < 2) ? ACC : DEAD; }
    int L0 = nst; for (uint32_t a = 0; a <= mL; a++) newstate(0);
    /* start state must be index 0 for cert_check: we renumber at output (L0 + 0 -> 0) */
    for (uint32_t a = 0; a <= mL; a++) {
        int s = L0 + a;
        dl[s][0] = L0 + (int)(((a << 1) | 0) & mL); dl[s][1] = L0 + (int)(((a << 1) | 1) & mL);
        for (int h = 0; h < 12; h++) {
            /* any reachable c for (a,h)? */
            int any = 0; for (uint32_t c = 0; c <= mR && !any; c++) any = seen[idx(a, c, h)];
            if (!any) { dl[s][2 + h] = DEAD; continue; }
            /* trie: node(depth d, prefix p) */
            int *lvl = malloc(sizeof(int) * 2), cnt = 1; lvl[0] = newstate(seen[idx(a, 0, h)]);
            dl[s][2 + h] = lvl[0];
            for (int d = 0; d < KR; d++) {
                int *nx = malloc(sizeof(int) * (size_t)cnt * 2);
                for (int i = 0; i < cnt; i++) {
                    int node = lvl[i];
                    for (int x = 0; x < 2; x++) {
                        uint32_t p = (uint32_t)i | ((uint32_t)x << d);       /* prefix of length d+1 */
                        int child;
                        if (d + 1 == KR) child = seen[idx(a, p, h)] ? ACC : DEAD;
                        else child = newstate(seen[idx(a, p, h)]);          /* padded with 0 */
                        dl[node][x] = child; nx[(size_t)i + ((size_t)x << d)] = child;
                    }
                    for (int hh = 2; hh < NL; hh++) dl[node][hh] = DEAD;
                }
                free(lvl); lvl = nx; cnt *= 2;
                if (nst > 40000000) { printf("TOOBIG\n"); return 1; }
            }
            free(lvl);
        }
    }
    /* ---- minimise (Moore partition refinement) over the states reachable from the start ---- */
    int start = L0;
    int *stk = malloc(sizeof(int) * nst), sp = 0, nr = 0;
    int *rid = malloc(sizeof(int) * nst); for (int i = 0; i < nst; i++) rid[i] = -1;
    stk[sp++] = start; rid[start] = nr++;
    int *order = malloc(sizeof(int) * nst); order[0] = start;
    while (sp) { int q = stk[--sp]; for (int i = 0; i < NL; i++) { int r = dl[q][i]; if (rid[r] < 0) { rid[r] = nr; order[nr++] = r; stk[sp++] = r; } } }
    int *cls = malloc(sizeof(int) * nr), *ncls = malloc(sizeof(int) * nr), ncl = 2;
    for (int i = 0; i < nr; i++) cls[i] = acc[order[i]];
    /* refine by signature hashing */
    size_t HS = 1; while (HS < (size_t)nr * 2) HS <<= 1;
    int *htab = malloc(sizeof(int) * HS); int (*sig)[NL + 1] = malloc(sizeof(int[NL + 1]) * nr);
    for (;;) {
        for (int i = 0; i < nr; i++) { sig[i][0] = cls[i]; for (int a = 0; a < NL; a++) sig[i][a + 1] = cls[rid[dl[order[i]][a]]]; }
        for (size_t i = 0; i < HS; i++) htab[i] = -1;
        int m = 0;
        for (int i = 0; i < nr; i++) {
            uint64_t hv = 1469598103934665603ULL; for (int a = 0; a <= NL; a++) { hv ^= (uint64_t)sig[i][a]; hv *= 1099511628211ULL; }
            size_t s = hv & (HS - 1);
            for (;;) {
                if (htab[s] < 0) { htab[s] = i; ncls[i] = m++; break; }
                if (!memcmp(sig[htab[s]], sig[i], sizeof sig[i])) { ncls[i] = ncls[htab[s]]; break; }
                s = (s + 1) & (HS - 1);
            }
        }
        int same = (m == ncl); memcpy(cls, ncls, sizeof(int) * nr); ncl = m;
        if (same) break;
    }
    /* output: class of the start state becomes 0 */
    int *map = malloc(sizeof(int) * ncl), next = 0; for (int i = 0; i < ncl; i++) map[i] = -1;
    map[cls[0]] = next++;
    for (int i = 0; i < nr; i++) if (map[cls[i]] < 0) map[cls[i]] = next++;
    int *rep = malloc(sizeof(int) * ncl); for (int i = 0; i < nr; i++) rep[map[cls[i]]] = i;
    FILE *O = fopen(argv[4], "w");
    fprintf(O, "%s\n%d\n", spec, ncl);
    for (int s = 0; s < ncl; s++) {
        int q = order[rep[s]]; fprintf(O, "%d", acc[q]);
        for (int a = 0; a < NL; a++) fprintf(O, " %d", map[cls[rid[dl[q][a]]]]);
        fprintf(O, "\n");
    }
    fclose(O);
    printf("FOUND n=%d abstract=%zu\n", ncl, qt);
    return 0;
}
