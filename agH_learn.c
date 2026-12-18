/* agH_learn.c (agent H): learn a k-testable DFA for the left and the right contexts (read AWAY from the head)
 * from the orbit between T0 and T1 (every STRIDE-th step).  States per side: prefixes of length < k-1 (start =
 * empty prefix), then the last k-1 cells read.  A transition exists iff the prefix / k-gram was observed
 * (contexts padded with blank cells); missing ones go to a dead state.  Accepting = k-1 more blanks are allowed.
 *   ./agH_learn SPEC T0 T1 STRIDE k OUT     prints the start states of L and R. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char seenp[2][1 << 12], seeng[2][1 << 12];   /* prefix (len,bits) and k-grams */
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]), STR = atoll(v[4]); int k = atoi(v[5]);
    int W[6][2], M[6][2], S[6][2], H[6][2];
    for (int st = 0; st < 6; st++) for (int b = 0; b < 2; b++) { const char *f = s + st * 7 + 3 * b; H[st][b] = f[0] == '-'; W[st][b] = H[st][b] ? 0 : f[0] - '0'; M[st][b] = f[1] == 'R' ? 1 : -1; S[st][b] = H[st][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 23; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int st = 0;
    for (long long i = 0; i <= T1; i++) {
        if (i >= T0 && (i - T0) % STR == 0) {
            for (int sd = 0; sd < 2; sd++) {
                int dir = sd ? 1 : -1; long start = sd ? p + 1 : p - 1; unsigned g = 0; int n = 0;
                for (long q = start;; q += dir) {
                    int b = (q >= lo && q <= hi) ? t[q] : 0;
                    g = ((g << 1) | b) & ((1u << k) - 1); n++;
                    if (n <= k - 1) seenp[sd][(1u << n) | (g & ((1u << n) - 1))] = 1;
                    if (n >= k) seeng[sd][g] = 1;
                    if ((sd ? q > hi : q < lo) && n >= k && (sd ? q - hi : lo - q) > k) break;
                }
            }
        }
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
    /* states: per side, prefixes (len 0..k-2) id = (1<<len)|bits, full (len k-1) */
    if (getenv("KGRAM")) {   /* prefix-free: states 1 + side*2^(k-1) + bits (bits = last k-1 cells read, newest lowest) */
        int n1 = 1 << (k - 1), nq = 1 + 2 * n1; int d[1100][2], acc[1100]; d[0][0] = d[0][1] = 0;
        for (int sd = 0; sd < 2; sd++) for (int b = 0; b < n1; b++) for (int x = 0; x < 2; x++) {
            unsigned g = (b << 1) | x; d[1 + sd * n1 + b][x] = seeng[sd][g] ? 1 + sd * n1 + (g & (n1 - 1)) : 0; }
        for (int q = 0; q < nq; q++) { int s2 = q; for (int j = 0; j < k + 1; j++) s2 = d[s2][0]; acc[q] = s2 != 0; }
        FILE *o = fopen(v[6], "w"); fprintf(o, "%d\n", nq); for (int q = 0; q < nq; q++) fprintf(o, "%d %d %d\n", acc[q], d[q][0], d[q][1]); fclose(o);
        printf("states %d (k-gram)\n", nq); return 0;
    }
    int id[2][1 << 12]; int nq = 1; /* state 0 = dead */
    for (int sd = 0; sd < 2; sd++) for (int len = 0; len <= k - 1; len++) for (unsigned b = 0; b < (1u << len); b++) {
        unsigned key = (1u << len) | b;
        if (len < k - 1 && !(len == 0 || seenp[sd][key])) { id[sd][key] = 0; continue; }
        id[sd][key] = nq++;
    }
    int d[512][2], acc[512]; d[0][0] = d[0][1] = 0; acc[0] = 0;
    for (int sd = 0; sd < 2; sd++) for (int len = 0; len <= k - 1; len++) for (unsigned b = 0; b < (1u << len); b++) {
        unsigned key = (1u << len) | b; int q = id[sd][key]; if (!q) continue;
        for (int x = 0; x < 2; x++) {
            if (len < k - 1) { unsigned nk = (1u << (len + 1)) | (b << 1) | x; int ok = len + 1 < k - 1 ? seenp[sd][nk] : seenp[sd][nk]; d[q][x] = ok ? id[sd][nk] : 0; }
            else { unsigned g = (b << 1) | x; d[q][x] = seeng[sd][g] ? id[sd][(1u << (k - 1)) | (g & ((1u << (k - 1)) - 1))] : 0; }
        }
    }
    for (int q = 0; q < nq; q++) { int s2 = q; for (int j = 0; j < k + 1; j++) s2 = d[s2][0]; acc[q] = s2 != 0; }
    FILE *o = fopen(v[6], "w"); fprintf(o, "%d\n", nq); for (int q = 0; q < nq; q++) fprintf(o, "%d %d %d\n", acc[q], d[q][0], d[q][1]); fclose(o);
    printf("states %d  startL %d startR %d\n", nq, id[0][1], id[1][1]);
    return 0;
}
