/* agH_ychain.c (agent H, round 8): candidate 3, the chain of Y overflows across frames.
 * Home of frame G: tape = [X words v0000, MSB first] G [A on 1] 0101 [Y pairs v1, LSB first] tail.
 * Start: a home (X, Y, W, G, tail).  Each event: run the real machine step by step until three consecutive homes of
 * one frame G' with Y going up by 1 each time; the X step between them is the frame's rate r (observed).  Then jump
 * exactly (binary arithmetic) to the home of that frame with Y = 2^W - 2:  X += r (2^W - 2 - Y),  and repeat.
 * The jump assumes the frame keeps the rate r until Y = 2^W - 1 (checked only by the C runs of agH_gap.c).
 *   ./agH_ychain SPEC X Y G TAIL EVENTS CAP GAPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NB 20000
static int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
static void addmul(unsigned char *X, int *nx, const unsigned char *D, int nd, int r) {   /* X += r*D, little endian */
    for (int rep = 0; rep < r; rep++) { int c = 0, n = (*nx > nd ? *nx : nd) + 1; for (int i = 0; i < n; i++) { int s = (i < *nx ? X[i] : 0) + (i < nd ? D[i] : 0) + c; X[i] = s & 1; c = s >> 1; } *nx = n; while (*nx > 0 && !X[*nx - 1]) (*nx)--; }
}
int main(int c, char **v) {
    const char *s = v[1];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    static unsigned char X[NB], Y[NB]; int nx, ny, W; char G[16], TL[16];
    { const char *a = v[2]; nx = strlen(a); for (int i = 0; i < nx; i++) X[i] = a[nx - 1 - i] - '0'; while (nx && !X[nx - 1]) nx--; }
    { const char *a = v[3]; W = strlen(a); for (int i = 0; i < W; i++) Y[i] = a[W - 1 - i] - '0'; }
    strcpy(G, strcmp(v[4], "-") ? v[4] : ""); strcpy(TL, v[5]);
    int EV = atoi(v[6]); long long CAP = atoll(v[7]);
    char gaps[16][64]; int ng = 0; { char *q = strdup(v[8]); for (char *g = strtok(q, ","); g; g = strtok(0, ",")) strcpy(gaps[ng++], g); }
    long span = 1L << 22; unsigned char *t = malloc(2 * span);
    int rate = 1;
    for (int e = 0; e <= EV; e++) {
        if (e > 0) {   /* jump to Y = 2^W - 2 */
            static unsigned char D[NB]; int nd = W; for (int i = 0; i < W; i++) D[i] = Y[i] ^ 1;   /* 2^W - 1 - Y */
            { int i = 0; while (i < nd && !D[i]) D[i++] = 1; if (i < nd) D[i] = 0; } while (nd && !D[nd - 1]) nd--;   /* minus 1 */
            addmul(X, &nx, D, nd, rate);
            for (int i = 0; i < W; i++) Y[i] = i ? 1 : 0;
            printf("event %d: jump in frame \"%s\" (rate %d), %d-bit count; X_pre has %d bits, W=%d\n", e, G, rate, nd, nx, W);
            if (getenv("PX")) { printf("  X_pre="); for (int u = nx - 1; u >= 0; u--) putchar(48 + X[u]); printf(" G=%s tail=%s\n", G, TL); }
        }
        /* build */
        memset(t, 0, 2 * span); long p = span, lo, hi, q; int lg = strlen(G);
        lo = span - lg - 5L * nx; for (int i = 0; i < nx; i++) t[span - lg - 5L * (i + 1)] = X[i];
        if (nx == 0) lo = span - lg; for (int i = 0; i < lg; i++) t[span - lg + i] = G[i] - '0';
        t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; q = p + 5;
        for (int i = 0; i < W; i++) { t[q] = Y[i]; t[q + 1] = 1; q += 2; }
        for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
        hi = q - 1; int st = 0; long long i;
        static unsigned char PXg[16][NB], PYg[16][NB]; int pnxg[16], pnyg[16], seeng[16], prateg[16], okrateg[16]; long long pt = 0; for (int g = 0; g < 16; g++) { seeng[g] = 0; prateg[g] = -1; okrateg[g] = 0; }
        for (i = 0; i < CAP; i++) {
            int x = t[p];
            if (Hl[st][x]) { printf("  HALT after %lld steps of the event\n", i); return 1; }
            if (st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
                if (getenv("DUMP") && e == atoi(getenv("DUMP")) && i % 1000 < 1000) { static int nd = 0; if (nd++ % atoi(getenv("EVERY")) == 0) { fprintf(stderr, "t=%lld left:", i); for (long z = p - 60; z < p; z++) fputc(48 + t[z], stderr); fprintf(stderr, " | right:"); for (long z = p; z < p + 30 && z <= hi; z++) fputc(48 + t[z], stderr); fprintf(stderr, " hi-p=%ld\n", hi - p); } }
                for (int g = 0; g < ng; g++) {
                    /* an entry may list alternatives a|b|c (one frame whose gap word changes from home to home) */
                    int L = -1, ok = 0; { char tmp[64]; strcpy(tmp, gaps[g]); char *sv; for (char *a = strtok_r(tmp, "|", &sv); a && !ok; a = strtok_r(0, "|", &sv)) {
                        const char *aa = strcmp(a, "-") ? a : ""; int la = strlen(aa), o2 = 1; for (int k = 0; k < la; k++) if (t[p - la + k] != aa[k] - '0') o2 = 0;
                        /* the word just left of the gap must begin a 0000 tail: cell p-la-1 must be 0 */
                        if (o2 && t[p - la - 1] == 0) { ok = 1; L = la; } } }
                    if (!ok) continue;
                    static unsigned char cx[NB], cy[NB]; long r = p - L - 5; int n1 = 0; while (r >= lo) { if (t[r + 1] | t[r + 2] | t[r + 3] | t[r + 4]) ok = 0; cx[n1++] = t[r]; r -= 5; }
                    for (long z = lo; z < r + 5; z++) if (t[z]) ok = 0;
                    long z = p + 5; int n2 = 0; while (z + 1 <= hi && t[z + 1] == 1) { cy[n2++] = t[z]; z += 2; }
                    if (hi - z + 1 > 3 || !ok) continue;
                    while (n1 && !cx[n1 - 1]) n1--;
                    /* compare with the previous home of the same frame: Y+1 ? X + r ? */
                    int good = 0, rr = -1;
                    unsigned char *PX = PXg[g], *PY = PYg[g]; int pnx = pnxg[g], pny = pnyg[g];
                    if (seeng[g] && n2 == pny) {
                        /* Y == PY + 1 */
                        static unsigned char a[NB]; memcpy(a, PY, pny); int k = 0; while (k < pny && a[k]) a[k++] = 0; int yinc = 0; if (k < pny) { a[k] = 1; yinc = !memcmp(a, cy, n2); }
                        if (yinc) { /* X - PX small? try r = 1..4 */
                            for (int rt = 1; rt <= 4 && rr < 0; rt++) { static unsigned char b[NB]; int nb2 = pnx; memcpy(b, PX, pnx); static unsigned char one[1] = {1}; addmul(b, &nb2, one, 1, rt); if (nb2 == n1 && !memcmp(b, cx, n1)) rr = rt; }
                            good = rr > 0;
                        }
                    }
                    if (getenv("DBG")) fprintf(stderr, "home t=%lld g=%d n1=%d n2=%d good=%d rr=%d\n", i, g, n1, n2, good, rr);
                    if (good && rr == prateg[g]) okrateg[g]++; else okrateg[g] = good ? 1 : 0;
                    prateg[g] = good ? rr : -1;
                    seeng[g] = 1; memcpy(PX, cx, n1); pnxg[g] = n1; memcpy(PY, cy, n2); pnyg[g] = n2; pt = i;
                    if (okrateg[g] >= 3) {
                        for (int k = 0; k < L; k++) G[k] = '0' + t[p - L + k]; G[L] = 0; rate = rr; nx = n1; memcpy(X, cx, n1); W = n2; memcpy(Y, cy, n2);
                        int tl = 0; for (; z <= hi; z++) TL[tl++] = '0' + t[z]; TL[tl] = 0;
                        int ytop = W - 1; while (ytop > 0 && !Y[ytop]) ytop--;
                        printf("  settled after %lld steps: frame [%s] gap \"%s\" rate %d, X %d bits, W=%d, Y=", i, gaps[g], G, rate, nx, W);
                        for (int u = ytop; u >= 0; u--) putchar('0' + Y[u]); printf(" tail=%s\n", TL); fflush(stdout);
                        goto next;
                    }
                }
            }
            t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
            if (p < 3 || p > 2 * span - 3) { printf("  tape limit\n"); return 2; }
        }
        printf("  not settled within %lld steps\n", CAP); return 3;
      next:;
        (void)pt;
    }
    return 0;
}
