/* agAY_step.c (agent AY, 2026-12-19): ONE HOME -> next HOME transition of machine #1
 * 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---, from arbitrary HOMEs (any parities, k1 = 0, a = 0 allowed).
 * Own simulator (table written out), HOME recogniser identical in logic to agAU_hunt / agAX_perturb.
 * HOME(a,k,r): tape 1 (001)^a 01 [(001)^ki 0001]_i (0001)^r, head two cells right of the last 1, state D.
 * Next HOME: first time the head reaches a new rightmost cell in state D and the tape is of HOME form (head two right
 * of the last 1).  NOTE: like agAU_hunt the next HOME is the first one; trailing zeros of the list are read as r.
 *
 * Modes (env MODE):
 *   rand  : N random HOMEs. a in 0..AMAX, list length 1..MAXLEN, values 0..MAXV, r in 0..RMAX, all independent.
 *   enum  : all HOMEs with a <= AMAX, r <= RMAX, list length 1..MAXLEN, values 0..MAXV (exhaustive).
 *   stdin : lines "a r k1 .. km"; env TR = number of chained transitions per line (default 1).
 * Per transition it also records cell-level contexts (the hazard is B0/D0 with 111 to the left, AGAX §1 [PROVEN]):
 *   - for every step: (state, read, the 3 cells left of the head) -> counts   (CTX table printed at the end)
 *   - L11: number of steps at which the head is in A or E reading 0 with T[h-1]=1 (a right move that writes 1 next to 1)
 *   - Z: B or D reading 0 with T[h-3]=T[h-2]=1 (the only event that can lead to a halt, AGAY §2), E0 with T[h-1]=1 (impossible
 *     by AGAY Lemma E; sanity check), A0 with T[h-1]=1 (makes a 11 pair on the left side)
 *   - P1 / P3: the two right-move events that every first Z needs (AGAY §2 Theorem R)
 *   - env TURNCTX=1: histogram of the cells T[h-7..h+6] at every A0 with T[h-1]=1 (where a 11 pair is made)
 *   - the maximum over the transition of the length of the 1-run ending at h-1 when the state is B or D and read 0.
 * Output: per HALT / CAP / NOHOME line, and a summary with
 *   predicate counts on the NEXT HOME: k1>=1, #odd<=1, (k1 odd => a>=2), a>=1, I''', and the same for the start.
 * env: N, SEED, AMAX (default 8), MAXLEN (6), MAXV (12), RMAX (4), MAXST (step cap, default 2e8), PRINT=1 (print pairs),
 *      CTX=1 print the context table.
 *   cc -O2 -o _build/agAY_step agAY_step.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char *T; static long CAPN;
static unsigned long long rs = 88172645463325252ULL;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static long K[1 << 20], nk, ha, hr;
static int home(long lo, long h) {
    if (T[h - 2] != 1 || T[h - 1] != 0) return 0;
    long x = lo; while (x < h && !T[x]) x++;
    if (x >= h) return 0;
    long a = 0; nk = 0; long run = 0; int phase = 0; long y = x;
    for (;;) {
        long z = y + 1; while (z < h && !T[z]) z++;
        if (z >= h) break;
        long g = z - y - 1; y = z;
        if (phase == 0) { if (g == 2) a++; else if (g == 1) phase = 1; else return 0; }
        else { if (g == 2) run++; else if (g == 3) { if (nk >= (1 << 20)) return 0; K[nk++] = run; run = 0; } else return 0; }
    }
    if (phase != 1 || run != 0 || nk == 0) return 0;
    hr = 0; while (nk > 1 && K[nk - 1] == 0) { nk--; hr++; }
    ha = a; return 1;
}
static long ctx[6][2][8];
static long long totsteps; static long nL11, maxrun1, nZ, nE0bad, nA0turn11, nP1A, nP1E, nP3;
static long pred_next[8], pred_start[8], ntr, nhalt, ncap, nbig;
static void preds(long a, long *k, long n, long *P) {
    int od = 0; for (long i = 0; i < n; i++) if (k[i] % 2) od++;
    int k1 = n >= 1 && k[0] >= 1, o1 = od <= 1, ka = !(n >= 1 && k[0] % 2) || a >= 2;
    P[0]++; if (k1) P[1]++; if (o1) P[2]++; if (ka) P[3]++; if (a >= 1) P[4]++; if (k1 && o1 && ka) P[5]++;
    if (n >= 1 && k[0] >= 2) P[6]++; if (od == 0) P[7]++;
}
static void pr(long a, long *k, long n, long r) { printf("HOME(%ld,[", a); for (long i = 0; i < n && i < 40; i++) printf(i ? ",%ld" : "%ld", k[i]); if (n > 40) printf(",..."); printf("],%ld)", r); }
static long long MAXST; static int prt; static int lastres; static long *tct; static int tcton;
static void one(long a, long *k, long n, long r) {
    long len = 4 + 3 * a + 2; for (long i = 0; i < n; i++) len += 3 * k[i] + 4; len += 4 * r;
    long need = 8 * len + 1000000; if (need > CAPN) { free(T); CAPN = need; T = malloc(CAPN); }
    memset(T, 0, CAPN);
    long x = CAPN / 2; long lo = x; T[x++] = 1;
    for (long u = 0; u < a; u++) { x += 2; T[x++] = 1; }
    x += 1; T[x++] = 1;
    for (long i = 0; i < n; i++) { for (long u = 0; u < k[i]; u++) { x += 2; T[x++] = 1; } x += 3; T[x++] = 1; }
    for (long i = 0; i < r; i++) { x += 3; T[x++] = 1; }
    long h = x + 1, hi = h; int st = 3; long long t; int res = 0;
    preds(a, k, n, pred_start);
    for (t = 1; t <= MAXST; t++) {
        int b = T[h];
        int c3 = (T[h - 3] << 2) | (T[h - 2] << 1) | T[h - 1]; ctx[st][b][c3]++;
        if ((st == 0 || st == 4) && b == 0 && T[h - 1]) nL11++;
        if ((st == 1 || st == 3) && b == 0 && T[h - 3] && T[h - 2]) nZ++;
        if (st == 4 && b == 0 && T[h - 1]) nE0bad++;
        if ((st == 0 || st == 4) && b == 0 && T[h - 5] && T[h - 4] && !T[h - 2] && !T[h - 1]) { if (st) nP1E++; else nP1A++; }
        if (st == 4 && b == 1 && T[h - 4] && T[h - 3]) nP3++;
        if (st == 0 && b == 0 && T[h - 1]) { nA0turn11++;
            if (tcton) { int key = 0; for (long q = h - 7; q <= h + 6; q++) key = key * 2 + T[q]; tct[key]++; } }
        if ((st == 1 || st == 3) && b == 0) { long q = h - 1, l = 0; while (T[q]) { l++; q--; } if (l > maxrun1) maxrun1 = l; }
        int nx = NX[st][b]; if (nx < 0) { res = 1; break; }
        T[h] = WR[st][b]; h += MV[st][b]; st = nx; if (h < lo) lo = h;
        if (h < 16 || h > CAPN - 16) { res = 3; break; }
        if (h > hi) { hi = h; if (st == 3 && home(lo, h)) { res = 2; break; } }
    }
    totsteps += t; lastres = res;
    if (res == 2) { ntr++; preds(ha, K, nk, pred_next);
        if (prt) { pr(a, k, n, r); printf(" -> "); pr(ha, K, nk, hr); printf(" t=%lld\n", t); } }
    else { if (res == 1) nhalt++; else if (res == 3) nbig++; else ncap++;
        printf("%s ", res == 1 ? "HALT" : res == 3 ? "BIG" : "CAP"); pr(a, k, n, r); printf(" t=%lld\n", t); }
}
int main(void) {
    const char *mode = getenv("MODE") ? getenv("MODE") : "rand";
    long N = getenv("N") ? atol(getenv("N")) : 10000; if (getenv("SEED")) rs ^= strtoull(getenv("SEED"), 0, 10) * 0x9E3779B97F4A7C15ULL;
    long AMAX = getenv("AMAX") ? atol(getenv("AMAX")) : 8, ML = getenv("MAXLEN") ? atol(getenv("MAXLEN")) : 6;
    long MAXV = getenv("MAXV") ? atol(getenv("MAXV")) : 12, RMAX = getenv("RMAX") ? atol(getenv("RMAX")) : 4;
    MAXST = getenv("MAXST") ? atoll(getenv("MAXST")) : 200000000LL; prt = getenv("PRINT") != 0;
    CAPN = 1 << 22; T = malloc(CAPN); tcton = getenv("TURNCTX") != 0; if (tcton) tct = calloc(1 << 14, sizeof(long));
    static long k[1 << 16];
    if (!strcmp(mode, "rand")) {
        for (long c = 0; c < N; c++) {
            long n = 1 + rnd() % ML; for (long i = 0; i < n; i++) k[i] = rnd() % (MAXV + 1);
            long a = rnd() % (AMAX + 1), r = rnd() % (RMAX + 1); one(a, k, n, r);
        }
    } else if (!strcmp(mode, "enum")) {
        for (long n = 1; n <= ML; n++) {
            for (long i = 0; i < n; i++) k[i] = 0;
            for (;;) {
                for (long a = 0; a <= AMAX; a++) for (long r = 0; r <= RMAX; r++) one(a, k, n, r);
                long i = n - 1; while (i >= 0 && k[i] == MAXV) { k[i] = 0; i--; } if (i < 0) break; k[i]++;
            }
        }
    } else {
        static char buf[1 << 20];
        while (fgets(buf, sizeof buf, stdin)) { char *s = buf, *e; long a = strtol(s, &e, 10); if (e == s) continue; s = e;
            long r = strtol(s, &e, 10); if (e == s) continue; s = e; long n = 0;
            for (;;) { long v = strtol(s, &e, 10); if (e == s) break; k[n++] = v; s = e; }
            long TR = getenv("TR") ? atol(getenv("TR")) : 1;   /* chain: follow TR transitions */
            for (long it = 0; it < TR && n; it++) { one(a, k, n, r); if (lastres != 2 || nk > (1 << 15)) break;
                a = ha; r = hr; n = nk; memcpy(k, K, nk * sizeof(long)); } }
    }
    printf("SUMMARY mode=%s transitions=%ld halts=%ld caps=%ld big=%ld steps=%lld\n", mode, ntr, nhalt, ncap, nbig, totsteps);
    const char *nm[8] = {"all", "k1>=1", "odd<=1", "k1odd=>a>=2", "a>=1", "I'''", "k1>=2", "allEven"};
    printf("PRED  name          start      next\n");
    for (int i = 0; i < 8; i++) printf("PRED  %-12s %9ld %9ld\n", nm[i], pred_start[i], pred_next[i]);
    printf("A0/E0 reading 0 with T[h-1]=1: %ld steps;  max 1-run left of B0/D0: %ld\n", nL11, maxrun1);
    printf("Z (B0/D0 with T[h-3]T[h-2]=11): %ld   E0 with T[h-1]=1: %ld   A0 with T[h-1]=1 (makes a 11 pair): %ld\n", nZ, nE0bad, nA0turn11);
    printf("P1 (A0/E0 with T[h-5..h-4]=11, T[h-2..h-1]=00, i.e. a push making 11x001 on the left side): A0 %ld E0 %ld   P3 (E1 with T[h-4..h-3]=11): %ld\n", nP1A, nP1E, nP3);
    if (tcton) for (int key = 0; key < (1 << 14); key++) if (tct[key]) { printf("TURN11 ");
        for (int q = 13; q >= 0; q--) { if (q == 6) printf("[A]"); printf("%d", (key >> q) & 1); } printf(" %ld\n", tct[key]); }
    if (getenv("CTX")) for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) for (int c = 0; c < 8; c++) if (ctx[s][b][c])
        printf("CTX %c%d left=%d%d%d %ld\n", 'A' + s, b, (c >> 2) & 1, (c >> 1) & 1, c & 1, ctx[s][b][c]);
    return 0;
}
