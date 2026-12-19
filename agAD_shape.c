/* agAD_shape.c (agent AD, 2026-12-19): machine #1 from the blank tape; at every D right-turn print a SHAPE of the tape:
 * the tape is cut into words (cut before a 0 that follows a 1); 001 -> b, 0001 -> T, 011 -> c, 0111 -> S, 01 -> o,
 * any other word w -> [w]; then runs b+ -> b, c+ -> c; then "bT" -> R and "cS" -> C, runs of R / C collapsed to R / C;
 * the head is "|".  Prints "step shape".   ./_build/agAD_shape MAXSTEPS   (env EVERY=k: only every k-th D turn) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t; static char sbuf[1 << 22], s2[1 << 22];
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]);
    long span = 1L << 26; t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int st = 0, dir = 0;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (dir > 0 && d < 0 && st == 3) {
            long f = lo; while (f < hi && !t[f]) f++; long l = hi; while (l > p && !t[l]) l--;
            long n = 0; long q = f; int headdone = 0;
            while (q <= l) { long q0 = q; char w[64]; int wl = 0; if (!headdone && q >= p) { sbuf[n++] = '|'; headdone = 1; }
                w[wl++] = '0' + t[q++]; while (q <= l && !(t[q] == 0 && t[q - 1] == 1) && !(q == p && !headdone)) { if (wl < 60) w[wl++] = '0' + t[q]; q++; } w[wl] = 0; (void)q0;
                char ch = 0; if (!strcmp(w, "001")) ch = 'b'; else if (!strcmp(w, "0001")) ch = 'T'; else if (!strcmp(w, "011")) ch = 'c'; else if (!strcmp(w, "0111")) ch = 'S'; else if (!strcmp(w, "01")) ch = 'o';
                if (ch) { if (!((ch == 'b' || ch == 'c') && n && sbuf[n - 1] == ch)) sbuf[n++] = ch; }
                else { sbuf[n++] = '['; for (int u = 0; w[u]; u++) sbuf[n++] = w[u]; sbuf[n++] = ']'; }
                if (n > (1 << 22) - 100) break; }
            if (!headdone) sbuf[n++] = '|';
            sbuf[n] = 0;
            /* bT -> R, cS -> C, collapse */
            long m = 0; for (long u = 0; u < n; u++) { char ch = sbuf[u];
                if (ch == 'b' && sbuf[u + 1] == 'T') { ch = 'R'; u++; } else if (ch == 'c' && sbuf[u + 1] == 'S') { ch = 'C'; u++; }
                if ((ch == 'R' || ch == 'C' || ch == 'T' || ch == 'S') && m && s2[m - 1] == ch) continue; s2[m++] = ch; }
            s2[m] = 0; printf("%lld %s\n", i, s2);
        }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
