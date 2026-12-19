/* agAY_left.c (agent AY, 2026-12-19): machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * One HOME -> next HOME transition from random arbitrary HOMEs (same generator and HOME recogniser as agAY_step.c).
 * At every step it finds the LEFTMOST occurrence of "11" and of "111" on the whole tape (Fenwick trees over occurrence
 * starts, updated on every write) and, if that occurrence lies entirely left of the head, records its distance
 * d = h - start (so d = 2 means T[h-2]T[h-1] = 11).  Prints histograms of the maximal d per (state, read) and overall.
 * Also, with env DUMP=d, prints the tape around the head the first few times the 11-distance is >= d.
 * env: N, SEED, AMAX, MAXLEN, MAXV, RMAX, MAXST (as agAY_step).   cc -O2 -o _build/agAY_left agAY_left.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char *T; static long CAPN; static int *F2, *F3; static long LOG;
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
static void fadd(int *f, long i, int v) { for (i++; i < CAPN + 1; i += i & -i) f[i] += v; }
static long ffirst(int *f) { /* smallest index with occurrence, or -1 */
    long pos = 0; long tot = 0; for (long i = 1; i < CAPN + 1; i <<= 1) ; 
    long b = 1; while (b * 2 <= CAPN) b *= 2; long rem = 0; (void)tot; (void)rem;
    /* find smallest p with prefix(p) >= 1 */
    long acc = 0; for (; b; b >>= 1) if (pos + b <= CAPN && acc + f[pos + b] < 1) { pos += b; acc += f[pos]; }
    return pos >= CAPN ? -1 : pos; }
static int is2(long i) { return T[i] && T[i + 1]; }
static int is3(long i) { return T[i] && T[i + 1] && T[i + 2]; }
static void setcell(long p, int v) {
    if (T[p] == v) return;
    int o2[2], o3[3]; for (int j = 0; j < 2; j++) o2[j] = is2(p - 1 + j); for (int j = 0; j < 3; j++) o3[j] = is3(p - 2 + j);
    T[p] = v;
    for (int j = 0; j < 2; j++) { int n = is2(p - 1 + j); if (n != o2[j]) fadd(F2, p - 1 + j, n - o2[j]); }
    for (int j = 0; j < 3; j++) { int n = is3(p - 2 + j); if (n != o3[j]) fadd(F3, p - 2 + j, n - o3[j]); }
}
static long hist2[6][2][64], hist3[6][2][64], mx2, mx3; static long dumpd, ndump;
static void pr(long a, long *k, long n, long r) { printf("HOME(%ld,[", a); for (long i = 0; i < n && i < 40; i++) printf(i ? ",%ld" : "%ld", k[i]); printf("],%ld)", r); }
int main(void) {
    long N = getenv("N") ? atol(getenv("N")) : 1000; if (getenv("SEED")) rs ^= strtoull(getenv("SEED"), 0, 10) * 0x9E3779B97F4A7C15ULL;
    long AMAX = getenv("AMAX") ? atol(getenv("AMAX")) : 8, ML = getenv("MAXLEN") ? atol(getenv("MAXLEN")) : 6;
    long MAXV = getenv("MAXV") ? atol(getenv("MAXV")) : 12, RMAX = getenv("RMAX") ? atol(getenv("RMAX")) : 4;
    long long MAXST = getenv("MAXST") ? atoll(getenv("MAXST")) : 200000000LL; dumpd = getenv("DUMP") ? atol(getenv("DUMP")) : 0;
    static long k[1 << 16]; long ntr = 0, nhalt = 0, ncap = 0;
    for (long c = 0; c < N; c++) {
        long n = 1 + rnd() % ML; for (long i = 0; i < n; i++) k[i] = rnd() % (MAXV + 1);
        long a = rnd() % (AMAX + 1), r = rnd() % (RMAX + 1);
        long len = 4 + 3 * a + 2; for (long i = 0; i < n; i++) len += 3 * k[i] + 4; len += 4 * r;
        long need = 1; while (need < 8 * len + 100000) need <<= 1;
        if (need != CAPN) { free(T); free(F2); free(F3); CAPN = need; T = malloc(CAPN); F2 = malloc((CAPN + 1) * sizeof(int)); F3 = malloc((CAPN + 1) * sizeof(int)); }
        memset(T, 0, CAPN); memset(F2, 0, (CAPN + 1) * sizeof(int)); memset(F3, 0, (CAPN + 1) * sizeof(int));
        long x = CAPN / 2; long lo = x; setcell(x++, 1);
        for (long u = 0; u < a; u++) { x += 2; setcell(x++, 1); }
        x += 1; setcell(x++, 1);
        for (long i = 0; i < n; i++) { for (long u = 0; u < k[i]; u++) { x += 2; setcell(x++, 1); } x += 3; setcell(x++, 1); }
        for (long i = 0; i < r; i++) { x += 3; setcell(x++, 1); }
        long h = x + 1, hi = h; int st = 3; long long t; int res = 0;
        for (t = 1; t <= MAXST; t++) {
            int b = T[h];
            long l2 = ffirst(F2), l3 = ffirst(F3);
            if (l2 >= 0 && l2 + 1 < h) { long d = h - l2; if (d > 63) d = 63; hist2[st][b][d]++; if (d > mx2) mx2 = d;
                if (dumpd && d >= dumpd && ndump < 20) { ndump++; printf("DUMP d=%ld %c%d t=%lld start ", d, 'A' + st, b, t); pr(a, k, n, r); printf("\n  ");
                    for (long q = h - 40; q <= h + 20; q++) { if (q == h) printf("[%c]", 'A' + st); printf("%d", T[q]); } printf("\n"); } }
            if (l3 >= 0 && l3 + 2 < h) { long d = h - l3; if (d > 63) d = 63; hist3[st][b][d]++; if (d > mx3) mx3 = d; }
            int nx = NX[st][b]; if (nx < 0) { res = 1; break; }
            setcell(h, WR[st][b]); h += MV[st][b]; st = nx; if (h < lo) lo = h;
            if (h < 16 || h > CAPN - 16) { res = 3; break; }
            if (h > hi) { hi = h; if (st == 3 && home(lo, h)) { res = 2; break; } }
        }
        if (res == 2) ntr++; else if (res == 1) nhalt++; else ncap++;
    }
    printf("SUMMARY transitions=%ld halts=%ld caps=%ld  max d(11 left of head)=%ld  max d(111 left of head)=%ld\n", ntr, nhalt, ncap, mx2, mx3);
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) for (int d = 0; d < 64; d++) if (hist2[s][b][d]) printf("H11 %c%d d=%d %ld\n", 'A' + s, b, d, hist2[s][b][d]);
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) for (int d = 0; d < 64; d++) if (hist3[s][b][d]) printf("H111 %c%d d=%d %ld\n", 'A' + s, b, d, hist3[s][b][d]);
}
