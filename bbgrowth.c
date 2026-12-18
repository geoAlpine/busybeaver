/* bbgrowth.c (2026-12-18, bear): how the tape grows.  For each machine (one spec per stdin line) run N
 * steps from blank and print, at t = N/4^k (k = 5..0), the width (cells visited), the number of 1s and
 * the two record counts.  Growth exponents are fitted in Python (census_growth.py).
 *   ./bbgrowth N SPAN < specs      cc -O2 -o _build/bbgrowth bbgrowth.c
 * line out: spec STATUS t:w:ones:nL:nR ...   (STATUS RUN / HALT / OVF) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    long long N = atoll(argv[1]); long span = atol(argv[2]);
    unsigned char *tape = malloc(2 * span);
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) < 41) continue;
        int W[6][2], D[6][2], S[6][2], H[6][2];
        for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) {
            const char *f = line + st * 7 + 3 * k;
            H[st][k] = f[0] == '-';
            W[st][k] = H[st][k] ? 0 : f[0] - '0';
            D[st][k] = f[1] == 'R' ? 1 : -1;
            S[st][k] = H[st][k] ? 0 : f[2] - 'A';
        }
        memset(tape, 0, 2 * span);
        long pos = span, lo = span, hi = span; int st = 0; long long ones = 0, nL = 0, nR = 0;
        long long cps[6]; for (int k = 0; k < 6; k++) cps[k] = N >> (2 * (5 - k));
        int ck = 0; const char *status = "RUN";
        printf("%s", line);
        char buf[1024]; int bl = 0;
        for (long long t = 1; t <= N; t++) {
            int s = tape[pos];
            if (H[st][s]) { status = "HALT"; break; }
            ones += W[st][s] - s;
            tape[pos] = W[st][s]; pos += D[st][s]; st = S[st][s];
            if (pos > hi) { hi = pos; nR++; }
            if (pos < lo) { lo = pos; nL++; }
            if (pos < 1 || pos >= 2 * span - 1) { status = "OVF"; break; }
            while (ck < 6 && t == cps[ck]) {
                bl += snprintf(buf + bl, sizeof buf - bl, " %lld:%ld:%lld:%lld:%lld", t, hi - lo + 1, ones, nL, nR);
                ck++;
            }
        }
        printf(" %s%s\n", status, buf); fflush(stdout);
    }
    return 0;
}
