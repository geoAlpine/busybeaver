/* agC_kwin2.c (agent C, 2026-12-18): like agC_kwin.c, but the first automaton is a CERTIFICATE (14 letters, e.g. from
 * tape_regex.py --cert; its START line is ignored), so K = { words of that certificate } AND head windows.
 * was agC_kwin.c: certificate DFA (cert_check format) for
 *    K = { u h v : the tape u b v is in the tape DFA A (tape_regex.py), and (last k cells of u, h, first k cells of v)
 *          is in the window set WFILE }      (cells beyond the tape count as 0, so K is blank-invariant)
 * WFILE lines: "Xb llll|rrrr" (agC_ctx output; extra columns ignored).  Moore-minimised.  A guess only:
 * cert_check decides.     ./agC_kwin SPEC AFILE WFILE k START OUT        (START 0: none) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NL 14
static int m, *Aacc, (*A)[NL], k, K;
static unsigned char *allow;            /* allow[(h*K + l)*K + r] */
static unsigned char *pre;              /* pre[((h*K+l)*(k+1)+j)*K + r]: some allowed window starts with the j bits r */
/* state codes: phase 0: (a, l) ; phase 1: (a, l, h, j, r) j<k right bits read ; phase 2: (a) window ok ; dead */
typedef struct { int ph, a, l, h, j, r; } St;
static St *sv; static int ns, cap; static int *hk; static int hcap = 1 << 22;
static unsigned hs(St s) { return ((((s.ph * 1315423911u + s.a) * 2654435761u + s.l) * 97u + s.h) * 31u + s.j) * 1000003u + s.r; }
static int id(St s) { unsigned x = hs(s) & (hcap - 1); for (;;) { int i = hk[x]; if (i < 0) break; if (!memcmp(&sv[i], &s, sizeof s)) return i; x = (x + 1) & (hcap - 1); }
    if (ns == cap) { cap = cap ? 2 * cap : 4096; sv = realloc(sv, cap * sizeof *sv); } sv[ns] = s; hk[x] = ns; return ns++; }
static int okend(St s) {  /* accept at end of word: pad with zeros */
    if (s.ph == 3) return 0;
    if (s.ph == 0) return 0;  /* no head letter */
    int a = s.a; if (!Aacc[a]) return 0;
    if (s.ph == 2) return 1;
    int r = s.r; for (int j = s.j; j < k; j++) r = r << 1;
    return allow[((size_t)s.h * K + s.l) * K + r];
}
int main(int c, char **v) {
    const char *spec = v[1]; k = atoi(v[4]); K = 1 << k; long long startT = atoll(v[5]);
    static char line[1 << 16];
    FILE *F = fopen(v[2], "r"); char sp[128]; if (!F || fscanf(F, "%127s %d", sp, &m) != 2) return 2;
    { long pos = ftell(F); char w[16]; long long tt; if (fscanf(F, "%15s", w) == 1 && !strcmp(w, "START")) { if (fscanf(F, "%lld", &tt) != 1) return 2; } else fseek(F, pos, SEEK_SET); }
    Aacc = calloc(m, sizeof(int)); A = malloc(sizeof(int[NL]) * m);
    for (int i = 0; i < m; i++) { if (fscanf(F, "%d", &Aacc[i]) != 1) return 2; for (int x = 0; x < NL; x++) if (fscanf(F, "%d", &A[i][x]) != 1) return 2; } fclose(F);
    allow = calloc((size_t)12 * K * K, 1); pre = calloc((size_t)12 * K * (k + 1) * K, 1);
    F = fopen(v[3], "r"); char hb[8], w[64]; int nw = 0;
    while (fscanf(F, "%7s %63s", hb, w) == 2) { fgets(line, sizeof line, F);
        int h = 2 * (hb[0] - 'A') + (hb[1] - '0'), l = 0, r = 0; for (int i = 0; i < k; i++) l = l * 2 + (w[i] - '0'); for (int i = 0; i < k; i++) r = r * 2 + (w[k + 1 + i] - '0');
        allow[((size_t)h * K + l) * K + r] = 1; nw++;
        for (int j = 0; j <= k; j++) pre[(((size_t)h * K + l) * (k + 1) + j) * K + (r >> (k - j))] = 1; }
    fclose(F);
    hk = malloc(sizeof(int) * hcap); memset(hk, -1, sizeof(int) * hcap);
    St s0 = {0, 0, 0, 0, 0, 0}; id(s0); St dead = {3, 0, 0, 0, 0, 0}; int D = id(dead);
    int (*dl)[NL] = NULL; int dcap = 0;
    for (int i = 0; i < ns; i++) {
        if (i >= dcap) { dcap = dcap ? 2 * dcap : 4096; dl = realloc(dl, dcap * sizeof *dl); }
        St s = sv[i];
        for (int x = 0; x < NL; x++) {
            St t = dead; int sym = x < 2 ? x : (x - 2) & 1, h = x - 2;
            if (s.ph == 0) {
                if (x < 2) { t = s; t.a = A[s.a][x]; t.l = ((s.l << 1) | x) & (K - 1); }
                else { t.ph = 1; t.a = A[s.a][x]; t.l = s.l; t.h = h; t.j = 0; t.r = 0;
                       if (!pre[(((size_t)h * K + s.l) * (k + 1) + 0) * K + 0]) t = dead; }
            } else if (s.ph == 1) {
                if (x < 2) { int r = (s.r << 1) | x, j = s.j + 1;
                    if (!pre[(((size_t)s.h * K + s.l) * (k + 1) + j) * K + r]) t = dead;
                    else if (j == k) { t.ph = 2; t.a = A[s.a][x]; t.l = t.h = t.j = t.r = 0; }
                    else { t = s; t.a = A[s.a][x]; t.j = j; t.r = r; } }
            } else if (s.ph == 2) { if (x < 2) { t = s; t.a = A[s.a][x]; } }
            dl[i][x] = id(t);
            if (ns > 3000000) { printf("too many states\n"); return 1; }
        }
    }
    /* Moore minimisation */
    int *cl = malloc(sizeof(int) * ns), *nc = malloc(sizeof(int) * ns), ncl = 0;
    for (int i = 0; i < ns; i++) cl[i] = okend(sv[i]);
    ncl = 2;
    for (;;) {
        /* signature hash table */
        int hc = 1; while (hc < 4 * ns) hc <<= 1; int *tab = malloc(sizeof(int) * hc); memset(tab, -1, sizeof(int) * hc); int nn = 0;
        for (int i = 0; i < ns; i++) {
            unsigned long long hh = cl[i] * 1469598103934665603ULL; for (int x = 0; x < NL; x++) hh = (hh ^ cl[dl[i][x]]) * 1099511628211ULL;
            unsigned p = hh & (hc - 1);
            for (;;) { int j = tab[p]; if (j < 0) { tab[p] = i; nc[i] = nn++; break; }
                int same = cl[j] == cl[i]; for (int x = 0; same && x < NL; x++) same = cl[dl[j][x]] == cl[dl[i][x]];
                if (same) { nc[i] = nc[j]; break; } p = (p + 1) & (hc - 1); }
        }
        free(tab);
        int stable = nn == ncl; memcpy(cl, nc, sizeof(int) * ns); ncl = nn; if (stable) break;
    }
    /* renumber so that the start (state 0) is class 0 */
    int *ren = malloc(sizeof(int) * ncl); for (int i = 0; i < ncl; i++) ren[i] = -1; int r = 0; int *rep = malloc(sizeof(int) * ncl);
    ren[cl[0]] = r; rep[r++] = 0; for (int i = 0; i < ns; i++) if (ren[cl[i]] < 0) { ren[cl[i]] = r; rep[r++] = i; }
    FILE *O = fopen(v[6], "w"); fprintf(O, "%s\n%d\n", spec, ncl); if (startT > 0) fprintf(O, "START %lld\n", startT);
    for (int q = 0; q < ncl; q++) { int i = rep[q]; fprintf(O, "%d", okend(sv[i])); for (int x = 0; x < NL; x++) fprintf(O, " %d", ren[cl[dl[i][x]]]); fprintf(O, "\n"); }
    fclose(O); printf("windows %d, raw states %d, certificate states %d\n", nw, ns, ncl); return 0;
}
