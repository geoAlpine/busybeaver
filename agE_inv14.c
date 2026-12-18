/* agE_inv14.c: like cert_simcheck, but prints the first rejected configuration (first 1..last 1, head marked).
 * Reads a certificate-format DFA (tape_regex.py --cert).  Checks steps T0..N.   ./_build/agE_inv14 CERT N T0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NL 14
static int n, acc[1 << 16], dl[1 << 16][NL];
int main(int argc, char **argv) {
    long long N = atoll(argv[2]), T0 = atoll(argv[3]);
    FILE *F = fopen(argv[1], "r"); char spec[128];
    if (!F || fscanf(F, "%127s %d", spec, &n) != 2) return 2;
    { long pos = ftell(F); char w[16]; long long x; if (fscanf(F, "%15s", w) == 1 && !strcmp(w, "START")) { if (fscanf(F, "%lld", &x) != 1) return 2; } else fseek(F, pos, SEEK_SET); }
    for (int q = 0; q < n; q++) { if (fscanf(F, "%d", &acc[q]) != 1) return 2; for (int a = 0; a < NL; a++) if (fscanf(F, "%d", &dl[q][a]) != 1) return 2; }
    int W[6][2], M[6][2], X[6][2], Hl[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; Hl[f][b] = t[0] == '-'; if (!Hl[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 23; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i <= N; i++) {
        if (i >= T0) {
            long a = lo, b = hi; while (a < p && !t[a]) a++; while (b > p && !t[b]) b--;
            int q = 0; for (long u = a; u <= b; u++) q = dl[q][u == p ? 2 + 2 * st + t[u] : t[u]];
            if (!acc[q]) {
                printf("REJECT %lld: ", i);
                for (long u = a; u <= b; u++) { if (u == p) printf("[%c%d]", 'A' + st, t[u]); else putchar('0' + t[u]); }
                putchar('\n'); return 1;
            }
        }
        if (i == N) break;
        int x = t[p]; if (Hl[st][x]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
        if (p < lo) lo = p;
        if (p > hi) hi = p;
        if (p < 2 || p > 2 * S - 2) { printf("TAPE END %lld\n", i); return 0; }
    }
    printf("OK %lld\n", N); return 0;
}
