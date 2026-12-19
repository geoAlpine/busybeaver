/* revS_check.c (reviewer S, 2026-12-19): independent checks of the hand-argued [PROVEN?] parts of AGP_2026-12-19
 * for candidate 1  1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---.  Written from scratch (no code shared with agK_/agP_).
 *
 *   ./revS_check rules TRIALS SEED   random instances of CYC0 / CYC1 / CYC1Z / OVF0 / OVF1 with random context
 *                                    beyond the window: exact step count and exact result tape
 *   ./revS_check skip  TRIALS SEED   random clean homes (random N, X, z, Y, random misaligned rest at rho):
 *                                    K = min(2^N-1-X, 2^(JMAX+1)-1-(Y mod 2^(JMAX+1))), run the machine itself for
 *                                    44K + 8(pc X - pc(X+K)) + 6(pc Y - pc(Y+K)) steps; must be state A at the same
 *                                    cell with the tape of (X+K, Y+K) and the rest unchanged, and every lap boundary
 *                                    in between must be a home (A on 0 at h)
 *   ./revS_check chain TRIALS SEED   overflow homes  $ 11 (11)^N z 1011 [A0] (100)^b 0 <ctx>  with ctx random
 *                                    (CTX = cells after R index 3b; mode env PRE=0: ctx starts at R 3b+1,
 *                                    PRE=1: R 3b+1 forced 0, ctx from 3b+2); run until F is first entered and
 *                                    compare the bit F reads with the AGP prediction
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
static int Wr[6][2], Mv[6][2], Nx[6][2], Hl[6][2];
#define SPAN (1L << 20)
static unsigned char tp[SPAN];
static unsigned long long rs = 88172645463325252ULL;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int bit(void) { return (int)(rnd() >> 33) & 1; }

/* run k steps from (p, st); returns 0 ok, 1 halted (then *p, *st at the halting read) */
static int run(long *p, int *st, long long k) {
    for (long long i = 0; i < k; i++) {
        int b = tp[*p]; if (Hl[*st][b]) return 1;
        tp[*p] = Wr[*st][b]; *p += Mv[*st][b]; *st = Nx[*st][b];
        if (*p < 4 || *p > SPAN - 4) { fprintf(stderr, "tape\n"); exit(2); }
    }
    return 0;
}
static int t1(unsigned long long x) { int c = 0; while (x & 1) { c++; x >>= 1; } return c; }
static int pcnt(unsigned long long x) { return __builtin_popcountll(x); }

/* fill: left part from the home h going left: 1011 at h-4..h-1, z at h-5, digit i at h-7-2i (x) / h-6-2i (1) */
static void put_left(long h, int z, int N, unsigned long long X) {
    tp[h - 1] = 1; tp[h - 2] = 1; tp[h - 3] = 0; tp[h - 4] = 1; tp[h - 5] = z;
    for (int i = 0; i < N; i++) { tp[h - 6 - 2 * i] = 1; tp[h - 7 - 2 * i] = (X >> i) & 1; }
}

static int rules(long trials) {
    long bad = 0;
    for (long tr = 0; tr < trials; tr++) {
        int kind = rnd() % 5, n = rnd() % 9, m = rnd() % 9;
        memset(tp, 0, SPAN); long h = SPAN / 2;
        /* random context everywhere first; the pattern overwrites its window */
        for (long q = h - 200; q <= h + 200; q++) tp[q] = bit();
        long Lext, Rext; long long steps; int dh;
        unsigned char want[401];
        if (kind <= 2) {                 /* CYC0 (z=0), CYC1 (z=1, n>=1), CYC1Z (z=1, n=0) */
            int z = kind == 0 ? 0 : 1; if (kind == 1 && n == 0) n = 1; if (kind == 2) n = 0;
            /* L: 01 (11)^n z 1011 ; R: 0 (100)^m 0 */
            tp[h - 1] = 1; tp[h - 2] = 1; tp[h - 3] = 0; tp[h - 4] = 1; tp[h - 5] = z;
            for (int i = 0; i < n; i++) { tp[h - 6 - 2 * i] = 1; tp[h - 7 - 2 * i] = 1; }
            tp[h - 6 - 2 * n] = 1; tp[h - 7 - 2 * n] = 0;
            tp[h] = 0; for (int j = 0; j < m; j++) { tp[h + 1 + 3 * j] = 1; tp[h + 2 + 3 * j] = 0; tp[h + 3 + 3 * j] = 0; } tp[h + 1 + 3 * m] = 0;
            Lext = 2 * n + 7; Rext = 3 * m + 1;
            for (long q = -200; q <= 200; q++) want[q + 200] = tp[h + q];
            for (int i = 0; i < n; i++) want[200 - 7 - 2 * i] = 0;   /* (11)^n -> (01)^n */
            want[200 - 7 - 2 * n] = 1;                                  /* 01 -> 11 */
            for (int j = 0; j < m; j++) want[200 + 1 + 3 * j] = 0; want[200 + 1 + 3 * m] = 1;
            steps = 30 + 8LL * n + 6LL * m; dh = 0;
        } else {                         /* OVF0 / OVF1: left blank beyond the prefix */
            int z = kind == 3 ? 0 : 1; int mm = kind == 3 ? m + 1 : m;   /* number of right 1-digits */
            for (long q = h - 200; q < h; q++) tp[q] = 0;
            put_left(h, z, n, (1ULL << n) - 1); tp[h - 6 - 2 * n] = 1; tp[h - 7 - 2 * n] = 1;   /* prefix 11 */
            tp[h] = 0; for (int j = 0; j < mm; j++) { tp[h + 1 + 3 * j] = 1; tp[h + 2 + 3 * j] = 0; tp[h + 3 + 3 * j] = 0; } tp[h + 1 + 3 * mm] = 0;
            Lext = 2 * n + 7; Rext = 3 * mm + 1;
            for (long q = -200; q <= 200; q++) want[q + 200] = tp[h + q];
            if (z == 0) {   /* -> $ 11 01^(n+1) 1 1011 [A0] 0^(3m+2) 1, home h+1 */
                long h2 = h + 1;
                for (long q = h - 200; q <= h + Rext; q++) want[q - h + 200] = 0;
                long c = h2 - 1; want[c - h + 200] = 1; want[c - 1 - h + 200] = 1; want[c - 2 - h + 200] = 0; want[c - 3 - h + 200] = 1; want[c - 4 - h + 200] = 1;
                for (int i = 0; i < n + 1; i++) { want[h2 - 6 - 2 * i - h + 200] = 1; want[h2 - 7 - 2 * i - h + 200] = 0; }
                want[h2 - 6 - 2 * (n + 1) - h + 200] = 1; want[h2 - 7 - 2 * (n + 1) - h + 200] = 1;
                want[h2 + 1 + 3 * m + 2 - h + 200] = 1;   /* old R index 3(m+1) */
                steps = 49 + 8LL * n + 6LL * m; dh = 1;
            } else {        /* -> $ 11 01^n 0 1011 [A0] 0^(3m+1) 1, home h-1 */
                long h2 = h - 1;
                for (long q = h - 200; q <= h + Rext; q++) want[q - h + 200] = 0;
                long c = h2 - 1; want[c - h + 200] = 1; want[c - 1 - h + 200] = 1; want[c - 2 - h + 200] = 0; want[c - 3 - h + 200] = 1; want[c - 4 - h + 200] = 0;
                for (int i = 0; i < n; i++) { want[h2 - 6 - 2 * i - h + 200] = 1; want[h2 - 7 - 2 * i - h + 200] = 0; }
                want[h2 - 6 - 2 * n - h + 200] = 1; want[h2 - 7 - 2 * n - h + 200] = 1;
                want[h + 1 + 3 * m - h + 200] = 1;
                steps = 25 + 8LL * n + 6LL * m; dh = -1;
            }
        }
        (void)Lext;
        long p = h; int st = 0;
        /* the lap must not pass through a home-like point earlier than 'steps'? (not required); just run */
        int hal = run(&p, &st, steps);
        int ok = !hal && st == 0 && p == h + dh && tp[p] == 0;
        for (long q = -200; q <= 200 && ok; q++) if (tp[h + q] != want[q + 200]) ok = 0;
        if (!ok) { if (bad < 10) printf("RULES MISMATCH kind=%d n=%d m=%d\n", kind, n, m); bad++; }
    }
    printf("rules: %ld trials, %ld mismatches\n", trials, bad);
    return bad != 0;
}

static int skip(long trials) {
    long bad = 0, nontriv = 0;
    for (long tr = 0; tr < trials; tr++) {
        memset(tp, 0, SPAN); long h = SPAN / 2;
        int N = 1 + rnd() % 12, z = bit();
        unsigned long long X = rnd() & ((1ULL << N) - 1);
        int D = 1 + rnd() % 14;   /* aligned digits present */
        unsigned long long Y = rnd() & ((1ULL << D) - 1);
        /* rest: either none, or a misaligned 1 at rho = 3J+1 or 3J+2 (J >= 0) followed by random cells */
        long rho = -1; if (rnd() % 4) { int J = rnd() % (D + 1); rho = 3L * J + 1 + bit(); }
        put_left(h, z, N, X); tp[h - 6 - 2 * N] = 1; tp[h - 7 - 2 * N] = 1;
        tp[h] = 0;
        for (int j = 0; j < D; j++) tp[h + 1 + 3 * j] = (Y >> j) & 1;
        if (rho >= 0) {
            for (long r = rho; r < 3L * D + 40; r++) tp[h + 1 + r] = bit();
            tp[h + 1 + rho] = 1;
            /* digits of Y at R >= rho are part of the rest now: recompute Y from aligned cells below rho */
            Y = 0; for (long r = 0; r < rho; r += 3) Y |= (unsigned long long)tp[h + 1 + r] << (r / 3);
        }
        /* K exactly as described: JMAX = largest j with 3j+2 < rho (or none -> -1) */
        unsigned long long K = (1ULL << N) - 1 - X;
        if (rho >= 0) {
            long jmax = -1; while (3 * (jmax + 1) + 2 < rho) jmax++;
            if (jmax < 0) K = 0;
            else { unsigned long long lowY = Y & ((1ULL << (jmax + 1)) - 1); unsigned long long kk = (1ULL << (jmax + 1)) - 1 - lowY; if (kk < K) K = kk; }
        }
        unsigned char save[3000]; for (long q = -1400; q < 1600; q++) save[q + 1400] = tp[h + q];
        /* run lap by lap, checking each lap boundary is a home with the predicted lap length */
        long p = h; int st = 0; long long tot = 0; int ok = 1;
        for (unsigned long long k = 0; k < K && ok; k++) {
            long long L = 30 + 8LL * t1(X + k) + 6LL * t1(Y + k);
            if (run(&p, &st, L) || st != 0 || p != h || tp[p]) ok = 0;
            tot += L;
        }
        long long pred = 44LL * (long long)K + 8LL * (pcnt(X) - pcnt(X + K)) + 6LL * (pcnt(Y) - pcnt(Y + K));
        if (tot != pred) ok = 0;
        /* expected tape: save with X+K, Y+K written back */
        unsigned long long X2 = X + K, Y2 = Y + K;
        for (int i = 0; i < N; i++) save[h - 7 - 2 * i - h + 1400] = (X2 >> i) & 1;
        for (int j = 0; j < 64 && (j < D || (Y2 >> j)); j++) { long r = 3L * j; if (rho >= 0 && r >= rho) break; save[r + 1 + 1400] = (Y2 >> j) & 1; }
        for (long q = -1400; q < 1600 && ok; q++) if (tp[h + q] != save[q + 1400]) ok = 0;
        if (K) nontriv++;
        if (!ok) { if (bad < 10) printf("SKIP MISMATCH N=%d z=%d X=%llu Y=%llu rho=%ld K=%llu\n", N, z, X, Y, rho, K); bad++; }
    }
    printf("skip: %ld trials (%ld with K >= 1), %ld mismatches\n", trials, nontriv, bad);
    return bad != 0;
}

/* AGP prediction for the first F read after a clean overflow:  returns 1 (F reads 1 = halt), 0 (F reads 0),
 * -1 (no prediction).  For z = 1, b <= N-1 the prediction is "E meets the residue-1 1 first" (not checked here). */
static int predict(int z, int N, int b, int pre) {
    if (z == 0) { if (b >= N + 2) return 1; if (b >= 1) return pre ? 0 : -1; return -1; }
    if (N >= 1 && b == N) return 1; if (b >= N + 1) return 0; return -1;
}
static int chain(long trials, int pre) {
    long bad = 0, tested = 0, cex = 0;
    for (long tr = 0; tr < trials; tr++) {
        memset(tp, 0, SPAN); long h = SPAN / 2;
        int N = rnd() % 8, z = bit(), b = rnd() % (N + 5);
        put_left(h, z, N, (1ULL << N) - 1); tp[h - 6 - 2 * N] = 1; tp[h - 7 - 2 * N] = 1;
        tp[h] = 0; for (int j = 0; j < b; j++) tp[h + 1 + 3 * j] = 1; tp[h + 1 + 3 * b] = 0;
        long r0 = 3L * b + 1; if (pre) { tp[h + 1 + r0] = 0; r0++; }
        int dense = rnd() % 3;   /* context density: 0 sparse, 1 half, 2 blank */
        for (long r = r0; r < r0 + 3L * N + 60; r++) tp[h + 1 + r] = dense == 2 ? 0 : dense == 1 ? bit() : (rnd() % 8 == 0);
        int pr = predict(z, N, b, pre);
        long p = h; int st = 0; long long i; int fread = -1, ctx31 = tp[h + 1 + 3 * b + 1];
        for (i = 0; i < 50000000LL; i++) {
            int bb = tp[p];
            if (st == 5) { fread = bb; break; }
            if (Hl[st][bb]) break;
            tp[p] = Wr[st][bb]; p += Mv[st][bb]; st = Nx[st][bb];
        }
        if (pr < 0) {
            /* z = 0, 1 <= b <= N+1 with R 3b+1 free: report how often a 1 there makes the first F read a 1 */
            if (z == 0 && b >= 1 && b <= N + 1 && !pre) { if (fread == 1) cex++; if ((fread == 1) != (ctx31 == 1)) { if (bad < 10) printf("CHAIN z=0 b=%d N=%d: F read %d but R(3b+1)=%d\n", b, N, fread, ctx31); bad++; } tested++; }
            continue;
        }
        tested++;
        if (fread != pr) { if (bad < 10) printf("CHAIN MISMATCH z=%d N=%d b=%d pre=%d: first F read %d, predicted %d (steps %lld)\n", z, N, b, pre, fread, pr, i); bad++; }
    }
    printf("chain PRE=%d: %ld trials, %ld tested, %ld mismatches, %ld runs where F first reads 1 with z=0, 1<=b<=N+1\n", pre, trials, tested, bad, cex);
    return bad != 0;
}

int main(int c, char **v) {
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = SP + s * 7 + 3 * k; Hl[s][k] = f[0] == '-'; Wr[s][k] = Hl[s][k] ? 0 : f[0] - '0'; Mv[s][k] = f[1] == 'R' ? 1 : -1; Nx[s][k] = Hl[s][k] ? 0 : f[2] - 'A'; }
    if (c < 4) { fprintf(stderr, "usage\n"); return 2; }
    long trials = atol(v[2]); rs ^= strtoull(v[3], 0, 10) * 0x9E3779B97F4A7C15ULL; for (int i = 0; i < 10; i++) rnd();
    if (!strcmp(v[1], "rules")) return rules(trials);
    if (!strcmp(v[1], "skip")) return skip(trials);
    if (!strcmp(v[1], "chain")) return chain(trials, getenv("PRE") ? atoi(getenv("PRE")) : 1);
    return 2;
}
