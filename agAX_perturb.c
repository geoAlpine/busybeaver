/* agAX_perturb.c (agent AX, 2026-12-19): parity-perturbation test of INTERMEDIATE tapes of machine #1
 * 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Question: is "never halts" a property of the tape that only depends on run lengths mod m (above a threshold)?
 * If a regular closed language excluding the halt exists (cert_check type), then for some n, changing the length of a
 * run of a repeated word w^c (c >= n) by a multiple of n! keeps the tape inside the language (pumping), so the
 * perturbed configuration must not halt either.  Here n! is replaced by DELTA (2, 4, ...).
 * Method: random HOME(a,k,r) inside I''' (own RNG, env SEED), run a random number of steps (1..TPICK, crossing HOMEs if
 * they come), cut the tape into words (a cut before every 0 that follows a 1: 1, 01, 001, 0001, 011, 0111, ...), take a
 * random maximal run w^c (c >= CMIN, not containing the head cell), replace it by w^(c+DELTA) (DELTA may be negative,
 * then c + DELTA >= CMIN is required), move the head if the run is left of it, and run on for NH more HOMEs.
 * Output per bad case: "HALT"/"EXIT" with the seed HOME, the step, the run (word, c, place relative to the head).
 * Summary: OK / HALT / EXIT / CAP counts.
 * env: N (cases, default 10000), SEED, TPICK (default 300000), DELTA (default 2), CMIN (default 3), NH (default 3),
 *      MAXST (step cap after the perturbation, default 2e8), MAXLEN (list length, default 12), MAXV (default 20),
 *      ODDP (percent of seeds with one odd element, default 50), VERB=1 prints the perturbed tape for bad cases.
 *   cc -O2 -o _build/agAX_perturb agAX_perturb.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define CAP (1L << 24)
static unsigned char T[CAP], U[CAP];
static unsigned long long rs = 88172645463325252ULL;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static long K[1 << 20], nk, ha, hr;
static int home(long lo, long h) {   /* same recogniser as agAU_hunt */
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
static int inside(long a, long *k, long n) {
    if (n < 1 || k[0] < 1) return 0;
    int od = 0; for (long i = 0; i < n; i++) if (k[i] % 2) od++;
    if (od > 1) return 0;
    if (k[0] % 2 && a < 2) return 0;
    return 1;
}
static void ptape(long lo, long hi, long h, int st) {
    long a = lo; while (a < h && !T[a]) a++;
    long b = hi; while (b > h && !T[b]) b--;
    char prev[256] = "", cur[256]; int cnt = 0; long q = a;
    while (q <= b) { int n = 0; if (q == h) { n += sprintf(cur, "<%c>", 'A' + st); } cur[n++] = '0' + T[q++];
        while (q <= b && !(T[q] == 0 && T[q - 1] == 1) && n < 200) { if (q == h) n += sprintf(cur + n, "<%c>", 'A' + st); cur[n++] = '0' + T[q++]; } cur[n] = 0;
        if (!strcmp(cur, prev)) cnt++; else { if (cnt) printf(cnt > 1 ? " %s^%d" : " %s", prev, cnt); strcpy(prev, cur); cnt = 1; } }
    if (cnt) printf(cnt > 1 ? " %s^%d" : " %s", prev, cnt);
    printf("\n");
}
int main(void) {
    long N = getenv("N") ? atol(getenv("N")) : 10000; if (getenv("SEED")) rs ^= strtoull(getenv("SEED"), 0, 10) * 0x9E3779B97F4A7C15ULL;
    long TPICK = getenv("TPICK") ? atol(getenv("TPICK")) : 300000; long DELTA = getenv("DELTA") ? atol(getenv("DELTA")) : 2;
    long CMIN = getenv("CMIN") ? atol(getenv("CMIN")) : 3; long NH = getenv("NH") ? atol(getenv("NH")) : 3;
    long long MAXST = getenv("MAXST") ? atoll(getenv("MAXST")) : 200000000LL; int ML = getenv("MAXLEN") ? atoi(getenv("MAXLEN")) : 12;
    int MAXV = getenv("MAXV") ? atoi(getenv("MAXV")) : 20; int ODDP = getenv("ODDP") ? atoi(getenv("ODDP")) : 50; int anypar = getenv("ANYPAR") ? atoi(getenv("ANYPAR")) : 0, nopert = getenv("NOPERT") != 0;
    int wordsmode = getenv("WORDS") ? atoi(getenv("WORDS")) : 0; int WI = getenv("WI") ? atoi(getenv("WI")) : 3, WJ = getenv("WJ") ? atoi(getenv("WJ")) : 3;
    int verb = getenv("VERB") ? atoi(getenv("VERB")) : 0;
    long nok = 0, nhalt = 0, nexit = 0, ncap = 0, nskip = 0, seedhalt = 0;
    for (long cs = 0; cs < N; cs++) {
        rnd();
        long m = 1 + rnd() % ML, k[64]; for (long i = 0; i < m; i++) k[i] = 2 * (rnd() % (MAXV / 2 + 1));
        if (k[0] == 0) k[0] = 2;
        if ((long)(rnd() % 100) < ODDP) { long i = rnd() % m; k[i] += 1; }
        long a = rnd() % 31, r = rnd() % 6; if (k[0] % 2 && a < 2) a = 2 + rnd() % 10;
        if (anypar) { for (long i = 0; i < m; i++) k[i] = rnd() % (MAXV + 1); a = rnd() % (anypar > 1 ? anypar : 31); }
        memset(T, 0, CAP); long x = CAP / 2; long lo = x; T[x++] = 1;
        for (long u = 0; u < a; u++) { x += 2; T[x++] = 1; }
        x += 1; T[x++] = 1;
        for (long i = 0; i < m; i++) { for (long u = 0; u < k[i]; u++) { x += 2; T[x++] = 1; } x += 3; T[x++] = 1; }
        for (long i = 0; i < r; i++) { x += 3; T[x++] = 1; }
        if (wordsmode) {   /* arbitrary word sequence: 1 then words 0^i 1^j, i in 1..WI, j in 1..WJ */
            memset(T, 0, CAP); x = CAP / 2; lo = x; T[x++] = 1; long nwd = 1 + rnd() % wordsmode;
            for (long u = 0; u < nwd; u++) { long ii = 1 + rnd() % WI, jj = 1 + rnd() % WJ; x += ii; for (long v = 0; v < jj; v++) T[x++] = 1; }
        }
        long h = x + 1, hi = h; int st = 3;
        long tp = 1 + rnd() % TPICK; int dead = 0;
        for (long t = 0; t < tp; t++) {
            int b = T[h]; int nx = NX[st][b]; if (nx < 0) { dead = 1; break; }
            T[h] = WR[st][b]; h += MV[st][b]; st = nx; if (h < lo) lo = h; if (h > hi) hi = h;
            if (h < 64 || h > CAP - 64) { dead = 2; break; }
        }
        if (dead == 1) { seedhalt++; printf("SEEDHALT %ld\n", cs); continue; }
        if (dead) { nskip++; continue; }
        /* words */
        long a0 = lo; while (a0 < hi && !T[a0]) a0++;
        long b0 = hi; while (b0 > h && !T[b0]) b0--;
        static long ws[1 << 20], wl[1 << 20]; long nw = 0; long q = a0;
        while (q <= b0) { long s = q; q++; while (q <= b0 && !(T[q] == 0 && T[q - 1] == 1)) q++; ws[nw] = s; wl[nw] = q - s; nw++; if (nw >= (1 << 20) - 1) break; }
        /* maximal runs of equal words */
        static long rsI[1 << 20], rcI[1 << 20]; long nr = 0;
        for (long i = 0; i < nw;) {
            long j = i + 1;
            while (j < nw && wl[j] == wl[i] && !memcmp(T + ws[j], T + ws[i], wl[i])) j++;
            long c = j - i;
            int hin = (h >= ws[i] && h < ws[j - 1] + wl[j - 1]);
            if (c >= CMIN && !hin && c + DELTA >= CMIN) { rsI[nr] = i; rcI[nr] = c; nr++; }
            i = j;
        }
        if (nopert) { nr = 0; }
        if (!nr && !nopert) { nskip++; continue; }
        long d = 0; int left = 0; char wtxt[64] = "-"; long c = 0;
        if (!nopert) {
        long pick = rnd() % nr; long i0 = rsI[pick]; c = rcI[pick]; long wlen = wl[i0];
        long st0 = ws[i0], en0 = ws[i0 + c - 1] + wlen;   /* run occupies [st0, en0) */
        long wn = wlen < 60 ? wlen : 60; for (long u = 0; u < wn; u++) wtxt[u] = '0' + T[st0 + u]; wtxt[wn] = 0;
        d = DELTA * wlen;
        /* rebuild: cells < st0 unchanged; run c+DELTA copies; then the rest */
        memcpy(U, T, CAP);
        long newen = st0 + (c + DELTA) * wlen;
        if (hi + (d > 0 ? d : 0) > CAP - 128) { nskip++; continue; }
        if (d > 0) { memmove(T + newen, U + en0, CAP - newen); }
        else { memmove(T + newen, U + en0, CAP - en0); memset(T + CAP - (en0 - newen), 0, en0 - newen); }
        for (long u = 0; u < c + DELTA; u++) memcpy(T + st0 + u * wlen, U + st0, wlen);
        left = (h >= en0);
        if (left) h += d;
        hi += d > 0 ? d : 0; if (hi >= CAP - 64) { nskip++; continue; }
        }
        if (verb > 1) { printf("PERT case %ld run %s^%ld %s: ", cs, wtxt, c, left ? "left" : "right"); ptape(lo, hi, h, st); }
        /* run on */
        long nh = 0; int res = 0; long long t;
        for (t = 1; t <= MAXST; t++) {
            int b = T[h]; int nx = NX[st][b]; if (nx < 0) { res = 1; break; }
            T[h] = WR[st][b]; h += MV[st][b]; st = nx; if (h < lo) lo = h;
            if (h < 64 || h > CAP - 64) { res = 3; break; }
            if (h > hi) { hi = h; if (st == 3 && home(lo, h)) { nh++; if (!inside(ha, K, nk)) { res = 2; break; } if (nh >= NH) break; } }
        }
        if (res == 0 && t > MAXST) res = 3;
        if (res == 0) nok++;
        else if (res == 3) ncap++;
        else {
            if (res == 1) nhalt++; else nexit++;
            printf("%s case %ld seedHOME(%ld,[", res == 1 ? "HALT" : "EXIT", cs, a); for (long i = 0; i < m; i++) printf(i ? ",%ld" : "%ld", k[i]);
            printf("],%ld) t=%ld run %s^%ld->%ld %s  after %lld steps, %ld HOMEs", r, tp, wtxt, c, c + DELTA, left ? "left-of-head" : "right-of-head", t, nh);
            if (res == 2) { printf(" to HOME(%ld,[", ha); for (long i = 0; i < nk && i < 30; i++) printf(i ? ",%ld" : "%ld", K[i]); printf("],%ld)", hr); }
            printf("\n");
        }
    }
    printf("SUMMARY N=%ld DELTA=%ld CMIN=%ld ok=%ld halt=%ld exit=%ld cap=%ld skip=%ld seedhalt=%ld\n", N, DELTA, CMIN, nok, nhalt, nexit, ncap, nskip, seedhalt);
    return 0;
}
