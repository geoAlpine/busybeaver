/* agT_ev.c (agent T, 2026-12-19): agP_acc.c with a READ-WINDOW event log (env EVW=1): for every home-to-home
 * transition that is not a lap-rule instance, print the cells the machine visited (pre and post contents, home marks).
 * agP_acc.c (agent P, 2026-12-19): agK_acc.c plus an EVENT LOG: every home-to-home transition that is not
 * an instance of the proved lap rule (agP_rules.rule CYC0/CYC1/CYC1Z) is printed with both homes.
 * Based on agK_acc.c (agent K, 2026-12-18): candidate 1 (1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---), an ACCELERATED
 * simulator.  It runs the machine itself (C, one step at a time) and, at a "clean home", skips many home cycles
 * by arithmetic.  Everything else (overflows, reorganizations, disturbed bands) is the machine itself.
 *
 * Clean home at step T (head h, state A reading 0):
 *     tape = 1 1 | x_{N-1} 1 ... x_1 1 x_0 1 | z 1 0 1 1 | [A]0 | y_0 0 0 y_1 0 0 ... | residue
 *   left: prefix 11 at the left end, N digits (pairs "x1"), the lone cell z (0 or 1), then 1011;
 *   right: aligned digits y_j at R index 3j (R index 0 = h+1) with the two cells after each a 0, up to (not
 *   including) the first 1 at an R index not divisible by 3 (rho); the residue from there on is kept raw.
 *   X = sum x_i 2^i, Y = sum y_j 2^j.
 * The cycle rule (OBSERVED, checked against the machine by agK_epoch over 6.8e7 homes and by mode CHECK here):
 *   from a clean home the next home is clean with X+1, Y+1 after 30 + 8 t1(X) + 6 t1(Y) steps (t1 = trailing ones),
 *   provided the left carry stays inside the N digits (X < 2^N - 1) and the right carry stays in the aligned zone.
 * A skip of K cycles needs X + K <= 2^N - 1 and every Y+k (k <= K) of bit length <= JMAX+1, where JMAX is the
 * largest digit index j with 3j + 2 < rho (cells read by a cycle: at most R index 3 t1(Y)).  Steps:
 *   sum_{k<K} (30 + 8 t1(X+k) + 6 t1(Y+k)) = 44 K + 8 (pc(X) - pc(X+K)) + 6 (pc(Y) - pc(Y+K)).
 *
 *   ./agK_acc MAXSEG MAXEVENTS          MAXSEG: max machine steps between two skips
 *   env CHECK=1: never skip (pure machine, for comparison); env TSTOP=<n>: stop at the first home >= n steps (n < 2^63)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SP = "1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---";
static int W[6][2], MV[6][2], S[6][2], H[6][2];

typedef struct { int n, cap; unsigned char *b; } Big;   /* bits, low first */
static void bset(Big *x, int n) { if (n > x->cap) { x->cap = n + 64; x->b = realloc(x->b, x->cap); } for (int i = x->n; i < n; i++) x->b[i] = 0; x->n = n; }
static void bnorm(Big *x) { while (x->n && !x->b[x->n - 1]) x->n--; }
static int pc(const Big *x) { int c = 0; for (int i = 0; i < x->n; i++) c += x->b[i]; return c; }
static void badd(Big *x, const Big *y) { int n = (x->n > y->n ? x->n : y->n) + 1, c = 0, xn = x->n; bset(x, n); for (int i = 0; i < n; i++) { int d = (i < xn ? x->b[i] : 0) + (i < y->n ? y->b[i] : 0) + c; x->b[i] = d & 1; c = d >> 1; } bnorm(x); }
static void bsub(Big *x, const Big *y) { int br = 0; for (int i = 0; i < x->n; i++) { int d = x->b[i] - (i < y->n ? y->b[i] : 0) - br; br = d < 0; x->b[i] = d & 1; } bnorm(x); if (br) { fprintf(stderr, "negative\n"); exit(3); } }
static void bsmall(Big *x, long long v) { x->n = 0; bset(x, 64); for (int i = 0; i < 64; i++) x->b[i] = (v >> i) & 1; bnorm(x); }
static void baddsigned(Big *x, long long v) { Big y = {0}; if (v >= 0) { bsmall(&y, v); badd(x, &y); } else { bsmall(&y, -v); bsub(x, &y); } free(y.b); }
static void bcpy(Big *x, const Big *y) { x->n = 0; bset(x, y->n); memcpy(x->b, y->b, y->n); }
static int bigcmp(const Big *a, const Big *b) { if (a->n != b->n) return a->n < b->n ? -1 : 1; for (int i = a->n - 1; i >= 0; i--) if (a->b[i] != b->b[i]) return a->b[i] < b->b[i] ? -1 : 1; return 0; }
static void bmul44(Big *x) { Big a = {0}, t = {0}; bcpy(&t, x); for (int k = 0; k < 6; k++) { if ((44 >> k) & 1) badd(&a, &t); bset(&t, t.n + 1); memmove(t.b + 1, t.b, t.n - 1); t.b[0] = 0; } free(t.b); free(x->b); *x = a; }
static double blog10(const Big *x) { double v = 0; int top = x->n - 1, lo = top - 55 < 0 ? 0 : top - 55; for (int i = top; i >= lo; i--) v = v * 2 + x->b[i]; return (v > 0 ? __builtin_log10(v) : 0) + lo * 0.30102999566398; }
static void bprint(const Big *x) { if (x->n <= 62) { long long v = 0; for (int i = x->n - 1; i >= 0; i--) v = v * 2 + x->b[i]; printf("%lld", v); } else printf("10^%.4f", blog10(x)); }

#define SPAN (1L << 26)
static unsigned char *tp; static long p, lo, hi; static int st;

/* parse a clean home at p; fills X, Y, N, z, rho (R index of the first misaligned 1, or a large number) */
static int parse(Big *X, Big *Y, int *N, int *z, long *rho) {
    if (st != 0 || tp[p] != 0) return 0;
    if (tp[p - 4] != 1 || tp[p - 3] != 0 || tp[p - 2] != 1 || tp[p - 1] != 1) return 0;
    *z = tp[p - 5];
    long a = lo + 2, b = p - 6;   /* digit cells a..b */
    if (tp[lo] != 1 || tp[lo + 1] != 1 || b < a - 1 || (b - a + 1) % 2) return 0;
    int n = (int)((b - a + 1) / 2); X->n = 0; bset(X, n);
    for (int i = 0; i < n; i++) { long q = b - 1 - 2 * i; if (tp[q + 1] != 1) return 0; X->b[i] = tp[q]; }
    bnorm(X); *N = n;
    long e = hi; while (e > p && !tp[e]) e--;
    long r = 1L << 40;
    for (long q = p + 1; q <= e; q++) if (tp[q] && (q - p - 1) % 3) { r = q - p - 1; break; }
    *rho = r;
    long last = r < (1L << 40) ? p + r : e + 1;
    int m = 0; Y->n = 0;
    for (long q = p + 1; q < last; q += 3) { bset(Y, m + 1); Y->b[m++] = tp[q]; }
    bnorm(Y);
    return 1;
}
static void writeback(const Big *X, int N, const Big *Y) {
    long b = p - 6;
    for (int i = 0; i < N; i++) tp[b - 1 - 2 * i] = i < X->n ? X->b[i] : 0;
    for (int j = 0; j < Y->n; j++) { long q = p + 1 + 3 * (long)j; tp[q] = Y->b[j]; if (q > hi) hi = q; }
}


/* is the home at p (state A reads 0, 1011 to the left) an instance of the lap rule?  returns 1 and the lap
 * length 30 + 8n + 6m, or 0 (left: pairs (x,1) from h-7,h-6 going left: n pairs 11 then 01; right: n groups) */
static long lapok(long h, int *nn, int *mm) {
    int n = 0; long q = h - 6;
    for (;; q -= 2) { if (q - 1 < 2) return 0; if (tp[q] != 1) return 0; if (tp[q - 1] == 0) break; n++; }
    int m = 0;
    for (long r = h + 1;; r += 3) { if (tp[r] == 0) break; if (tp[r + 1] || tp[r + 2]) return 0; m++; }
    *nn = n; *mm = m; return 30 + 8L * n + 6L * m;
}
static void showhome(const char *tag, long h, long W) {
    printf("  %s z=%d L(low first):", tag, tp[h - 5]);
    for (long q = h - 6, k = 0; q - 1 >= lo && k < W; q -= 2, k++) { if (tp[q] == 1) putchar('0' + tp[q - 1]); else printf("[%d%d]", tp[q - 1], tp[q]); }
    if (h - 6 - 2 * W >= lo) printf("..(%ld more cells)", h - 6 - 2 * W - lo + 1);
    printf(" R:");
    long e = hi; while (e > h && !tp[e]) e--;
    for (long q = h + 1, k = 0; q <= e && k < W; q += 3, k++) { if (!tp[q + 1] && !tp[q + 2]) putchar('0' + tp[q]); else printf("[%d%d%d]", tp[q], tp[q + 1], tp[q + 2]); }
    if (h + 1 + 3 * W <= e) printf("..(%ld more cells)", e - h - 3 * W);
    printf("\n");
}

/* compact signature of a home: z, a = number of low left digits 1 (pairs 11), the next left pair raw,
 * b = number of clean right digits 1 (groups 100), the next two right groups raw */
static void sig(long h, char *out) {
    int a = 0; long q = h - 6;
    while (q - 1 >= lo && tp[q] == 1 && tp[q - 1] == 1) { a++; q -= 2; }
    int b = 0; long r = h + 1;
    while (tp[r] == 1 && !tp[r + 1] && !tp[r + 2]) { b++; r += 3; }
    sprintf(out, "z%d a%d L%d%d b%d R%d%d%d.%d%d%d", tp[h - 5], a, q - 1 >= lo ? tp[q - 1] : 9, q >= lo ? tp[q] : 9, b, tp[r], tp[r + 1], tp[r + 2], tp[r + 3], tp[r + 4], tp[r + 5]);
    if (q - 1 < lo) {   /* left all ones (an overflow lap): also report rho, the R index of the first misaligned 1 */
        long e = hi; while (e > h && !tp[e]) e--; long rr = -1;
        for (long qq = h + 1; qq <= e; qq++) if (tp[qq] && (qq - h - 1) % 3) { rr = qq - h - 1; break; }
        sprintf(out + strlen(out), " rho%ld", rr); }
}
/* print cells a..z of buf (indexed by absolute position), the home cell between bars, runs of >= 12 equal cells as c{len} */
static void rle(const unsigned char *buf, long a, long z, long hh) {
    for (long q = a; q <= z;) {
        if (q == hh) { printf("|%d|", buf[q]); q++; continue; }
        long r = q; while (r + 1 <= z && r + 1 != hh && buf[r + 1] == buf[q]) r++;
        if (r - q + 1 >= 12) { printf("%d{%ld}", buf[q], r - q + 1); q = r + 1; } else { putchar('0' + buf[q]); q++; }
    }
}
int main(int c, char **v) {
    long long MAXSEG = atoll(v[1]); int MAXE = atoi(v[2]);
    int check = getenv("CHECK") != 0; long long tstop = getenv("TSTOP") ? atoll(getenv("TSTOP")) : -1;
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = SP + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; MV[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    tp = calloc(SPAN, 1); p = lo = hi = SPAN / 2; st = 0;
    if (getenv("START")) { const char *s0 = getenv("START"); long L = strlen(s0); for (long i = 0; i < L; i++) { char ch = s0[i]; long q = SPAN / 2 + i; if (ch == '0' || ch == '1') tp[q] = ch - '0'; else if (ch >= 'a' && ch <= 'f') { p = q; st = ch - 'a'; } else { p = q; st = ch - 'A'; tp[q] = 1; } } hi = SPAN / 2 + L - 1; }   /* T then counts from this tape */
    Big T = {0}, X = {0}, Y = {0}, K = {0}, t = {0}, lim = {0};
    int evlog = getenv("EVLOG") != 0; long EW = getenv("EW") ? atol(getenv("EW")) : 12; long long MAXEV = getenv("MAXEV") ? atoll(getenv("MAXEV")) : 1000000000LL, nev = 0;
    long ph = -1; long long pt = 0, plap = 0, msteps = 0; int pok = 0; char *prevbuf = 0; char psig[128]; long long fent = 0; long vmin = 0, vmax = 0; unsigned char *pre = 0; long prelo = 0, prehi = 0; int evw = getenv("EVW") != 0;
    long long seg = 0, sincetry = 0, tl = 0; int events = 0; int lastN = -1;
    for (;;) {
        int b = tp[p];
        if (tstop >= 0 && st == 0 && b == 0) { long long tv = tl; if (T.n <= 62) { for (int i = T.n - 1; i >= 0; i--) tv += (long long)T.b[i] << i; if (tv >= tstop) {
                printf("TSTOP at T=%lld state A head %ld width %ld\n", tv, p - lo, hi - lo); for (long q = lo; q <= hi; q++) putchar(q == p ? 'a' : '0' + tp[q]); putchar('\n'); return 0; } } }
        if (evlog && st == 0 && b == 0 && tp[p - 4] == 1 && tp[p - 3] == 0 && tp[p - 2] == 1 && tp[p - 1] == 1) {
            if (evw && ph >= 0 && !(pok && msteps - pt == plap)) {
                long a = vmin < p - 6 ? vmin : p - 6, z2 = vmax > p ? vmax : p; if (a < lo) a = lo;
                if (a < prelo || z2 > prehi) { printf("EVW window overflow\n"); }
                else { printf("EVW dh=%ld dt=%lld F=%lld pre=", p - ph, msteps - pt, fent);
                  rle(pre - prelo, a, z2, ph); printf(" post="); rle(tp, a, z2, p);
                  printf(" lo=%ld\n", a == lo ? 1L : 0L); nev++; if (nev >= MAXEV) return 0; }
            }
            if (!evw && ph >= 0 && !(pok && msteps - pt == plap)) {
                long long dt = msteps - pt; if (getenv("SIG")) { char sg[128]; sig(p, sg); printf("SIG %s | %s dh=%ld dt=%lld F=%lld\n", psig, sg, p - ph, dt, fent); nev++; if (nev >= MAXEV) return 0; goto evdone; }
                printf("EVENT #%lld after %lld steps, dh=%ld, prev lapok=%d\n", nev, dt, p - ph, pok);
                if (prevbuf) fputs(prevbuf, stdout);
                showhome("to  ", p, EW); nev++; fflush(stdout);
                if (nev >= MAXEV) return 0;
            }
            evdone:; fent = 0; vmin = vmax = p;
            if (getenv("HOMEDBG") && nev >= atoll(getenv("HOMEDBG"))) { static long hd; char sg[128]; sig(p, sg); if (hd++ < 5000 && (hd < 5 || strstr(sg, getenv("HOMEPAT") ? getenv("HOMEPAT") : "@"))) printf("HOME %s pok=%d\n", sg, lapok(p, &(int){0}, &(int){0}) > 0); }
            if (evw) { long a = lo - 8, z2 = hi + 64; prelo = a; prehi = z2; free(pre); pre = malloc(z2 - a + 1); memcpy(pre, tp + a, z2 - a + 1); } int nn, mm; sig(p, psig); plap = lapok(p, &nn, &mm); pok = plap > 0; ph = p; pt = msteps;
            { char *bp; size_t bl; FILE *f = open_memstream(&bp, &bl); FILE *o = stdout; stdout = f; showhome("from", p, EW); fclose(f); stdout = o; free(prevbuf); prevbuf = bp; }
        }
        if (st == 0 && b == 0 && sincetry >= 200) {
            sincetry = 0; baddsigned(&T, tl); tl = 0;
            int N, z; long rho;
            if (tstop >= 0 && T.n <= 62) { long long tv = 0; for (int i = T.n - 1; i >= 0; i--) tv = tv * 2 + T.b[i]; if (tv >= tstop) {
                printf("TSTOP at T=%lld state A head %ld width %ld\n", tv, p - lo, hi - lo); for (long q = lo; q <= hi; q++) putchar(q == p ? 'a' : '0' + tp[q]); putchar('\n'); return 0; } }
            if (!check && parse(&X, &Y, &N, &z, &rho)) {
                if (getenv("STOPCLEAN")) { int N0 = atoi(getenv("STOPCLEAN")), z0 = atoi(getenv("ZSTART")); if (0) {}
                    else if (rho >= (1L << 40) && (N != N0 || z != z0)) { printf("CLEAN z=%d N=%d X=", z, N); for (int i = 0; i < X.n; i++) putchar('0' + X.b[i]); printf(" Y="); for (int i = 0; i < Y.n; i++) putchar('0' + Y.b[i]); printf(" T="); bprint(&T); printf("\n"); return 0; } }
                /* K = min(2^N - 1 - X, 2^(JMAX+1) - 1 - Y) */
                long jmax = rho >= (1L << 40) ? 1L << 30 : (rho - 3) / 3;
                lim.n = 0; bset(&lim, N + 1); lim.b[N] = 1; bnorm(&lim); baddsigned(&lim, -1); bsub(&lim, &X); bcpy(&K, &lim);
                if (jmax < (1L << 30)) { if (jmax < 0) K.n = 0; else { lim.n = 0; bset(&lim, (int)jmax + 2); lim.b[jmax + 1] = 1; bnorm(&lim); baddsigned(&lim, -1); { Big yl = {0}; bcpy(&yl, &Y); if (yl.n > jmax + 1) { yl.n = (int)jmax + 1; bnorm(&yl); } bsub(&lim, &yl); free(yl.b); if (bigcmp(&lim, &K) < 0) bcpy(&K, &lim); } } }
                if (getenv("DBGP")) { static int dc; if (dc++ < 6) { printf("dbg N=%d z=%d rho=%ld jmax=%ld |Y|=%d |X|=%d K.n=%d\n", N, z, rho, jmax, Y.n, X.n, K.n); } }
                if (getenv("NUMS")) { static int nl; if (nl++ < atoi(getenv("NUMS"))) { printf("NUM z=%d N=%d rho=%ld X=", z, N, rho < (1L << 40) ? rho : -1); for (int i = 0; i < 90 && i < X.n; i++) putchar('0' + X.b[i]); printf("%s |X|=%d Y=", X.n > 90 ? "..." : "", X.n); for (int i = 0; i < 90 && i < Y.n; i++) putchar('0' + Y.b[i]); printf("%s |Y|=%d K.n=%d\n", Y.n > 90 ? "..." : "", Y.n, K.n); } }
                if (getenv("EPOCH") && rho >= (1L << 40)) {   /* clean home: D = Y - X is constant until the overflow */
                    Big d = {0}; int sg = bigcmp(&Y, &X); if (sg >= 0) { bcpy(&d, &Y); bsub(&d, &X); } else { bcpy(&d, &X); bsub(&d, &Y); }
                    int v2 = 0; while (v2 < d.n && !d.b[v2]) v2++;
                    static int lastN = -1, lastz = -1; if (N != lastN || z != lastz) { printf("EPOCH z=%d N=%d |X|=%d |Y|=%d D=%c|%d bits| v2(D)=%d\n", z, N, X.n, Y.n, sg < 0 ? '-' : '+', d.n, d.n ? v2 : -1); lastN = N; lastz = z; }
                    free(d.b); }
                if (K.n > (getenv("MINKB") ? atoi(getenv("MINKB")) : 12)) {   /* worth skipping (K >= 4096) */
                    int pX = pc(&X), pY = pc(&Y);
                    badd(&X, &K); badd(&Y, &K);
                    bcpy(&t, &K); bmul44(&t); badd(&T, &t); baddsigned(&T, 8LL * (pX - pc(&X)) + 6LL * (pY - pc(&Y)));
                    writeback(&X, N, &Y); ph = -1;
                    if (N != lastN || getenv("VERB")) { printf("skip at z=%d N=%d |Y|=%d rho=%ld K=2^%d -> T=", z, N, Y.n, rho < (1L << 40) ? rho : -1, K.n - 1); bprint(&T); printf("  t1(Y)="); { int q = 0; while (q < Y.n && Y.b[q]) q++; printf("%d\n", q); } lastN = N; fflush(stdout); }
                    seg = 0; if (++events >= MAXE) { printf("events done, T="); bprint(&T); printf("\n"); return 0; }
                    continue;
                }
            }
        }

        if (H[st][b]) { baddsigned(&T, tl); tl = 0; printf("HALT at T="); bprint(&T); printf(" (state %c reads %d)\n", 'A' + st, b); return 1; }
        tp[p] = W[st][b]; p += MV[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 2 || p > SPAN - 3) { printf("tape too small\n"); return 2; }
        tl++; seg++; sincetry++; msteps++; if (st == 5) fent++; if (p < vmin) vmin = p; if (p > vmax) vmax = p;
        if (seg > MAXSEG) { baddsigned(&T, tl); tl = 0; printf("segment longer than %lld steps without a skip, T=", MAXSEG); bprint(&T); printf(" width %ld head %ld\n", hi - lo, p - lo); for (long q = lo; q <= hi; q++) putchar(q == p ? (char)('a' + st) : (char)('0' + tp[q])); putchar('\n'); return 3; }
    }
}
