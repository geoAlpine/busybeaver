/* agV_ov.c (agent V, 2026-12-19): candidate 3, measurements and closure tests on the overflow-to-overflow map.
 * Reuses agent Q's C transcription of DeepMind cryptids' resolveOverflow (agQ_dm.c, b4d84c3) by #include; nothing there is changed.
 *
 * Overflow state: (z, w0, N), 0 < z < 2^N (ValidState), c = z - 2^(N-1) + 1 (conserved quantity of agent Q).
 * One map step: resolveOverflow -> B0 state with X' (left) and w = 0 :: w0' :: w_hi' (right);
 *               next overflow input z'' = X' + (2^|w_hi'| - 1 - w_hi'), N'' = |w_hi'| + 1, w0'' = w0'.
 *
 *   ./agV_ov orbit K            per overflow: N w0 a |c| sign(c) gap=N-|c| |X'| |whi'| L' margin=|X'|-|whi'| k=N-|X'|
 *   ./agV_ov close PRED N1 N2   every input (z,w0,N), N1<=N<=N2, satisfying PRED: is the image's pre-state in PRED too?
 *                               (PRED codes are listed in pred()) prints counts and the first few escapes
 */
#define main agQ_dm_main
#include "agQ_dm.c"
#undef main

static long bitlen(BL a) { long n = a.n; while (n > 0 && !a.b[n - 1]) n--; return n; }
typedef struct { int halt; BL X; BL whi; int w0p; long Np; BL zn; } Img;
/* apply the map to (z, w0, N); zn = next overflow input (length Np), valid only if !halt */
static int map1(BL z, int w0, long N, Img *im) {
    memset(im, 0, sizeof *im);
    Sys o = resolveOverflow(z, w0, N);
    if (last_halt_branch) { im->halt = 1; sys_free(&o); return 1; }
    BL w = decRDataR(o.R);
    if (o.mode != B0 || (o.R.n && o.R.t[0] == R5) || w.n < 2 || w.b[0]) { sys_free(&o); bl_free(&w); return -1; }
    im->whi = bl_drop(w, 2); im->X = decLDataL(o.L); im->w0p = w.b[1]; im->Np = w.n - 1;
    BL rm = remB(im->whi); long Nn = im->Np; BL zn = bl_new(Nn + 2); int cy = 0;
    for (long i = 0; i < Nn + 2; i++) { int v = (i < im->X.n ? im->X.b[i] : 0) + (i < rm.n ? rm.b[i] : 0) + cy; zn.b[i] = v & 1; cy = v >> 1; }
    if (bitlen(zn) > Nn) { bl_free(&zn); bl_free(&rm); bl_free(&w); sys_free(&o); return -2; }
    zn.n = Nn; im->zn = zn; bl_free(&rm); bl_free(&w); sys_free(&o); return 0;
}
static void img_free(Img *im) { bl_free(&im->X); bl_free(&im->whi); bl_free(&im->zn); }
/* c - 1 = z - 2^(N-1) when z >= 2^(N-1): returns |c| (bit length of c) and sign; csmall = c if it fits */
static void cinfo(BL z, long N, int *sg, long *cbl, long long *cval) {
    /* c = z - 2^(N-1) + 1 */
    BL t = bl_new(N + 1); for (long i = 0; i < z.n && i < N; i++) t.b[i] = z.b[i];
    int top = N - 1 < z.n ? z.b[N - 1] : 0;
    if (top) { t.b[N - 1] = 0; /* c-1 = t */ long i = 0; while (i < N && t.b[i]) t.b[i++] = 0; t.b[i] = 1; *sg = 1; }
    else { /* c = z+1-2^(N-1) <= 0 : |c| = 2^(N-1) - 1 - z = complement of low N-1 bits */
        for (long i = 0; i < N - 1; i++) t.b[i] = !t.b[i]; t.b[N - 1] = 0; *sg = bitlen(t) ? -1 : 0; }
    *cbl = bitlen(t); *cval = 0; for (long i = 0; i < 62 && i < t.n; i++) if (t.b[i]) *cval |= 1LL << i;
    bl_free(&t);
}
/* invariants on a pre-overflow state (z, w0, N), c = z - 2^(N-1) + 1 */
static int PREDK = 0, PM = 2;
static int pred(BL z, int w0, long N) {
    int sg; long cb; long long cv; cinfo(z, N, &sg, &cb, &cv);
    switch (PREDK) {
    case 1: return sg > 0 && cv != 1;                         /* c >= 2 */
    case 2: return sg > 0 && cb >= 2 && cb + PM >= N;         /* c >= 2 and gap N-|c| <= PM */
    case 3: { /* c >= 2 and the cascade on z stops with a big X' and margin >= PM afterwards */
        if (!(sg > 0 && cb >= 2)) return 0; Img im; int r = map1(z, w0, N, &im); if (r) { if (r == 1) return 0; return 0; }
        long m = bitlen(im.X) - bitlen(im.whi); img_free(&im); return m >= PM; }
    case 4: { /* c >= 2, gap <= 3.5*k-ish replaced by gap <= N/2 */
        return sg > 0 && cb >= 2 && 2 * (N - cb) <= N; }
    }
    return 0;
}

/* agent V's run-level reading of the cascade (derived by hand from resolveOverflow / resolveP13 / p4body):
 * states E = resolveP13 with k even, O = resolveP13 with k odd, P = p4body with k4 even; p4body with k4 odd stops.
 *   start w0=0: 0^a 1 -> a odd: STOP, a even: P        start w0=1: 0^a 1 -> a odd: E, a even: O
 *   E: 1 -> P ; 0^r 1 -> r odd: STOP, r even: P        O: 1 -> E ; 0^r 1 -> r even: E, r odd: O
 *   P: 0 -> E ; 1^j 0 -> j even: E, j odd: O          (P's 1^j 0 comes from incB on the rest)
 *   STOP: one more bit is read (any), X' = (rest after it) + 1.  If the bits run out first: EXHAUST (X' = 1 or the a+1 = N branches).
 * returns k = number of bits consumed before the remainder R (so X' = (z >> k) + 1), or -1 for EXHAUST */
static long autom(BL z, int w0) {
    long n = bitlen(z), i = 0;
    #define ZB(j) ((j) < n ? z.b[j] : 0)
    long a = 0; while (i < n && !ZB(i)) { i++; a++; } if (i >= n) return -1; i++;   /* the 1 */
    int st; /* 0=E 1=O 2=P 3=STOP */
    if (!w0) st = (a & 1) ? 3 : 2; else st = (a & 1) ? 0 : 1;
    for (;;) {
        if (st == 3) { if (i >= n) return -1; return i + 1; }
        if (i >= n) return -1;
        if (st == 0 || st == 1) {
            if (ZB(i)) { i++; st = st == 0 ? 2 : 0; continue; }
            long r = 0; while (i < n && !ZB(i)) { i++; r++; } if (i >= n) return -1; i++;
            if (st == 0) st = (r & 1) ? 3 : 2; else st = (r & 1) ? 1 : 0; continue;
        }
        /* P */
        if (!ZB(i)) { i++; st = 0; continue; }
        long j = 0; while (i < n && ZB(i)) { i++; j++; } if (i >= n) return -1; i++;
        st = (j & 1) ? 1 : 0;
    }
}

/* from bit i in state st (0=E,1=O,2=P), how many bits until the automaton stops (-1: runs off the end) */
static long stopdist(const unsigned char *b, long n, long i0, int st) {
    long i = i0;
    for (;;) {
        if (st == 3) return i + 1 - i0;
        if (i >= n) return -1;
        if (st == 0 || st == 1) {
            if (b[i]) { i++; st = st == 0 ? 2 : 0; continue; }
            long r = 0; while (i < n && !b[i]) { i++; r++; } if (i >= n) return -1; i++;
            if (st == 0) st = (r & 1) ? 3 : 2; else st = (r & 1) ? 1 : 0; continue;
        }
        if (!b[i]) { i++; st = 0; continue; }
        long j = 0; while (i < n && b[i]) { i++; j++; } if (i >= n) return -1; i++;
        st = (j & 1) ? 1 : 0;
    }
}
#define MAXK 24
static long long *Wtab; static long *Ltab; static long *Dtab;
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    ov_print = 0;
    if (argc > 2 && !strcmp(argv[1], "orbit")) {
        long K = atol(argv[2]); Sys s = parse("B0", "L1:0", "R0:0,R1:0"); BL z; int w0; long N;
        for (;;) { Sys o; int kind; BL w = decRDataR(s.R);
            if (s.mode == B0 && !(s.R.n && s.R.t[0] == R5) && w.n >= 2 && !w.b[0]) { BL wh = bl_drop(w, 2); BL rm = remB(wh); int full = !nat_pos(rm); bl_free(&rm);
                if (full) { z = decLDataL(s.L); w0 = w.b[1]; N = wh.n + 1; BL zz = bl_new(N); memcpy(zz.b, z.b, z.n < N ? z.n : N); bl_free(&z); z = zz; bl_free(&wh); bl_free(&w); break; } bl_free(&wh); }
            bl_free(&w); if (!stepMacro(&s, &o, &kind)) return 1; sys_free(&s); s = o; }
        for (long k = 1; k <= K; k++) {
            int sg; long cb; long long cv; cinfo(z, N, &sg, &cb, &cv);
            long a = 0; while (a < z.n && !z.b[a]) a++;
            Img im; int r = map1(z, w0, N, &im);
            if (r == 1) { printf("HALT at overflow %ld\n", k); return 1; } if (r) { printf("bad form %d at %ld\n", r, k); return 2; }
            long bx = bitlen(im.X), bw = bitlen(im.whi);
            printf("OV %ld N=%ld w0=%d a=%ld c%c bits=%ld gap=%ld X'=%ld whi'=%ld L'=%ld margin=%ld k=%ld w0'=%d dN=%ld\n", k, N, w0, a, sg > 0 ? '+' : sg < 0 ? '-' : '0', cb, N - cb, bx, bw, im.whi.n, bx - bw, N - bx, im.w0p, im.Np - N);
            if (getenv("NS") && k % atol(getenv("NS")) == 0) { long n = bitlen(z), worst = 0, wpos = -1, runoff = 0; int wst = -1;
                for (long i = 0; i < n; i++) for (int st = 0; st < 3; st++) { long d = stopdist(z.b, n, i, st); if (d < 0) { runoff++; continue; } if (d > worst) { worst = d; wpos = i; wst = st; } }
                printf("NSMAX %ld N=%ld worst-stop-distance=%ld at bit %ld state %c (starts running off the top: %ld)\n", k, N, worst, wpos, "EOP"[wst < 0 ? 0 : wst], runoff);
                if (getenv("NSDUMP")) { printf("  region(lsb..): "); for (long i = wpos; i < wpos + worst && i < n && i < wpos + 3000; i++) putchar('0' + z.b[i]); printf("\n"); } }
            if (getenv("BITS")) { printf("  z(lsb..)="); for (long i = 0; i < N && i < 400; i++) putchar('0' + z.b[i]); printf("\n"); }
            fflush(stdout);
            bl_free(&z); z = im.zn; im.zn.b = 0; w0 = im.w0p; N = im.Np; bl_free(&im.X); bl_free(&im.whi);
        }
        return 0;
    }

    if (argc > 3 && !strcmp(argv[1], "wcheck")) {   /* automaton vs resolveOverflow; W = w_hi' depends only on (w0, k, P)? top bits of W */
        long N1 = atol(argv[2]), N2 = atol(argv[3]); long long bad = 0, stops = 0, exh = 0, wincons = 0, top11 = 0, topother = 0, dninc = 0;
        Wtab = calloc((size_t)2 << (MAXK + 1), sizeof(long long)); Ltab = calloc((size_t)2 << (MAXK + 1), sizeof(long)); Dtab = calloc((size_t)2 << (MAXK + 1), sizeof(long));
        for (long N = N1; N <= N2; N++) for (int w0 = 0; w0 < 2; w0++) for (unsigned long long zv = 1; zv < (1ULL << N); zv++) {
            BL z = bl_new(N); for (long i = 0; i < N; i++) z.b[i] = (zv >> i) & 1;
            long k = autom(z, w0); Img im; int r = map1(z, w0, N, &im);
            if (k < 0) { exh++; /* expect X' = 1 or halting branch */ if (r == 0) { if (bitlen(im.X) != 1) { bad++; if (bad < 5) printf("EXHAUST but X'!=1: N=%ld w0=%d z=%llu\n", N, w0, zv); } img_free(&im); } bl_free(&z); continue; }
            stops++;
            if (r != 0) { bad++; if (bad < 5) printf("STOP but r=%d: N=%ld w0=%d z=%llu\n", r, N, w0, zv); bl_free(&z); continue; }
            unsigned long long Xe = (zv >> k) + 1, Xv = 0; for (long i = 0; i < im.X.n && i < 63; i++) if (im.X.b[i]) Xv |= 1ULL << i;
            if (Xe != Xv || bitlen(im.X) > 63) { bad++; if (bad < 5) printf("X' mismatch N=%ld w0=%d z=%llu k=%ld X'=%llu expected %llu\n", N, w0, zv, k, Xv, Xe); }
            long bw = bitlen(im.whi); unsigned long long Wv = 0; for (long i = 0; i < bw && i < 63; i++) if (im.whi.b[i]) Wv |= 1ULL << i;
            if (bw >= 2) { if (im.whi.b[bw - 2]) top11++; else topother++; }
            if (k <= MAXK && bw < 63) { size_t key = ((size_t)w0 << (MAXK + 1)) | ((size_t)1 << k) | (zv & ((1ULL << k) - 1));
                long dN = im.Np - N;
                if (!Ltab[key]) { Ltab[key] = bw + 1; Wtab[key] = Wv; Dtab[key] = dN; }
                else { if (Wtab[key] != (long long)Wv || Ltab[key] != bw + 1) { wincons++; if (wincons < 5) printf("W differs for w0=%d k=%ld P=%llu: N=%ld z=%llu\n", w0, k, zv & ((1ULL<<k)-1), N, zv); }
                       if (Dtab[key] != dN) { dninc++; if (dninc < 5) printf("dN differs w0=%d k=%ld P=%llu\n", w0, k, zv & ((1ULL<<k)-1)); } } }
            img_free(&im); bl_free(&z);
        }
        printf("wcheck N=%ld..%ld: stops %lld, exhaust %lld, automaton/X' mismatches %lld, W inconsistent %lld, dN inconsistent %lld, W top bits 11: %lld, 10: %lld\n", N1, N2, stops, exh, bad, wincons, dninc, top11, topother);
        if (getenv("WLIST")) for (int w0 = 0; w0 < 2; w0++) for (long k = 1; k <= 12; k++) for (unsigned long long p = 0; p < (1ULL << k); p++) { size_t key = ((size_t)w0 << (MAXK + 1)) | ((size_t)1 << k) | p;
            if (Ltab[key]) { printf("w0=%d k=%ld P(lsb..)=", w0, k); for (long i = 0; i < k; i++) putchar('0' + ((p >> i) & 1)); printf(" |W|=%ld dN=%ld W(lsb..)=", Ltab[key] - 1, Dtab[key]); for (long i = 0; i < Ltab[key] - 1; i++) putchar('0' + ((Wtab[key] >> i) & 1)); printf("\n"); } }
        return 0;
    }

    if (argc > 2 && !strcmp(argv[1], "wtop")) {   /* every stopping prefix P (|P| = k <= K, both w0): W = w_hi' value; zeros just below W's top bit; |W| vs k; dN vs k */
        long K = atol(argv[2]); long maxgap = -1; long long cnt = 0;
        for (int w0 = 0; w0 < 2; w0++) for (long k = 1; k <= K; k++) { long gmax = -1, wmin = 1 << 30, wmax = 0, dmin = 1 << 30, dmax = 0; long long c = 0;
            for (unsigned long long p = 0; p < (1ULL << k); p++) {
                long N = k + 12; BL z = bl_new(N); for (long i = 0; i < k; i++) z.b[i] = (p >> i) & 1; z.b[N - 1] = 1; z.b[k] = 1;   /* R = 2^(N-1-k) + 1 */
                if (autom(z, w0) != k) { bl_free(&z); continue; }
                Img im; int r = map1(z, w0, N, &im); if (r) { printf("??\n"); return 2; }
                long bw = bitlen(im.whi), g = 0; while (bw - 2 - g >= 0 && !im.whi.b[bw - 2 - g]) g++;
                if (g > gmax) gmax = g; if (bw < wmin) wmin = bw; if (bw > wmax) wmax = bw; long d = im.Np - N; if (d < dmin) dmin = d; if (d > dmax) dmax = d; c++;
                if (g > maxgap) { maxgap = g; printf("  new max top-gap %ld: w0=%d k=%ld\n", g, w0, k); }
                img_free(&im); bl_free(&z); }
            if (c) printf("w0=%d k=%ld: %lld stopping prefixes, |W| %ld..%ld, dN %ld..%ld, max zeros below W's top bit %ld\n", w0, k, c, wmin, wmax, dmin, dmax, gmax); cnt += c; fflush(stdout); }
        printf("wtop K=%ld: %lld prefixes, max zeros below W's top bit = %ld\n", K, cnt, maxgap); return 0;
    }

    if (argc > 2 && !strcmp(argv[1], "adv")) {   /* a state with c >= 2 and a large margin after its overflow whose orbit halts at the 3rd overflow */
        long K = atol(argv[2]); long found = 0;
        for (int w02 = 0; w02 < 2; w02++) for (long k2 = 1; k2 <= K; k2++) for (unsigned long long p = 0; p < (1ULL << k2); p++) {
            long N = k2 + 12; BL t = bl_new(N); for (long i = 0; i < k2; i++) t.b[i] = (p >> i) & 1; t.b[N - 1] = 1; t.b[k2] = 1;
            if (autom(t, w02) != k2) { bl_free(&t); continue; }
            Img im; map1(t, w02, N, &im); BL W2 = bl_copy(im.whi); img_free(&im); bl_free(&t);
            long bw = bitlen(W2); long N2 = k2 + bw; BL z2 = bl_new(N2); for (long i = 0; i < k2; i++) z2.b[i] = (p >> i) & 1; for (long i = 0; i < bw; i++) z2.b[k2 + i] = W2.b[i];
            Img a; int r = map1(z2, w02, N2, &a); if (r) { bl_free(&z2); bl_free(&W2); continue; }
            Img b; int r2 = map1(a.zn, a.w0p, a.Np, &b); img_free(&a); if (r2 != 1) { if (!r2) img_free(&b); bl_free(&z2); bl_free(&W2); continue; }
            { static long hz = 0; hz++; long g = 0; while (N2 - 2 - g >= 0 && !z2.b[N2 - 2 - g]) g++; if (getenv("HZ")) printf("halter z2: w0=%d k2=%ld N2=%ld topgap=%ld (#%ld)\n", w02, k2, N2, g, hz); }
            /* z2 halts at its next overflow; look for a predecessor z1 with c1 >= 1 and stop length k1 <= 9 */
            for (int w01 = 0; w01 < 2; w01++) for (long k1 = 3; k1 <= 9; k1 += 2) for (unsigned long long q = 0; q < (1ULL << k1); q++) {
                long dN1 = (5 * k1 + 1) / 2, N1 = N2 - dN1; if (N1 < k1 + 4) continue;
                BL u = bl_new(k1 + 12); for (long i = 0; i < k1; i++) u.b[i] = (q >> i) & 1; u.b[k1 + 11] = 1; u.b[k1] = 1;
                if (autom(u, w01) != k1) { bl_free(&u); continue; }
                Img iu; map1(u, w01, k1 + 12, &iu); if (iu.w0p != w02 || iu.Np - (k1 + 12) != dN1) { img_free(&iu); bl_free(&u); continue; }
                BL W1 = bl_copy(iu.whi); img_free(&iu); bl_free(&u);
                /* R1 = W1 + z2 - 2^(N2-1) */
                BL R1 = bl_new(N2 + 2); int cy = 0; for (long i = 0; i < N2 + 2; i++) { int v = (i < W1.n ? W1.b[i] : 0) + (i < N2 - 1 ? z2.b[i] : 0) + cy; R1.b[i] = v & 1; cy = v >> 1; }
                if (!z2.b[N2 - 1]) { bl_free(&R1); bl_free(&W1); continue; }
                BL z1 = bl_new(N1); int okk = 1; for (long i = 0; i < k1; i++) z1.b[i] = (q >> i) & 1; for (long i = 0; i < R1.n; i++) { if (!R1.b[i]) continue; if (k1 + i >= N1) { okk = 0; break; } z1.b[k1 + i] = 1; }
                if (!okk || !z1.b[N1 - 1]) { bl_free(&z1); bl_free(&R1); bl_free(&W1); continue; }
                /* verify by the map: overflow 1 -> z2, overflow 2 -> halting input, overflow 3 halts */
                Img m1; int s1 = map1(z1, w01, N1, &m1); int good = 0; long marg = 0;
                if (!s1 && m1.Np == N2 && m1.w0p == w02 && nat_cmp(m1.zn, z2) == 0) { marg = bitlen(m1.X) - bitlen(m1.whi); Img m2; int s2 = map1(m1.zn, m1.w0p, m1.Np, &m2); if (!s2) { Img m3; int s3 = map1(m2.zn, m2.w0p, m2.Np, &m3); good = s3 == 1; if (!s3) img_free(&m3); img_free(&m2); } }
                if (!s1) img_free(&m1);
                if (good) { found++; int sg; long cb; long long cv; cinfo(z1, N1, &sg, &cb, &cv);
                    if (found <= 6 || getenv("ALL")) { printf("ADV w0=%d N=%ld c%c(bits %ld) k1=%ld margin-after=%ld -> z2 (w0=%d N=%ld k2=%ld) -> halts at overflow 3.  z1(lsb..)=", w01, N1, sg > 0 ? '+' : '-', cb, k1, marg, w02, N2, k2); for (long i = 0; i < N1; i++) putchar('0' + z1.b[i]); printf("\n"); } }
                bl_free(&z1); bl_free(&R1); bl_free(&W1); }
            bl_free(&z2); bl_free(&W2);
        }
        printf("adv K=%ld: %ld states with c >= 1 whose orbit halts at the 3rd overflow\n", K, found); return 0;
    }

    if (argc > 2 && !strcmp(argv[1], "flip")) {   /* c >= 2 with margin ~N after the overflow, but the next cascade runs off the top and c turns <= 0 */
        long N1 = atol(argv[2]);
        for (int w01 = 0; w01 < 2; w01++) {
            /* the shortest stopping prefix P1 for this w0: w0=0: 010 ; w0=1: search k=5 */
            unsigned long long P = 0; long k1 = 0;
            for (long k = 1; k <= 7 && !k1; k++) for (unsigned long long p = 0; p < (1ULL << k) && !k1; p++) { BL u = bl_new(k + 12); for (long i = 0; i < k; i++) u.b[i] = (p >> i) & 1; u.b[k] = 1; u.b[k + 11] = 1; if (autom(u, w01) == k) { k1 = k; P = p; } bl_free(&u); }
            BL u = bl_new(k1 + 12); for (long i = 0; i < k1; i++) u.b[i] = (P >> i) & 1; u.b[k1] = 1; u.b[k1 + 11] = 1; Img iu; map1(u, w01, k1 + 12, &iu); BL W1 = bl_copy(iu.whi); img_free(&iu); bl_free(&u);
            long L = N1 - k1; BL R = bl_new(L + 2); int cy = 0;   /* R = W1 + D, D(lsb..) = 1 (01)^m, |D| = L */
            for (long i = 0; i < L + 2; i++) { int d = i < L ? (i == 0 ? 1 : (i % 2 == 0)) : 0; int v = d + (i < W1.n ? W1.b[i] : 0) + cy; R.b[i] = v & 1; cy = v >> 1; }
            if (bitlen(R) != L) { printf("w0=%d: R does not fit\n", w01); continue; }
            BL z = bl_new(N1); for (long i = 0; i < k1; i++) z.b[i] = (P >> i) & 1; for (long i = 0; i < L; i++) z.b[k1 + i] = R.b[i];
            int sg; long cb; long long cv; cinfo(z, N1, &sg, &cb, &cv);
            Img a; int r = map1(z, w01, N1, &a); if (r) { printf("w0=%d: first overflow r=%d\n", w01, r); continue; }
            long marg = bitlen(a.X) - bitlen(a.whi); int sg2; long cb2; long long cv2; cinfo(a.zn, a.Np, &sg2, &cb2, &cv2);
            long k2 = autom(a.zn, a.w0p);
            Img b; int r2 = map1(a.zn, a.w0p, a.Np, &b);
            printf("flip w0=%d N=%ld: c%c (bits %ld), k=%ld, margin after = %ld; next state c%c (bits %ld) w0=%d N=%ld, its cascade %s",
                   w01, N1, sg > 0 ? '+' : '-', cb, k1, marg, sg2 > 0 ? '+' : '-', cb2, a.w0p, a.Np, k2 < 0 ? "runs off the top" : "stops");
            if (r2 == 0) { int sg3; long cb3; long long cv3; cinfo(b.zn, b.Np, &sg3, &cb3, &cv3); printf(", X''=%ld bits, then c%c%s (bits %ld)\n", bitlen(b.X), sg3 > 0 ? '+' : sg3 < 0 ? '-' : '0', sg3 <= 0 ? " (<= 0)" : "", cb3); img_free(&b); }
            else printf(", r=%d\n", r2);
            img_free(&a); bl_free(&z); bl_free(&R); bl_free(&W1);
        }
        return 0;
    }

    if (argc > 3 && !strcmp(argv[1], "flipall")) {   /* the flip construction for every stopping prefix P with |P| <= K, both w0, at N */
        long N1 = atol(argv[2]), K = atol(argv[3]); long long tot = 0, ok = 0; long minmarg = 1L << 40;
        for (int w01 = 0; w01 < 2; w01++) for (long k1 = 1; k1 <= K; k1++) for (unsigned long long P = 0; P < (1ULL << k1); P++) {
            BL u = bl_new(k1 + 12); for (long i = 0; i < k1; i++) u.b[i] = (P >> i) & 1; u.b[k1] = 1; u.b[k1 + 11] = 1;
            if (autom(u, w01) != k1) { bl_free(&u); continue; }
            Img iu; map1(u, w01, k1 + 12, &iu); BL W1 = bl_copy(iu.whi); img_free(&iu); bl_free(&u); tot++;
            long L = N1 - k1; BL R = bl_new(L + 2); int cy = 0;
            for (long i = 0; i < L + 2; i++) { int d = i < L ? (i == 0 ? 1 : (i % 2 == 0)) : 0; int v = d + (i < W1.n ? W1.b[i] : 0) + cy; R.b[i] = v & 1; cy = v >> 1; }
            if (bitlen(R) != L) { bl_free(&R); bl_free(&W1); continue; }
            BL z = bl_new(N1); for (long i = 0; i < k1; i++) z.b[i] = (P >> i) & 1; for (long i = 0; i < L; i++) z.b[k1 + i] = R.b[i];
            int sg; long cb; long long cv; cinfo(z, N1, &sg, &cb, &cv);
            Img a; int r = map1(z, w01, N1, &a);
            if (!r && sg > 0 && cb >= 2) { long marg = bitlen(a.X) - bitlen(a.whi); Img b; int r2 = map1(a.zn, a.w0p, a.Np, &b);
                if (r2 == 0) { int sg3; long cb3; long long cv3; cinfo(b.zn, b.Np, &sg3, &cb3, &cv3); if (bitlen(b.X) == 1 && sg3 <= 0) { ok++; if (marg < minmarg) minmarg = marg; } img_free(&b); } img_free(&a); }
            bl_free(&z); bl_free(&R); bl_free(&W1); }
        printf("flipall N=%ld K=%ld: %lld stopping prefixes, %lld give c>=2 -> (next cascade runs off the top) -> c<=0; smallest margin after the first overflow %ld\n", N1, K, tot, ok, minmarg);
        return 0;
    }

    if (argc > 5 && !strcmp(argv[1], "chain")) {   /* all (z, w0, N) with c >= 2 and margin >= M after the first overflow: does the orbit halt within S overflows? */
        long N1 = atol(argv[2]), N2 = atol(argv[3]), M = atol(argv[4]), S = atol(argv[5]);
        for (long N = N1; N <= N2; N++) { long long in = 0, halts = 0, shown = 0, neg = 0; long hist[64] = {0};
            for (int w0 = 0; w0 < 2; w0++) for (unsigned long long zv = 1ULL << (N - 1); zv < (1ULL << N); zv++) {
                BL z = bl_new(N); for (long i = 0; i < N; i++) z.b[i] = (zv >> i) & 1;
                int sg; long cb; long long cv; cinfo(z, N, &sg, &cb, &cv); if (!(sg > 0 && cv != 1)) { bl_free(&z); continue; }
                Img a; int r = map1(z, w0, N, &a); if (r) { bl_free(&z); continue; }
                if (bitlen(a.X) - bitlen(a.whi) < M) { img_free(&a); bl_free(&z); continue; } in++;
                BL cz = a.zn; a.zn.b = 0; int cw = a.w0p; long cN = a.Np; img_free(&a); int wentneg = 0;
                for (long s2 = 2; s2 <= S; s2++) {
                    int sgx; long cbx; long long cvx; cinfo(cz, cN, &sgx, &cbx, &cvx); if (sgx <= 0) wentneg = 1;
                    Img b; int rr = map1(cz, cw, cN, &b);
                    if (rr == 1) { halts++; hist[s2]++; if (shown++ < 5) printf("  N=%ld w0=%d z=%llu: c>=2, margin>=%ld, halts at overflow %ld\n", N, w0, zv, M, s2); break; }
                    if (rr) break; bl_free(&cz); cz = b.zn; b.zn.b = 0; cw = b.w0p; cN = b.Np; img_free(&b);
                    if (cN > 4000) break; }
                if (wentneg) neg++;
                bl_free(&cz); bl_free(&z); }
            printf("chain N=%ld M=%ld S=%ld: %lld starts, %lld halt (by overflow:", N, M, S, in, halts); for (int i = 2; i <= S; i++) printf(" %ld", hist[i]); printf("), %lld reach c<=0\n", neg); fflush(stdout); }
        return 0;
    }
    if (argc > 4 && !strcmp(argv[1], "close")) {
        PREDK = atoi(argv[2]); if (getenv("PM")) PM = atoi(getenv("PM")); long N1 = atol(argv[3]), N2 = atol(argv[4]);
        for (long N = N1; N <= N2; N++) { long long in = 0, esc = 0, halt = 0, shown = 0;
            for (int w0 = 0; w0 < 2; w0++) for (unsigned long long zv = 1; zv < (1ULL << N); zv++) {
                BL z = bl_new(N); for (long i = 0; i < N; i++) z.b[i] = (zv >> i) & 1;
                if (!pred(z, w0, N)) { bl_free(&z); continue; } in++;
                Img im; int r = map1(z, w0, N, &im);
                if (r == 1) { halt++; esc++; if (shown++ < 4) printf("  N=%ld w0=%d z=%llu -> HALT branch now\n", N, w0, zv); bl_free(&z); continue; }
                if (r) { printf("  bad form %d\n", r); bl_free(&z); continue; }
                int ok = pred(im.zn, im.w0p, im.Np);
                if (!ok) { esc++; if (shown++ < 4) { int sg; long cb; long long cv; cinfo(im.zn, im.Np, &sg, &cb, &cv); Img i2; int r2 = map1(im.zn, im.w0p, im.Np, &i2);
                    printf("  N=%ld w0=%d z=%llu -> N''=%ld w0''=%d c''%c%lld (bits %ld)%s\n", N, w0, zv, im.Np, im.w0p, sg > 0 ? '+' : '-', cv, cb, r2 == 1 ? "  NEXT IS HALT" : ""); if (!r2) img_free(&i2); } }
                img_free(&im); bl_free(&z); }
            printf("PRED %d PM=%d N=%ld: %lld inputs in PRED, %lld escape (%lld halt-branch now)\n", PREDK, PM, N, in, esc, halt); fflush(stdout); }
        return 0;
    }
    fprintf(stderr, "usage: orbit K | close PRED N1 N2\n"); return 2;
}
