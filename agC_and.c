/* agC_and.c (agent C, 2026-12-18): intersection of two certificate DFAs (cert_check format, 14 letters), reachable
 * product, Moore-minimised.  The START line of the first file is kept.   ./agC_and C1 C2 OUT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NL 14
typedef struct { char spec[128]; int n; long long start; int *acc; int (*d)[NL]; } Cert;
static int load(const char *f, Cert *c) { FILE *F = fopen(f, "r"); if (!F || fscanf(F, "%127s %d", c->spec, &c->n) != 2) return 0; c->start = 0;
    long pos = ftell(F); char w[16]; if (fscanf(F, "%15s", w) == 1 && !strcmp(w, "START")) { if (fscanf(F, "%lld", &c->start) != 1) return 0; } else fseek(F, pos, SEEK_SET);
    c->acc = malloc(sizeof(int) * c->n); c->d = malloc(sizeof(int[NL]) * c->n);
    for (int q = 0; q < c->n; q++) { if (fscanf(F, "%d", &c->acc[q]) != 1) return 0; for (int a = 0; a < NL; a++) if (fscanf(F, "%d", &c->d[q][a]) != 1) return 0; } fclose(F); return 1; }
int main(int argc, char **argv) {
    Cert a, b; if (!load(argv[1], &a) || !load(argv[2], &b)) { fprintf(stderr, "bad input\n"); return 2; }
    long N = (long)a.n * b.n; int *id = malloc(sizeof(int) * N); for (long i = 0; i < N; i++) id[i] = -1;
    long *pr = malloc(sizeof(long) * N); int ns = 0; id[0] = 0; pr[ns++] = 0;
    int (*d)[NL] = malloc(sizeof(int[NL]) * N); int *acc = malloc(sizeof(int) * N);
    for (int i = 0; i < ns; i++) { int p = pr[i] / b.n, q = pr[i] % b.n; acc[i] = a.acc[p] && b.acc[q];
        for (int x = 0; x < NL; x++) { long t = (long)a.d[p][x] * b.n + b.d[q][x]; if (id[t] < 0) { id[t] = ns; pr[ns++] = t; } d[i][x] = id[t]; } }
    int *cl = malloc(sizeof(int) * ns), *nc = malloc(sizeof(int) * ns), ncl = 2; for (int i = 0; i < ns; i++) cl[i] = acc[i];
    for (;;) { int hc = 1; while (hc < 4 * ns) hc <<= 1; int *tab = malloc(sizeof(int) * hc); memset(tab, -1, sizeof(int) * hc); int k = 0;
        for (int i = 0; i < ns; i++) { unsigned long long h = cl[i] * 1469598103934665603ULL + 1; for (int x = 0; x < NL; x++) h = (h ^ cl[d[i][x]]) * 1099511628211ULL;
            unsigned s = h & (hc - 1); for (;;) { int j = tab[s]; if (j < 0) { tab[s] = i; nc[i] = k++; break; } int same = cl[j] == cl[i]; for (int x = 0; same && x < NL; x++) same = cl[d[j][x]] == cl[d[i][x]]; if (same) { nc[i] = nc[j]; break; } s = (s + 1) & (hc - 1); } }
        free(tab); int stable = k == ncl; memcpy(cl, nc, sizeof(int) * ns); ncl = k; if (stable) break; }
    int *rep = malloc(sizeof(int) * ncl); for (int i = ns - 1; i >= 0; i--) rep[cl[i]] = i;   /* rep of class of state 0 is 0 -> class ids: cl[0] may not be 0 */
    int *rn = malloc(sizeof(int) * ncl); for (int i = 0; i < ncl; i++) rn[i] = -1; int r = 0; rn[cl[0]] = r++; for (int i = 0; i < ns; i++) if (rn[cl[i]] < 0) rn[cl[i]] = r++;
    int *inv = malloc(sizeof(int) * ncl); for (int c = 0; c < ncl; c++) inv[rn[c]] = rep[c];
    FILE *O = fopen(argv[3], "w"); fprintf(O, "%s\n%d\n", a.spec, ncl); if (a.start) fprintf(O, "START %lld\n", a.start);
    for (int q = 0; q < ncl; q++) { int i = inv[q]; fprintf(O, "%d", acc[i]); for (int x = 0; x < NL; x++) fprintf(O, " %d", rn[cl[d[i][x]]]); fprintf(O, "\n"); }
    fclose(O); printf("product %d states -> %d\n", ns, ncl); return 0;
}
