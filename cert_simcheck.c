/* cert_simcheck.c (2026-12-18, bear): a second, independent cross-check of a certificate (cert_check.c format):
 * run the machine from the blank tape for N steps and check that EVERY configuration reached is accepted by
 * the DFA (word = the tape from min(leftmost 1, head) to max(rightmost 1, head), head letter at the head).
 * With a START t line, only the configurations from step t on are checked.
 * It cannot prove anything; it catches a checker bug or a mis-encoded certificate, and it reports HALT if the
 * machine halts within N steps (then the certificate must have failed cert_check).
 *   ./_build/cert_simcheck CERTFILE N        -> OK / BAD <step> / HALT <step>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NL 14
static int n, acc[1 << 16], dl[1 << 16][NL];
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    long long N = atoll(argv[2]);
    FILE *F = fopen(argv[1], "r"); char spec[128];
    if (!F || fscanf(F, "%127s %d", spec, &n) != 2) return 2;
    long long startT = 0;
    { long pos = ftell(F); char w[16]; if (fscanf(F, "%15s", w) == 1 && !strcmp(w, "START")) { if (fscanf(F, "%lld", &startT) != 1) return 2; } else fseek(F, pos, SEEK_SET); }
    for (int q = 0; q < n; q++) { if (fscanf(F, "%d", &acc[q]) != 1) return 2; for (int a = 0; a < NL; a++) if (fscanf(F, "%d", &dl[q][a]) != 1) return 2; }
    int W[6][2], M[6][2], X[6][2], Hl[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; Hl[f][b] = t[0] == '-';
        if (!Hl[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; }
    }
    long S = 1 << 20; unsigned char *t = calloc(2 * S, 1); long p = S, lo1 = S, hi1 = S - 1; int st = 0;
    for (long long i = 0; i <= N; i++) {
        /* check the current configuration */
        long a = p < lo1 ? p : lo1, b = p > hi1 ? p : hi1;
        if (hi1 < lo1) { a = p; b = p; }
        int q = 0;
        for (long u = a; u <= b; u++) q = dl[q][u == p ? 2 + 2 * st + t[u] : t[u]];
        if (i >= startT && !acc[q]) { printf("BAD %lld\n", i); return 1; }
        if (i == N) break;
        int s = t[p];
        if (Hl[st][s]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][s];
        if (t[p]) { if (hi1 < lo1) { lo1 = hi1 = p; } else { if (p < lo1) lo1 = p; if (p > hi1) hi1 = p; } }
        else if (hi1 >= lo1 && (p == lo1 || p == hi1)) { while (lo1 <= hi1 && !t[lo1]) lo1++; while (hi1 >= lo1 && !t[hi1]) hi1--; }
        p += M[st][s]; st = X[st][s];
        if (p < 2 || p > 2 * S - 2) { printf("OK (tape end at %lld)\n", i); return 0; }
    }
    printf("OK %lld\n", N);
    return 0;
}
