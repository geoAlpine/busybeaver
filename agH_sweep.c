/* agH_sweep.c (2026-12-18, bear, agent H): find the UNIFORM SWEEPS of a machine in its real orbit and write
 * them as INDUCTION rules for rule_check.
 *   right sweep  q | w^n   ->  q u^n |      (q on the first cell of w crosses it and leaves to the right in q)
 *   left sweep   q w^n | c ->  q | c u^n    (q on c, with w to the left, ends on the cell left of it, again
 *                                            reading c, in q, with u written behind)
 * Candidates: at sampled steps the cells next to the head that repeat a word w (period <= 6, >= MINREP times).
 * Each candidate is tested on the isolated word (C); only uniform ones are written.  rule_check checks them.
 *   ./agH_sweep SPEC T0 T1 STRIDE MINREP OUT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
typedef struct { int q, dir, len, c; char w[8]; } Cand;
static Cand cand[4096]; static int nc;
static int have(const Cand *x) {
    for (int i = 0; i < nc; i++) if (cand[i].q == x->q && cand[i].dir == x->dir && cand[i].len == x->len && cand[i].c == x->c && !memcmp(cand[i].w, x->w, x->len)) return 1;
    return 0;
}
/* test: returns steps k (>0) and output u, or 0 if not uniform */
static long test(const Cand *x, char *u) {
    int L = x->len; char t[16]; memcpy(t, x->w, L); int h, q = x->q; long k = 0;
    if (x->dir > 0) {
        h = 0;
        while (h >= 0 && h < L) {
            int b = t[h]; if (HL[q][b]) return 0;
            t[h] = W[q][b]; h += MV[q][b]; q = NX[q][b]; if (++k > 10000) return 0;
        }
        if (h != L || q != x->q) return 0;
        memcpy(u, t, L); return k;
    } else {
        t[L] = x->c; h = L;
        for (;;) {
            if (h < 0 || h > L) return 0;
            if (k > 0 && h == 0 && q == x->q && t[0] == x->c) break;
            int b = t[h]; if (HL[q][b]) return 0;
            t[h] = W[q][b]; h += MV[q][b]; q = NX[q][b]; if (++k > 10000) return 0;
        }
        memcpy(u, t + 1, L); return k;
    }
}
static int primitive(const char *w, int L) { for (int p = 1; p < L; p++) if (L % p == 0) { int ok = 1; for (int i = p; i < L; i++) if (w[i] != w[i - p]) ok = 0; if (ok) return 0; } return 1; }
int main(int argc, char **argv) {
    const char *s = argv[1]; long long T0 = atoll(argv[2]), T1 = atoll(argv[3]), STR = atoll(argv[4]); int MINREP = atoi(argv[5]);
    for (int st = 0; st < 6; st++) for (int b = 0; b < 2; b++) { const char *f = s + st * 7 + 3 * b; HL[st][b] = f[0] == '-'; W[st][b] = HL[st][b] ? 0 : f[0] - '0'; MV[st][b] = f[1] == 'R' ? 1 : -1; NX[st][b] = HL[st][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 23; unsigned char *t = calloc(2 * span, 1); long p = span; int st = 0;
    for (long long i = 0; i <= T1; i++) {
        if (i >= T0 && (i - T0) % STR == 0) {
            for (int L = 1; L <= 6; L++) {
                /* right: cells p .. p+L*MINREP-1 periodic */
                int ok = 1; for (int j = L; j < L * MINREP; j++) if (t[p + j] != t[p + j - L]) ok = 0;
                if (ok) { Cand x = {st, 1, L, 0, {0}}; for (int j = 0; j < L; j++) x.w[j] = t[p + j];
                          if (primitive(x.w, L) && !have(&x) && nc < 4096) cand[nc++] = x; }
                ok = 1; for (int j = L; j < L * MINREP; j++) if (t[p - 1 - j] != t[p - 1 - j + L]) ok = 0;
                if (ok) { Cand x = {st, -1, L, t[p], {0}}; for (int j = 0; j < L; j++) x.w[j] = t[p - L + j];
                          if (primitive(x.w, L) && !have(&x) && nc < 4096) cand[nc++] = x; }
            }
        }
        int b = t[p]; if (HL[st][b]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][b]; p += MV[st][b]; st = NX[st][b];
    }
    FILE *o = fopen(argv[6], "w"); fprintf(o, "# uniform sweeps found by agH_sweep.c\nSPEC %s\n", s);
    int nr = 0;
    for (int i = 0; i < nc; i++) {
        char u[16]; long k = test(&cand[i], u); if (!k) continue;
        Cand *x = &cand[i]; char ws[8], us[8]; for (int j = 0; j < x->len; j++) { ws[j] = '0' + x->w[j]; us[j] = '0' + u[j]; } ws[x->len] = us[x->len] = 0;
        if (x->dir > 0) {
            fprintf(o, "RULE rs_%c_%s INDUCTION n\nP %c | %s^n\nQ %c %s^n |\nBASE\nINDSTEP\nSTEP %ld\nAPPLY rs_%c_%s\nEND\n", 'A' + x->q, ws, 'A' + x->q, ws, 'A' + x->q, us, k, 'A' + x->q, ws);
        } else {
            fprintf(o, "RULE ls_%c_%s_%d INDUCTION n\nP %c %s^n | %d\nQ %c | %d %s^n\nBASE\nINDSTEP\nSTEP %ld\nAPPLY ls_%c_%s_%d\nEND\n", 'A' + x->q, ws, x->c, 'A' + x->q, ws, x->c, 'A' + x->q, x->c, us, k, 'A' + x->q, ws, x->c);
        }
        printf("%s %c %s%s -> %s (%ld steps per copy)\n", x->dir > 0 ? "right" : "left ", 'A' + x->q, ws, x->dir > 0 ? "" : (x->c ? " |1" : " |0"), us, k);
        nr++;
    }
    fclose(o); printf("candidates %d, uniform %d\n", nc, nr);
    return 0;
}
