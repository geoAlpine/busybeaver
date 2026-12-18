/* agE_wit.c (agent E): explicit breadth-first search of the same abstraction as agE_pds (left side = DFA state
 * from LFILE or window LWIN, right side kept exactly, at most VMAX cells), to print a shortest abstract path
 * to a halting control.  Used only to understand why agE_pds says HALTREACH; proves nothing.
 *   ./_build/agE_wit SPEC VMAX [MAXCONF]      env LWIN / LFILE  (as agE_pds)                          */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int W[6][2], MV[6][2], NX[6][2], HL[6][2], k, nl, (*ldfa)[2]; static char *ldead;
static int lw(int l, int x) { if (ldfa) return ldfa[l][x]; return k == 0 ? 0 : ((l << 1) | x) & (nl - 1); }
typedef struct { int l, f, x, n, par; char v[256]; } Cf;
static Cf *cf; static int ncf, capcf; static int *ht; static size_t hcap;
static uint64_t hh(const Cf *c) { uint64_t h = 1469598103934665603ULL; h = (h ^ c->l) * 1099511628211ULL; h = (h ^ c->f) * 1099511628211ULL; h = (h ^ c->x) * 1099511628211ULL; for (int i = 0; i < c->n; i++) h = (h ^ c->v[i]) * 1099511628211ULL; return h ^ c->n; }
static int find_or_add(Cf *c) {
    while (c->n && !c->v[c->n - 1]) c->n--;
    size_t h = hh(c) & (hcap - 1);
    while (ht[h] >= 0) { Cf *d = &cf[ht[h]]; if (d->l == c->l && d->f == c->f && d->x == c->x && d->n == c->n && !memcmp(d->v, c->v, c->n)) return -1; h = (h + 1) & (hcap - 1); }
    if (ncf == capcf) { capcf = capcf ? 2 * capcf : 1 << 16; cf = realloc(cf, capcf * sizeof(Cf)); }
    cf[ncf] = *c; ht[h] = ncf; return ncf++;
}
static void show(int i) {
    Cf *c = &cf[i]; printf("  l=%d [%c%d]", c->l, 'A' + c->f, c->x); for (int j = 0; j < c->n; j++) putchar('0' + c->v[j]); putchar('\n');
}
int main(int argc, char **argv) {
    const char *spec = argv[1]; int VMAX = atoi(argv[2]); long MAXC = argc > 3 ? atol(argv[3]) : 20000000;
    if (VMAX > 250) VMAX = 250;
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-'; if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; } }
    k = getenv("LWIN") ? atoi(getenv("LWIN")) : 0; nl = 1 << k;
    if (getenv("LFILE")) { FILE *F = fopen(getenv("LFILE"), "r"); if (!F || fscanf(F, "%d", &nl) != 1) return 2; ldfa = malloc(sizeof(int[2]) * nl); for (int i = 0; i < nl; i++) if (fscanf(F, "%d %d", &ldfa[i][0], &ldfa[i][1]) != 2) return 2; }
    if (getenv("LREGEX")) {
        FILE *F = fopen(getenv("LREGEX"), "r"); if (!F || fscanf(F, "%d", &nl) != 1) return 2;
        static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) return 2;
        char *acc = calloc(nl, 1); { char *p = line; for (;;) { char *e; long v = strtol(p, &e, 10); if (e == p) break; acc[v] = 1; p = e; } }
        ldfa = malloc(sizeof(int[2]) * nl); for (int i = 0; i < nl; i++) if (fscanf(F, "%d %d", &ldfa[i][0], &ldfa[i][1]) != 2) return 2;
        char *live = calloc(nl, 1); memcpy(live, acc, nl);
        for (int ch = 1; ch;) { ch = 0; for (int i = 0; i < nl; i++) if (!live[i] && (live[ldfa[i][0]] || live[ldfa[i][1]])) live[i] = ch = 1; }
        ldead = calloc(nl, 1); for (int i = 0; i < nl; i++) ldead[i] = !live[i];
    }
    long long startT = getenv("START_T") ? atoll(getenv("START_T")) : 0;
    hcap = 1 << 26; ht = malloc(hcap * sizeof(int)); memset(ht, -1, hcap * sizeof(int));
    Cf c0 = {0}; c0.par = -1;
    if (startT) {
        long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
        for (long long i = 0; i < startT; i++) { int b = tp[p]; tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b]; if (p < lo) lo = p; if (p > hi) hi = p; }
        int l = 0; for (long u = lo; u < p; u++) l = lw(l, tp[u]);
        long b = hi; while (b > p && !tp[b]) b--;
        c0.l = l; c0.f = st; c0.x = tp[p]; c0.n = (int)(b - p); if (c0.n > 250) { printf("START right side too long\n"); return 2; }
        for (int i = 0; i < c0.n; i++) c0.v[i] = tp[p + 1 + i];
    }
    find_or_add(&c0);
    for (int i = 0; i < ncf && ncf < MAXC; i++) {
        Cf c = cf[i];
        if (HL[c.f][c.x]) {
            printf("HALT reached after %d configurations; path (last 60):\n", ncf);
            int path[100000], np = 0; for (int j = i; j >= 0 && np < 100000; j = cf[j].par) path[np++] = j;
            for (int j = (np > 60 ? 59 : np - 1); j >= 0; j--) show(path[j]);
            return 0;
        }
        int w = W[c.f][c.x], g = NX[c.f][c.x];
        if (MV[c.f][c.x] > 0) {
            Cf d; d.l = lw(c.l, w); d.f = g; d.par = i;
            if (ldead && ldead[d.l]) {
                printf("LEAK: writing %d leaves the regex; path (last 40):\n", w);
                int path[100000], np = 0; for (int j = i; j >= 0 && np < 100000; j = cf[j].par) path[np++] = j;
                for (int j = (np > 40 ? 39 : np - 1); j >= 0; j--) show(path[j]);
                return 0;
            }
            if (c.n) { d.x = c.v[0]; d.n = c.n - 1; memcpy(d.v, c.v + 1, d.n); } else { d.x = 0; d.n = 0; }
            find_or_add(&d);
        } else {
            if (c.n + 1 > VMAX) continue;
            for (int l1 = 0; l1 < nl; l1++) for (int x1 = 0; x1 < 2; x1++) if (lw(l1, x1) == c.l && !(ldead && ldead[l1])) {
                Cf d; d.l = l1; d.f = g; d.x = x1; d.par = i; d.v[0] = w; memcpy(d.v + 1, c.v, c.n); d.n = c.n + 1; find_or_add(&d);
            }
        }
    }
    printf("no halt found (%d configurations)\n", ncf); return 0;
}
