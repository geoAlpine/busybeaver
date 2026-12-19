/* agQ_chain.c (agent Q, 2026-12-19): candidate 3 (1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB), a frame-agnostic
 * fast model of the chain of events.
 *
 * Home: state A reads 1 at cell p and the cells p+1..p+4 are 0101.  At a home the tape is read as
 *   left  : cells p-1, p-2, ...  (k = distance from p)
 *   Y     : pairs (t[p+5+2i], t[p+6+2i]) = (v, 1) for i = 0..W-1   (W maximal), Y = sum v_i 2^i
 *   tail  : the cells after the last pair
 * A frame is SETTLED when the real machine shows 3 consecutive homes at the same p in which
 *   Y goes up by exactly 1 each time, and the left goes up by exactly 1 as the binary number X whose digit j is the
 *   cell k = kx + 5j (kx = lowest cell of the left that changed), every other left cell staying the same.
 * The settled description: gap G = cells k = 1 .. kx-1 (fixed), X = clean digits j = 0 .. D-1, where word j
 *   (cells kx+5j-4 .. kx+5j, the digit at the top) has no 1 off the digit cell and D is the first word that has
 *   one (a "stray" 1) or the end of the written left part (then D = infinity: X may grow into the blank).
 * Jump (the [OBSERVED] lap law X+1, Y+1 of the settled frame, valid while X and Y each keep a 0 digit):
 *   N = min(2^W - 1 - Y, 2^D - 1 - X) - 1  laps, written into the tape cells by binary addition.
 * Then the real machine runs step by step from there until the next settled frame (an "event").
 * Every event prints: frame (gap G, kx mod 5 relative to p), W, X bits, D, the stray cells, steps of the event.
 *   ./agQ_chain X G Y TAIL EVENTS CAP    (start: a home of the normal frame layout as in agQ_sim)
 * Halting is checked at every simulated step (state D reading 1). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC = "1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB";
static int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
#define SPAN (1L << 25)
static unsigned char *t;
static long lo, hi;
#define MAXH 64
typedef struct { long p; int nl; unsigned char *L; int W; unsigned char *Yv; long long step; } Home;

static Home snap(long p, long long step) {
    Home h; h.p = p; h.step = step; h.nl = (int)(p - lo); h.L = malloc(h.nl + 1);
    for (int k = 1; k <= h.nl; k++) h.L[k - 1] = t[p - k];
    int W = 0; while (p + 6 + 2 * W <= hi && t[p + 6 + 2 * W] == 1) W++;
    h.W = W; h.Yv = malloc(W + 1); for (int i = 0; i < W; i++) h.Yv[i] = t[p + 5 + 2 * i];
    return h;
}
static void hfree(Home *h) { free(h->L); free(h->Yv); }
static int yplus1(const Home *a, const Home *b) {   /* b.Y == a.Y + 1 with the same W */
    if (a->W != b->W) return 0;
    int i = 0; while (i < a->W && a->Yv[i]) { if (b->Yv[i]) return 0; i++; }
    if (i == a->W) return 0;
    if (!b->Yv[i]) return 0;
    i++;
    for (; i < a->W; i++) if (a->Yv[i] != b->Yv[i]) return 0;
    return 1;
}
static int lowchg(const Home *a, const Home *b) {   /* lowest k that differs, 0 if none */
    int n = a->nl > b->nl ? a->nl : b->nl;
    for (int k = 1; k <= n; k++) { int x = k <= a->nl ? a->L[k - 1] : 0, y = k <= b->nl ? b->L[k - 1] : 0; if (x != y) return k; }
    return 0;
}
static int cell(const Home *a, int k) { return k >= 1 && k <= a->nl ? a->L[k - 1] : 0; }
static int xplus1(const Home *a, const Home *b, int kx) {   /* b.left = a.left + 1 on digits kx+5j, all else equal */
    int n = (a->nl > b->nl ? a->nl : b->nl) + 6;
    for (int k = 1; k <= n; k++) if (k < kx || (k - kx) % 5) { if (cell(a, k) != cell(b, k)) return 0; }
    int j = 0; while (cell(a, kx + 5 * j)) { if (cell(b, kx + 5 * j)) return 0; j++; }
    if (!cell(b, kx + 5 * j)) return 0;
    for (j++; kx + 5 * j <= n; j++) if (cell(a, kx + 5 * j) != cell(b, kx + 5 * j)) return 0;
    return 1;
}
int main(int c, char **v) {
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    const char *X = v[1], *G = strcmp(v[2], "-") ? v[2] : "", *Y = v[3], *TL = v[4]; int EV = atoi(v[5]); long long CAP = atoll(v[6]);
    t = calloc(2 * SPAN, 1); long p = SPAN;
    int nx = strlen(X), lg = strlen(G), W0 = strlen(Y);
    for (int i = 0; i < nx; i++) t[SPAN - lg - 5L * (nx - i)] = X[i] - '0';
    lo = SPAN - lg - 5L * nx; for (int i = 0; i < lg; i++) t[SPAN - lg + i] = G[i] - '0';
    t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; long q = p + 5;
    for (int i = 0; i < W0; i++) { t[q] = Y[W0 - 1 - i] - '0'; t[q + 1] = 1; q += 2; }
    for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
    hi = q - 1; if (lo > p - 1) lo = p - 1;
    int st = 0;
    if (getenv("TAPEFILE")) {   /* start from an arbitrary tape: "S HEADOFFSET CELLS" (as written by agQ_dm ovtapes) */
        FILE *f = fopen(getenv("TAPEFILE"), "r"); char sc; long ho; static char cells[1 << 22];
        if (!f || fscanf(f, " %c %ld %4194303s", &sc, &ho, cells) != 3) { printf("bad TAPEFILE\n"); return 5; } fclose(f);
        memset(t, 0, 2 * SPAN); long n = strlen(cells); lo = SPAN - ho; hi = lo + n - 1; for (long z = 0; z < n; z++) t[lo + z] = cells[z] - '0';
        p = SPAN; st = sc - 'A';
    } double laps_log2 = 0; (void)laps_log2;
    for (int e = 0; e <= EV; e++) {
        /* run until settled */
        Home H[MAXH]; int nh = 0; long long i; int settled = 0, kx = 0;
        for (i = 0; i < CAP; i++) {
            int x = t[p];
            if (Hl[st][x]) { printf("event %d: HALT after %lld steps (state %c reads %d at offset %ld)\n", e, i, 'A' + st, x, p - SPAN); return 1; }
            if (st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
                Home h = snap(p, i);
                /* look for the two previous homes at the same p */
                int a = -1, b = -1;
                for (int z = nh - 1; z >= 0; z--) if (H[z].p == p) { if (b < 0) b = z; else { a = z; break; } }
                if (a >= 0 && yplus1(&H[a], &H[b]) && yplus1(&H[b], &h)) {
                    int k1 = lowchg(&H[a], &H[b]), k2 = lowchg(&H[b], &h); int k = k1 < k2 ? k1 : k2;
                    if (k > 0 && xplus1(&H[a], &H[b], k) && xplus1(&H[b], &h, k)) { settled = 1; kx = k; }
                }
                if (nh == MAXH) { hfree(&H[0]); memmove(H, H + 1, sizeof(Home) * (MAXH - 1)); nh--; }
                H[nh++] = h;
                if (settled) break;
            }
            t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
            if (p < 10 || p > 2 * SPAN - 10) { printf("tape limit\n"); return 2; }
        }
        if (!settled) { printf("event %d: not settled within %lld steps\n", e, CAP);
            /* print the last home */
            if (nh) { Home *h = &H[nh - 1]; printf("  last home at step %lld, p=%ld, W=%d, left (k=1..): ", h->step, h->p - SPAN, h->W); for (int k = 1; k <= h->nl && k <= 400; k++) putchar('0' + h->L[k - 1]); printf("\n"); }
            return 3; }
        Home *h = &H[nh - 1];
        /* describe the frame */
        int D = 0; long top = h->nl;   /* highest k with a 1 */
        while (top > 0 && !h->L[top - 1]) top--;
        for (;;) { int ok = 1; long kd = kx + 5L * D; if (kd - 4 > top) { D = -1; break; }
            for (long k = kd - 4; k < kd; k++) if (k >= 1 && cell(h, k)) ok = 0;
            if (!ok) break;
            D++; }
        int W = h->W; int tl = (int)(hi - (p + 4 + 2 * W));
        printf("event %d: settled after %lld steps; p=%ld kx=%d gap=", e, i, p - SPAN, kx);
        for (int k = kx - 1; k >= 1; k--) putchar('0' + cell(h, k));
        printf(" W=%d", W);
        int Ytop = W - 1; while (Ytop >= 0 && !h->Yv[Ytop]) Ytop--; printf(" Ybits=%d", Ytop + 1);
        if (D < 0) printf(" X clean to the blank"); else { printf(" X clean words D=%d, strays at k=", D); for (long k = kx + 5L * D - 4; k <= top; k++) if (cell(h, k) && (k - kx) % 5) printf("%ld,", k); }
        int Xtop = (D < 0 ? (int)((top - kx) / 5 + 1) : D) - 1; while (Xtop >= 0 && !cell(h, kx + 5 * Xtop)) Xtop--; printf(" Xbits=%d", Xtop + 1);
        printf(" tail="); for (long z = p + 5 + 2L * W; z <= hi && z < p + 5 + 2L * W + 40; z++) putchar('0' + t[z]); printf(" (len %d)\n", tl + 1);
        if (getenv("SHOW")) { printf("  left k=1..: "); for (int k = 1; k <= h->nl && k <= 600; k++) putchar('0' + h->L[k - 1]); printf("\n  Y lsb first: "); for (int k = 0; k < W; k++) putchar('0' + h->Yv[k]); printf("\n"); }
        fflush(stdout);
        for (int z = 0; z < nh; z++) hfree(&H[z]);
        if (e == EV) break;
        /* jump: N = min(2^W - 1 - Y, 2^D - 1 - X) - 1 laps; computed as bit arrays */
        int nb = W + 2; if (D >= 0 && D + 2 > nb) nb = D + 2;
        unsigned char *NY = calloc(nb, 1), *NX = calloc(nb, 1), *N = calloc(nb, 1);
        for (int k = 0; k < W; k++) NY[k] = !t[p + 5 + 2 * k];         /* 2^W - 1 - Y */
        int useX = D >= 0; if (useX) for (int k = 0; k < D; k++) NX[k] = !t[p - kx - 5 * k];
        /* compare NX < NY */
        int xless = 0; if (useX) { for (int k = nb - 1; k >= 0; k--) if (NX[k] != NY[k]) { xless = NX[k] < NY[k]; break; } }
        memcpy(N, xless ? NX : NY, nb);
        /* minus 1 (keep one lap of margin; if N == 0 there is nothing to jump) */
        int zero = 1; for (int k = 0; k < nb; k++) if (N[k]) zero = 0;
        if (!zero) { int k = 0; while (!N[k]) N[k++] = 1; N[k] = 0; }
        int nt = nb - 1; while (nt >= 0 && !N[nt]) nt--;
        printf("  jump %d-bit lap count (limited by %s)\n", nt + 1, xless ? "X reaching its strays" : "Y overflow");
        if (!xless) {   /* fingerprint of the tape at every Y-limited jump (to compare runs with different jump settings) */
            unsigned long long hsh = 1469598103934665603ULL; long a = lo; while (!t[a]) a++; long b = hi; while (!t[b]) b--;
            for (long z = a; z <= b; z++) hsh = (hsh ^ t[z]) * 1099511628211ULL;
            printf("  YJUMP fingerprint %016llx (head offset %ld, cells %ld)\n", hsh, p - a, b - a + 1);
        }
        if (getenv("SMALLDIRECT") && nt + 1 <= atoi(getenv("SMALLDIRECT"))) { memset(N, 0, nb); printf("  (not jumped: simulated)\n"); }
        /* add N to Y (pairs) and to X (digits kx+5j) */
        { int cy = 0; for (int k = 0; k < nb || cy; k++) { if (k >= W) { if (cy || (k < nb && N[k])) { printf("  BUG: Y overflow in jump\n"); return 4; } break; }
              int s = t[p + 5 + 2 * k] + (k < nb ? N[k] : 0) + cy; t[p + 5 + 2 * k] = s & 1; cy = s >> 1; } }
        { int cy = 0; for (long k = 0; k < nb || cy; k++) { long pos = p - kx - 5 * k; if (useX && k >= D) { if (cy || (k < nb && N[k])) { printf("  BUG: X into strays\n"); return 4; } break; }
              int s = t[pos] + (k < nb ? N[k] : 0) + cy; t[pos] = s & 1; cy = s >> 1; if (pos < lo) lo = pos; } }
        if (!xless) {   /* signature of the pre-overflow home (after the jump): W, frame, X read on the grid */
            unsigned long long hx = 1469598103934665603ULL; long xt = 0;
            long a0 = lo; while (a0 < p && !t[a0]) a0++;
            for (long k = 0; p - kx - 5 * k >= a0; k++) { int b = t[p - kx - 5 * k]; if (b) xt = k + 1; }
            for (long k = 0; k < xt; k++) hx = (hx ^ t[p - kx - 5 * k]) * 1099511628211ULL;
            printf("  SIG W=%d kx=%d gap=", W, kx); for (int k = kx - 1; k >= 1; k--) putchar('0' + t[p - k]); printf(" Xbits=%ld Xhash=%016llx\n", xt, hx);
        }
        free(NY); free(NX); free(N);
    }
    return 0;
}
