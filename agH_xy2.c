/* agH_xy.c (agent H, round 7): candidate 3 read as two binary numbers.
 * Home moment: state A reading 1 with cells p+1..p+4 = 0101 (and the transition to C).
 * X = left counter: digit i (i = 0 least significant) is cell p-5(i+1); every digit word p-5(i+1)..p-5i-1 is v0000.
 * Y = right counter: digit i is cell p+5+2i, its partner p+6+2i is 1; the right part ends at the last cell (a 1).
 * For each home moment the tool checks the word formats and that X and Y both went up by exactly 1 since the
 * previous home moment (bit arrays, any length).  It prints every epoch (when the number of left digits changes)
 * with X, Y in binary (MSB first) and the right tail.   ./agH_xy SPEC N  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXB 4096
static int inc_eq(const unsigned char *a, int na, const unsigned char *b, int nb) {  /* b == a + 1 ? (LSB first, lengths = digit counts) */
    unsigned char t[MAXB + 2]; int n = na; memcpy(t, a, na); int i = 0; while (i < n && t[i]) t[i++] = 0;
    if (i == n) t[n++] = 1; else t[i] = 1;
    int m = n > nb ? n : nb; for (int k = 0; k < m; k++) { int x = k < n ? t[k] : 0, y = k < nb ? b[k] : 0; if (x != y) return 0; }
    return 1;
}
int main(int c, char **v) {
    const char *s = v[1]; long long N = atoll(v[2]);
    int W[6][2], M[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; M[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 20; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int st = 0;
    static long long lastt = -1; static long hist[64][64][4]; static long long hv[64][64][4];
    static unsigned char X[MAXB], Y[MAXB], PX[MAXB], PY[MAXB]; int nx = 0, ny = 0, pnx = -1, pny = -1;
    long long homes = 0, bad = 0, badfmt = 0;
    for (long long i = 0; i < N; i++) {
        int x = t[p];
        if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        if (st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
            int ok = 1; nx = 0; long q = p - 5;
            while (q >= lo) { if (t[q + 1] | t[q + 2] | t[q + 3] | t[q + 4]) ok = 0; X[nx++] = t[q]; q -= 5; }
            if (q + 5 != lo) { /* the leftmost word must start at lo */ long r; for (r = lo; r < q + 5; r++) if (t[r]) ok = 0; }
            while (nx > 0 && !X[nx - 1]) nx--;
            ny = 0; q = p + 5; while (q + 1 <= hi) { if (t[q + 1] != 1) ok = 0; Y[ny++] = t[q]; q += 2; }
            int tail = (int)(hi - q + 1);   /* cells after the last full pair */
            if (!ok) badfmt++;
            else {
                homes++;
                if (pnx >= 0 && !(inc_eq(PX, pnx, X, nx) && inc_eq(PY, pny, Y, ny))) { bad++; }
                else if (pnx >= 0 && getenv("STEPS")) { int cx = 0, cy = 0; while (cx < pnx && PX[cx]) cx++; while (cy < pny && PY[cy]) cy++;
                    long long dt = i - lastt; int slot = 0; while (slot < 4 && hist[cx][cy][slot] && hv[cx][cy][slot] != dt) slot++;
                    if (slot < 4) { hist[cx][cy][slot]++; hv[cx][cy][slot] = dt; } }
                lastt = i;
                if (pnx >= 0 && (nx != pnx || ny != pny)) {
                    printf("t=%lld home#%lld  nX=%d (was %d)  nYcells=%d tail=%d\n  X=", i, homes, nx, pnx, ny, tail);
                    for (int k = nx - 1; k >= 0; k--) putchar('0' + X[k]);
                    printf("\n  Y="); for (int k = ny - 1; k >= 0; k--) putchar('0' + Y[k]);
                    printf("\n  prevX="); for (int k = pnx - 1; k >= 0; k--) putchar('0' + PX[k]);
                    printf("\n  prevY="); for (int k = pny - 1; k >= 0; k--) putchar('0' + PY[k]); printf("\n");
                    fflush(stdout);
                }
                memcpy(PX, X, nx); pnx = nx; memcpy(PY, Y, ny); pny = ny;
            }
        }
        t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    printf("homes %lld, not +1 %lld, bad format %lld\n", homes, bad, badfmt);
    if (getenv("STEPS")) for (int a = 0; a < 64; a++) for (int b = 0; b < 64; b++) for (int k = 0; k < 4; k++) if (hist[a][b][k]) printf("cx=%d cy=%d dt=%lld n=%ld\n", a, b, hv[a][b][k], hist[a][b][k]);
    return 0;
}
