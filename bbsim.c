/* bbsim.c -- the hot loop of residual_census.ratio() in C (2026-12-18, bear).
 *
 * Python stays the analysis: this only simulates and reports the width RECORDS that ratio() would
 * look at, so the ratio / label logic is not duplicated (bbsim.py rebuilds ratio()'s result).
 *
 *   ./bbsim N SPAN < specs.txt
 *
 * Per input line (one machine spec, bbchallenge text "1RB0RE_..._0RA1RE", '-' at the write symbol
 * = halt) one output line:
 *
 *   spec STATUS nL nR | L i:t:w:f ... | R i:t:w:f ...
 *
 * STATUS = RUN (ran N steps) / HALT / OVF (head left [1, 2*SPAN-1)), exactly as ratio() returns.
 * nL, nR = total number of left / right records.  Only records ratio() can select are printed:
 * record i (0-based) with f bit0 = (i == 0 || t_i - t_{i-1} > 0.25 * t_{i-1}),
 *                          bit1 = (i == 0 || t_i - t_{i-1} > 1.0  * t_{i-1}).
 * (The gap test compares with the IMMEDIATELY preceding record, so filtering does not change it.)
 * Semantics follow residual_census.ratio() line by line: halt is checked before writing; the record
 * is taken after the move; the overflow test comes after the records.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { long long t, w; int f; long long i; } Rec;

static int parse(const char *s, int W[6][2], int D[6][2], int S[6][2], int H[6][2]) {
    /* 6 blocks of 6 chars separated by '_' */
    if (strlen(s) < 41) return 0;
    for (int st = 0; st < 6; st++) {
        const char *b = s + st * 7;
        for (int k = 0; k < 2; k++) {
            const char *f = b + 3 * k;
            if (f[0] == '-') { H[st][k] = 1; W[st][k] = 0; D[st][k] = 0; S[st][k] = 0; continue; }
            H[st][k] = 0;
            W[st][k] = f[0] - '0';
            D[st][k] = (f[1] == 'R') ? 1 : -1;
            S[st][k] = f[2] - 'A';
            if (W[st][k] < 0 || W[st][k] > 1 || S[st][k] < 0 || S[st][k] > 5) return 0;
        }
    }
    return 1;
}

static Rec *push(Rec *v, long long *n, long long *cap, long long t, long long w) {
    if (*n == *cap) { *cap = *cap ? *cap * 2 : 1024; v = realloc(v, (size_t)*cap * sizeof(Rec)); }
    v[*n].t = t; v[*n].w = w; v[*n].i = *n; v[*n].f = 0; (*n)++;
    return v;
}

static void dump(const char *side, Rec *v, long long n) {
    printf(" | %s", side);
    for (long long i = 0; i < n; i++) {
        int f = 0;
        if (i == 0) f = 3;
        else {
            double gap = (double)(v[i].t - v[i - 1].t), prev = (double)v[i - 1].t;
            if (gap > 0.25 * prev) f |= 1;
            if (gap > 1.0 * prev) f |= 2;
        }
        if (f) printf(" %lld:%lld:%lld:%d", i, v[i].t, v[i].w, f);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: bbsim N SPAN < specs\n"); return 2; }
    long long N = atoll(argv[1]), span = atoll(argv[2]);
    unsigned char *tape = malloc((size_t)(2 * span));
    char line[256];
    Rec *L = NULL, *R = NULL; long long capL = 0, capR = 0;
    while (fgets(line, sizeof line, stdin)) {
        char *sp = strtok(line, " \t\r\n");
        if (!sp) continue;
        int W[6][2], D[6][2], S[6][2], H[6][2];
        if (!parse(sp, W, D, S, H)) { printf("%s BAD 0 0 | L | R\n", sp); continue; }
        memset(tape, 0, (size_t)(2 * span));
        long long pos = span, mx = 0, mn = 0, nL = 0, nR = 0;
        int st = 0; const char *status = "RUN";
        for (long long t = 1; t <= N; t++) {
            int c = tape[pos];
            if (H[st][c]) { status = "HALT"; break; }
            int nst = S[st][c];
            tape[pos] = (unsigned char)W[st][c];
            pos += D[st][c]; st = nst;
            long long r = pos - span;
            if (r > mx) { mx = r; R = push(R, &nR, &capR, t, mx - mn); }
            if (r < mn) { mn = r; L = push(L, &nL, &capL, t, mx - mn); }
            if (pos < 1 || pos >= 2 * span - 1) { status = "OVF"; break; }
        }
        printf("%s %s %lld %lld", sp, status, nL, nR);
        dump("L", L, nL);
        dump("R", R, nR);
        printf("\n");
    }
    free(tape); free(L); free(R);
    return 0;
}
