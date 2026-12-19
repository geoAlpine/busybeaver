/* agBM_pi.c -- agent BM, 2026-12-20. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * (Pi) births inside single HOME transitions.  stdin lines "a r k1 .. km" (HOME(a,k,r) as agAY_step: tape
 * 1 (001)^a 01 [(001)^ki 0001]_i (0001)^r, state D two cells right of the last 1).  For each line the machine runs to the
 * first next HOME (same recogniser as agAY_step; trailing zero k's are read as r).  env TR = number of chained transitions
 * per line (default 1), MAXST step cap per transition.
 * At every Lemma C type-(ii) birth (A0 at c, T[c-1]=1, T[c+1..c+3]=110) w = T[c+4..] = (110)^m S_eff, m maximal, n = m+1:
 *   PI  : n odd and S_eff starts 10;   M2 : n even and S_eff starts 111;   other.
 * For PI and M2 births the pair life (AGBA: from D at c+4 with c-1..c+3 = 11001, until the head reaches c) is run on a copy of
 * w (blank beyond the tape); BAD = an excursion from c+5 started by E0 with c+1,c+3,c+4 = 0 (P7/P9) returns in B or D.
 * For PI births Z = T[c+3n+2..] is tokenised greedily (AGAD tokens) and classed:
 *   0 blank, 1 E1(0), 2 C(0)^j E1(0) j>=1, 3 C(2p) E1(0) p>=1, 4 C(2p) blank, 5 other word in C(>=0)* E1(0) or blank,
 *   6 in L_tok (no C(-1), no H(even), no adjacent H, end E1(0)/blank) but not 0..5, 7 outside L_tok.
 * Classes 0..4 are covered by whole-life rules (BE/BG for n>=3 in 0,1,2; BK for 3,4 and for n=1).  n=1 with class 2 is listed apart.
 * Output: per transition kind (a=0 start or a>0 start) counts, examples (NPR), and a SUMMARY.
 * Machine stepping is here in C.   cc -O2 -o _build/agBM_pi agBM_pi.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char *T, *lb; static long CAPN, LBN;
static long K[1 << 20], nk, ha, hr, hiw;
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
/* pair life on a copy; returns 1 bad, 2 halt, 3 runaway, 0 ok */
static int life(long c, long last) {
    long L = last - (c + 4) + 1; if (L < 0) L = 0;
    long need = L + 64 + 3 * L + 100000; if (need > LBN) { free(lb); LBN = 2 * need; lb = malloc(LBN); }
    const long o = 8; memset(lb, 0, LBN);
    lb[o - 1] = 1; lb[o] = 1; lb[o + 1] = 0; lb[o + 2] = 0; lb[o + 3] = 1;
    for (long i = 0; i < L; i++) lb[o + 4 + i] = T[c + 4 + i];
    long h = o + 4; int q = 3, open = 0, kind = 0;
    for (long long s = 0; s < 4000000000LL; s++) {
        if (h <= o) return 0;
        int r = lb[h]; if (NX[q][r] < 0) return 2;
        int mv = MV[q][r];
        if (h == o + 5 && mv > 0) { open = 1; kind = (q == 4 && r == 0 && !lb[o + 1] && !lb[o + 3] && !lb[o + 4]); }
        lb[h] = WR[q][r]; h += mv; q = NX[q][r];
        if (h >= LBN - 8) return 3;
        if (mv < 0 && h == o + 5 && open) { open = 0; if (kind && (q == 1 || q == 3)) return 1; }
    }
    return 3;
}
static int zclass(long p, long last, char *out, int maxo) {
    int o = 0; out[0] = 0;
    if (p > last) { snprintf(out, maxo, "blank"); return 0; }
    int ntok = 0, allc0 = 1, inC = 1, inL = 1, prevH = 0; long firstc = -9; int endt = -1; long endx = 0;
    for (;;) {
        long x = 0, q = p; while (q + 2 <= last && T[q] == 0 && T[q + 1] == 1 && T[q + 2] == 1) { x++; q += 3; }
        if (q > last) { endt = 0; endx = x; if (o < maxo - 40) o += sprintf(out + o, "E0(%ld)", x); break; }
        if (T[q] == 0 && T[q + 1] == 1 && q + 1 == last) { endt = 1; endx = x; if (o < maxo - 40) o += sprintf(out + o, "E1(%ld)", x); break; }
        if (T[q] == 1) { long y = x - 1; if (o < maxo - 40) o += sprintf(out + o, "C(%ld) ", y);
            if (y < 0) { inC = 0; inL = 0; } if (y != 0) allc0 = 0; if (ntok == 0) firstc = y; prevH = 0; p = q + 1; }
        else { if (o < maxo - 40) o += sprintf(out + o, "H(%ld) ", x); inC = 0; allc0 = 0; if (x % 2 == 0 || prevH) inL = 0; prevH = 1; firstc = -99; p = q + 1; }
        ntok++;
    }
    int endE10 = (endt == 1 && endx == 0);
    if (endt == 0 || !endE10) { inC = 0; inL = 0; }
    if (endE10 && ntok == 0) return 1;
    if (endE10 && allc0) return 2;
    if (endE10 && ntok == 1 && firstc >= 2 && firstc % 2 == 0) return 3;
    if (inC) return 5;
    if (inL) return 6;
    return 7;
}
static long long cnt[2][12], piBad[2], m2n[2], m2Bad[2], n1c2[2], ntrans[2], nhalt, ncap; static int NPR, nprt;
static long long nhist[64];
static long long MAXST, totst; static int trpi; static char trcls[4096]; static int trclo; static long trid;
static int one(long a, long *k, long n, long r) {
    int kind = a > 0;
    long len = 4 + 3 * a + 2; for (long i = 0; i < n; i++) len += 3 * k[i] + 4; len += 4 * r;
    long need = 8 * len + 1000000; if (need > CAPN) { free(T); CAPN = need; T = malloc(CAPN); }
    memset(T, 0, CAPN);
    long x = CAPN / 2; long lo = x; T[x++] = 1;
    for (long u = 0; u < a; u++) { x += 2; T[x++] = 1; }
    x += 1; T[x++] = 1;
    for (long i = 0; i < n; i++) { for (long u = 0; u < k[i]; u++) { x += 2; T[x++] = 1; } x += 3; T[x++] = 1; }
    for (long i = 0; i < r; i++) { x += 3; T[x++] = 1; }
    long h = x + 1, hi = h; int st = 3; long long t; int res = 0; trpi = 0; trclo = 0; trcls[0] = 0;
    for (t = 1; t <= MAXST; t++) {
        int b = T[h];
        if (st == 0 && b == 0 && T[h - 1] == 1 && T[h + 1] == 1 && T[h + 2] == 1 && T[h + 3] == 0) {
            long c = h, p = c + 4; int m = 0; while (T[p] == 1 && T[p + 1] == 1 && T[p + 2] == 0) { m++; p += 3; }
            int nn = m + 1; long last = hi + 2; while (last > c && !T[last]) last--;
            if (nn % 2 == 1 && T[p] == 1 && T[p + 1] == 0) {
                char zs[600]; int zc = zclass(p + 1, last, zs, 600);
                cnt[kind][zc]++; if (nn < 64) nhist[nn]++; trpi++; if (trclo < 4000) trclo += sprintf(trcls + trclo, " %d/%d", nn, zc);
                if (nn == 1 && zc == 2) n1c2[kind]++;
                int bad = life(c, last); if (bad) piBad[kind]++;
                if ((zc >= 5 || bad || (nn == 1 && zc == 2)) && nprt < NPR) { nprt++;
                    printf("PI start HOME(%ld,[", a); for (long i = 0; i < n && i < 30; i++) printf(i ? ",%ld" : "%ld", k[i]); if (n > 30) printf(",..");
                    printf("],%ld) t=%lld n=%d class=%d bad=%d Z=%s\n", r, t, nn, zc, bad, zs); }
            } else if (nn % 2 == 0 && T[p] == 1 && T[p + 1] == 1 && T[p + 2] == 1) {
                m2n[kind]++; int bad = life(c, last); if (bad) m2Bad[kind]++;
                if (nprt < NPR) { nprt++; printf("M2 start a=%ld n=%ld t=%lld nn=%d bad=%d\n", a, n, t, nn, bad); }
            }
        }
        int nx = NX[st][b]; if (nx < 0) { res = 1; break; }
        T[h] = WR[st][b]; h += MV[st][b]; st = nx; if (h < lo) lo = h;
        if (h < 16 || h > CAPN - 16) { res = 3; break; }
        if (h > hi) { hi = h; if (st == 3 && home(lo, h)) { res = 2; break; } }
    }
    totst += t;
    if (getenv("TRPR")) { long cp = n >= 2 ? k[0] + 4 * k[1] + 6 - 2 * (n + r) : k[0] + 4 - 2 * r; int ev = k[0] >= 2; for (long i = 0; i < n; i++) if (k[i] % 2) ev = 0; printf("TR %ld res=%d a=%ld r=%ld m=%ld k1=%ld k2=%ld cprime=%ld alleven_k1ge2=%d t=%lld pi=%d%s\n", trid, res, a, r, n, k[0], n > 1 ? k[1] : -1, cp, ev, t, trpi, trcls); }
    if (getenv("LISTPR") && a == 0) { printf("LIST %ld %ld", a, r); for (long i = 0; i < n; i++) printf(" %ld", k[i]); printf("\n"); }
    trid++;
    if (getenv("PROG") && !kind) { printf("PROG trans=%lld steps=%lld PI:", ntrans[0] + ntrans[1], totst); for (int i = 0; i < 8; i++) printf(" %lld", cnt[0][i] + cnt[1][i]); printf(" bad=%lld M2=%lld\n", piBad[0] + piBad[1], m2n[0] + m2n[1]); fflush(stdout); }
    if (res == 2) ntrans[kind]++; else if (res == 1) nhalt++; else ncap++;
    return res;
}
int main(void) {
    MAXST = getenv("MAXST") ? atoll(getenv("MAXST")) : 2000000000LL; NPR = getenv("NPR") ? atoi(getenv("NPR")) : 30;
    long TR = getenv("TR") ? atol(getenv("TR")) : 1;
    CAPN = 1 << 22; T = malloc(CAPN); LBN = 1 << 20; lb = malloc(LBN);
    static long k[1 << 20]; static char buf[1 << 22];
    while (fgets(buf, sizeof buf, stdin)) { char *s = buf, *e; long a = strtol(s, &e, 10); if (e == s) continue; s = e;
        long r = strtol(s, &e, 10); if (e == s) continue; s = e; long n = 0;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; k[n++] = v; s = e; }
        for (long it = 0; it < TR && n; it++) { if (one(a, k, n, r) != 2 || nk > (1 << 18)) break;
            a = ha; r = hr; n = nk; memcpy(k, K, nk * sizeof(long)); } }
    const char *cn[8] = {"blank", "E1(0)", "C(0)^j E1(0)", "C(2p) E1(0)", "C(2p) blank", "other C(>=0)*E1(0)", "other L_tok", "outside L_tok"};
    for (int kd = 0; kd < 2; kd++) { printf("SUMMARY start %s: transitions %lld\n", kd ? "a>0" : "a=0", ntrans[kd]);
        for (int i = 0; i < 8; i++) if (cnt[kd][i]) printf("  PI Z class %-20s %lld\n", cn[i], cnt[kd][i]);
        printf("  PI bad %lld   n=1 with C(0)^j E1(0) %lld   M2 births %lld  M2 bad %lld\n", piBad[kd], n1c2[kd], m2n[kd], m2Bad[kd]); }
    printf("PI n histogram:"); for (int i = 0; i < 64; i++) if (nhist[i]) printf(" n=%d:%lld", i, nhist[i]); printf("\n");
    printf("halts %lld caps %lld steps %lld\n", nhalt, ncap, totst);
    return 0;
}
