/* agDY_chk.c (agent DY, 2026-12-31): computed checks for AGDY (defect propagation, F15).
 * Plain cell-level TM (F15) only; no macro shortcuts.  G1 / G2 / HALT are detected at every step (AGDD definitions).
 * Modes:
 *   agDY_chk lem SEED TRIALS        : Lemmas DY-1 (frame >= 3 context), DY-2 (run context), DY-3 (Delta absorption)
 *                                     on random digit-grammar words Y, against reference runs from the blank tape.
 *   agDY_chk root SEED TRIALS STEPS : random extended-grammar root words (G+, AGDY §2) with a long D3.0 tail; run the TM
 *                                     from blank L, R = 0 1^n 0 Z for STEPS steps; parse every root word in G+.
 *   agDY_chk parse FILE             : parse the root words of agDU_ra output (RET lines) in G+ (with AGDU's end segments).
 * Output: counts; every failure is printed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *M = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int wr[6][2], mv[6][2], nx[6][2];
#define NC (1 << 22)
static unsigned char tp[NC];
static unsigned long long rs = 88172645463325252ULL;
static unsigned rnd(unsigned n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs % n); }
static long nG, nHalt, nRB, nRA, faces[64]; static int nfaces;
/* ---------- word builder: digits right to left ---------- */
static char wb[2][400000];
static int wlen; static int wcur;
static void w_init(void) { wcur = 0; wlen = 0; wb[0][0] = 0; }
static void w_put(const char *pat, int borrow) { /* prepend pat; borrow: drop first cell of current word */
    char *rest = wb[wcur], *o = wb[1 - wcur]; int pl = strlen(pat), ol = 0;
    memcpy(o, pat, pl); ol = pl;
    if (borrow) { memcpy(o + ol, rest + 1, wlen - 1); ol += wlen - 1; } else { memcpy(o + ol, rest, wlen); ol += wlen; }
    o[ol] = 0; wcur = 1 - wcur; wlen = ol;
}
static void w_run(char *p, int k, char c) { for (int i = 0; i < k; i++) p[i] = c; p[k] = 0; }
static void w_Dp(int p, int s) { char b[200]; if (s) { w_run(b, p + 2, '1'); strcat(b, "0"); } else { strcpy(b, "10"); w_run(b + 2, p, '1'); strcat(b, "0"); } w_put(b, 0); }
static const char *D3pat[4] = {"1110", "1010", "11110", "10110"};
/* random normal digit; first: last digit placed (rightmost) */
static void w_rand_normal(int allowborrow) {
    int k = rnd(10);
    if (k < 7) { int s = rnd(4); if (!allowborrow && s >= 2) s = 0; w_put(D3pat[s], s >= 2); }
    else { int p = k == 7 ? 4 : k == 8 ? 7 : 10; w_Dp(p, rnd(2)); }
}
static int first_is_10(void) { return wlen >= 2 && wb[wcur][0] == '1' && wb[wcur][1] == '0'; }
/* ---------- TM ---------- */
static long run_tm(long h, int q, long maxt, long *tout, int stopmode, long hb, char *wout, long *jout) {
    /* stopmode 1: stop at the first A0 event whose L is one 1-run with blank left of it (from cell hb) and R starts with 1
       stopmode 2: stop at the first A0 event with blank L (cells < h all 0 from hb) after t > 0
       returns 0 stopped, 1 halt, 2 maxt, 3 overflow */
    long t = 0; nRB = nRA = 0; nfaces = 0; long hi = h + 10;
    for (long y = NC - 20; y > h; y--) if (tp[y]) { hi = y + 3; break; }
    while (t < maxt) {
        int r = tp[h];
        if (q == 0 && r == 0 && t > 0) {
            long j = 0; while (tp[h - 1 - j]) j++;
            int blank = 1; for (long y = h - 1 - j; y >= hb; y--) if (tp[y]) { blank = 0; break; }
            if (stopmode == 1 && blank && tp[h + 2] == 1) {
                long e = hi + 8; while (e > h + 3 && !tp[e - 1]) e--; long k = 0;
                for (long y = h + 3; y < e; y++) wout[k++] = '0' + tp[y]; wout[k] = 0; *jout = j; *tout = t; return 0;
            }
            if (stopmode == 2 && blank && j == 0) {
                long e = hi + 8; while (e > h + 2 && !tp[e - 1]) e--; long k = 0;
                for (long y = h + 2; y < e; y++) wout[k++] = '0' + tp[y]; wout[k] = 0; *tout = t; return 0;
            }
            if (tp[h + 2] == 0 && tp[h + 3] == 0) nRA++;
            else if (tp[h + 2] == 1 && !tp[h - 1 - j] && !tp[h - 2 - j] && tp[h - 3 - j]) {
                nRB++; long f = 0; while (tp[h - 3 - j - f]) f++; if (nfaces < 64) faces[nfaces++] = f;
            }
        }
        if (nx[q][r] < 0) { nHalt++; return 1; }
        if (q == 5 && r == 0 && tp[h - 1] == 0) { long L = 0; while (tp[h - 2 - L]) L++; if (L % 3 == 2) { nG++; printf("G1 t=%ld\n", t); } }
        if (q == 0 && r == 1) { long L0 = 0; while (tp[h - 1 - L0]) L0++; if (L0 == 2 && tp[h - 3] == 0) { long L = 0; while (tp[h - 4 - L]) L++; if (L % 3 == 2) { nG++; printf("G2 t=%ld\n", t); } } }
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; t++;
        if (h + 3 > hi) hi = h + 3;
        if (h < 50 || h > NC - 50) return 3;
    }
    return 2;
}
/* set tape: left part = cells string Lw ending at the head; head at A on marker; R = Rw after the 2-cell marker */
static long setup(const char *Lw, const char *Rw) {
    memset(tp, 0, NC); long base = 1000; long x = base;
    for (const char *p = Lw; *p; p++) tp[x++] = *p - '0';
    long h = x; x += 2; for (const char *p = Rw; *p; p++) tp[x++] = *p - '0';
    return h;
}
/* call value and output word: L = 1^b (blank left), R = 0 1^n 0 X; returns j+2 or -1; *rb = RB count */
static long callv(int b, int n, const char *X, char *w, long *rbout) {
    static char Lw[4096], Rw[400100]; w_run(Lw, b, '1');
    char *p = Rw; *p++ = '0'; for (int i = 0; i < n; i++) *p++ = '1'; *p++ = '0'; strcpy(p, X);
    long h = setup(Lw, Rw); long t, j; int r = run_tm(h, 0, 400000000L, &t, 1, 900, w, &j);
    *rbout = nRB + nRA; if (r) return -1; return j + 2;
}
/* T_n(X) for n = 3k+1 (A^(2^(k-1))) or n = 2 (Psi): reference run from blank */
static int Tref(int n, const char *X, char *w) { long rb; long v = callv(0, n, X, w, &rb); return (v == n + 3 || (n == 2 && v == 4)) && rb == 0; }
static int weq(const char *a, const char *b) { long la = strlen(a), lb = strlen(b); while (la && a[la-1]=='0') la--; while (lb && b[lb-1]=='0') lb--; return la == lb && !memcmp(a, b, la); }
/* ---------- G+ parser (AGDY §2) ---------- */
static const char *PS; static long PN; static int PERR; static char PBUF[4096]; static int PBL;
static int cellv(long i, int virt) { (void)virt; return i < PN ? PS[i] - '0' : 0; }
static int allzero(long i, int virt) { for (long k = i; k < PN + 2; k++) if (cellv(k, virt)) return 0; return 1; }
static void pb(const char *s) { int l = strlen(s); if (PBL + l < 4000) { memcpy(PBUF + PBL, s, l); PBL += l; PBUF[PBL] = 0; } }
/* parse enc(list) starting at index i of the (virtual) string; virt: a virtual 1 precedes. need10: first digit must be D_u.0 or D3.3 */
static int ends_ok(long i, int virt) {
    /* AGDU end segments: blank, E_a 1101011, A(E_a) 1001011, E_b 11011, A(E_b) 10011 */
    static const char *E[] = {"1101011", "1001011", "11011", "10011"};
    for (int e = 0; e < 4; e++) { long l = strlen(E[e]); int ok = 1; for (long k = 0; k < l; k++) if (cellv(i + k, virt) != E[e][k] - '0') { ok = 0; break; }
        if (ok && allzero(i + l, virt)) { pb(e == 0 ? " Ea" : e == 1 ? " AEa" : e == 2 ? " Eb" : " AEb"); return 1; } }
    return 0;
}
/* ---------- re-based parser (the one actually used) ---------- */
static int P2(const char *s, int virt, int need10) {
    /* s: suffix; virt: virtual leading 1 */
    static char tmp[800000]; long n = strlen(s);
    if (virt && !need10) { int z = 1; for (const char *c = s; *c; c++) if (*c == '1') { z = 0; break; } if (z) { pb(" $b"); return 1; } }   /* a last D3.2 / D3.3 borrowing from the blank (AGDU end segment) */
    if (virt) { if (n + 2 > (long)sizeof tmp) return 0; tmp[0] = '1'; memcpy(tmp + 1, s, n + 1); s = tmp; n++; }
    long i = 0; char b[64];
    int allz = 1; for (long k = 0; k < n; k++) if (s[k] == '1') { allz = 0; break; }
    if (allz) { if (need10) return 0; pb(" $"); return 1; }
    if (!need10) { PS = s; PN = n; if (ends_ok(0, 0)) return 1; }
    if (s[0] != '1') return 0;
    long k = 0; while (k < n && s[k] == '1') k++;
    if (k >= 2) {
        if (need10) return 0;
        long nx_ = k + 1; const char *r = nx_ <= n ? s + nx_ : s + n;
        int nextone = nx_ < n && s[nx_] == '1'; int restz = 1; for (long y = nx_; y < n; y++) if (s[y] == '1') { restz = 0; break; }
        if (k == 3) { if (nextone || restz) { pb(" 3.0"); return P2(r, 0, 0); } pb(" 3.0b"); return P2(r, 1, 1); }
        if (k == 4) { pb(" 3.2"); return P2(r, 1, 0); }
        if (k >= 5 && k % 3 == 0) { sprintf(b, " D%ld.1", k - 2); pb(b); return P2(r, 0, 0); }
        if (k >= 5 && k % 3 == 2) { sprintf(b, " W%ld.1", k - 2); pb(b); return P2(r, 0, 0); }
        return 0;
    }
    if (n < 2 || s[1] != '0') return 0;
    long k2 = 0; while (2 + k2 < n && s[2 + k2] == '1') k2++;
    long nx_ = 2 + k2 + 1; const char *r = nx_ <= n ? s + nx_ : s + n;
    int nextone = nx_ < n && s[nx_] == '1'; int restz = 1; for (long y = nx_; y < n; y++) if (s[y] == '1') { restz = 0; break; }
    if (k2 == 0) return 0;
    if (k2 == 1) { if (need10) return 0; if (nextone || restz) { pb(" 3.1"); return P2(r, 0, 0); } pb(" 3.1b"); return P2(r, 1, 1); }
    if (k2 == 2) { pb(" 3.3"); return P2(r, 1, 0); }
    if (k2 >= 4 && k2 % 3 == 1) { sprintf(b, " D%ld.0", k2); pb(b); return P2(r, 0, 0); }
    if (k2 >= 3 && k2 % 3 == 0) { if (need10) return 0; sprintf(b, " W%ld.0", k2); pb(b); return P2(r, 0, 0); }
    return 0;
}
static int parseG(const char *s) { PBL = 0; PBUF[0] = 0; return P2(s, 0, 0); }
static int count_defects(void) { int c = 0; for (char *p = PBUF; *p; p++) if (*p == 'W' || (*p == 'b' && p[-1] != ' ')) c++; return c; }
/* ---------- random words ---------- */
static void rand_normal_word(int K) { w_init(); for (int d = 0; d < K; d++) { if (d < 8) w_put("1110", 0); else w_rand_normal(1); } }
static void rand_gplus_word(int K, int ndef) {
    w_init(); int pos[4]; for (int i = 0; i < ndef; i++) pos[i] = 10 + rnd(K - 10);
    for (int d = 0; d < K; d++) {
        if (d < 8) { w_put("1110", 0); continue; }
        int isdef = 0; for (int i = 0; i < ndef; i++) if (pos[i] == d) isdef = 1;
        if (!isdef) { w_rand_normal(1); continue; }
        int kind = rnd(3);
        if (kind == 0) { int q = 3 * (1 + rnd(3)); if (rnd(2)) { char b[64]; w_run(b, q + 2, '1'); strcat(b, "0"); w_put(b, 0); } else { char b[64]; strcpy(b, "10"); w_run(b + 2, q, '1'); strcat(b, "0"); w_put(b, 0); } }
        else { /* Delta: next digit D_u.0 or D3.3, then D3.0b or D3.1b */
            if (rnd(2)) w_Dp(rnd(2) ? 4 : 7, 0); else w_put("10110", 1);
            d++; w_put(rnd(2) ? "1110" : "1010", 1);
        }
    }
}
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + 7 * q + 3 * r;
        if (p[2] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    if (argc < 3) { fprintf(stderr, "usage: see header\n"); return 1; }
    static char Y[400000], w1[400000], w2[400000], U[400000], R[400000], Lw[8192], Rw[400100], pred[400000];
    if (!strcmp(argv[1], "lem")) {
        rs += strtoull(argv[2], 0, 10) * 2654435761ULL; long T = atol(argv[3]);
        long ok1 = 0, ok2 = 0, ok3 = 0, bad = 0, skip = 0;
        for (long tr = 0; tr < T; tr++) {
            int m = 1 + rnd(4), sig = rnd(3);
            rand_normal_word(4 * m + 14 + rnd(8)); strcpy(Y, wb[wcur]); if (Y[0] != '1') { skip++; continue; }
            /* U = 11 0 tl(Y) (m = 1) or 1^(3m-2) 0 T_{3m-2}(Y) (m >= 2) */
            if (m == 1) { strcpy(U, "110"); strcat(U, Y + 1); }
            else { if (!Tref(3 * m - 2, Y, w2)) { skip++; continue; } w_run(U, 3 * m - 2, '1'); strcat(U, "0"); strcat(U, w2); }
            /* R_sigma = (1110)^sig 111 0 0 U */
            R[0] = 0; for (int i = 0; i < sig; i++) strcat(R, "1110"); strcat(R, "11100"); strcat(R, U);
            /* DY-1: L = 1^c 0^f (1110)^sig, call 0 1^(3m) 0 Y */
            int c = 3 * (1 + rnd(3)), K = rnd(4), f = 3 * K + 3;
            w_run(Lw, c, '1'); for (int i = 0; i < f; i++) strcat(Lw, "0"); for (int i = 0; i < sig; i++) strcat(Lw, "1110");
            { char *p = Rw; *p++ = '0'; for (int i = 0; i < 3 * m; i++) *p++ = '1'; *p++ = '0'; strcpy(p, Y); }
            long h = setup(Lw, Rw), t, j; nG = 0; int rr = run_tm(h, 0, 400000000L, &t, 1, 900, w1, &j);
            int good = 0;
            if (!rr && j == c - 1 && nRB == 1 && nRA == 0 && faces[0] == 3 && nG == 0) {
                if (K == 0) { strcpy(pred, "10"); strcat(pred, R + 1); good = weq(pred, w1); }
                else { if (Tref(3 * K + 1, R, w2)) { w_run(pred, 3 * K, '1'); strcat(pred, "0"); strcat(pred, w2); good = weq(pred, w1); } else { skip++; good = -1; } }
            }
            if (good == 1) ok1++; else if (good == 0) { bad++; if (bad < 6) printf("DY1 FAIL m=%d sig=%d c=%d f=%d rr=%d j=%ld nRB=%ld nRA=%ld face=%ld\n got  %.100s\n pred %.100s\n", m, sig, c, f, rr, j, nRB, nRA, nfaces ? faces[0] : -1, w1, pred); }
            /* DY-2: L = 1^e 0 (1110)^sig, e >= 4: owner returns e with word 1 0 1 0 (1110)^sig 0 U */
            int e = 3 * (2 + rnd(3));
            w_run(Lw, e, '1'); strcat(Lw, "0"); for (int i = 0; i < sig; i++) strcat(Lw, "1110");
            h = setup(Lw, Rw); nG = 0; rr = run_tm(h, 0, 400000000L, &t, 1, 900, w1, &j);
            strcpy(pred, "1010"); for (int i = 0; i < sig; i++) strcat(pred, "1110"); strcat(pred, "0"); strcat(pred, U);
            if (!rr && j == e - 2 && nRB == 1 && nRA == 0 && nfaces == 1 && faces[0] == 3 && nG == 0 && weq(pred, w1)) ok2++;
            else { bad++; if (bad < 20) printf("DY2 FAIL m=%d sig=%d e=%d rr=%d j=%ld nRB=%ld nf=%d f0=%ld\n got  %.80s\n pred %.80s\n Y    %.80s\n", m, sig, e, rr, j, nRB, nfaces, faces[0], w1, pred, Y); }
            /* DY-3: A(1010 0 U) = 1^(3m+3) 0 T_{3m+1}(Y) (Delta absorption, sigma = 0) */
            strcpy(Rw, "1010"); strcat(Rw, "0"); strcat(Rw, U);
            if (Tref(4, Rw, w1) && Tref(3 * m + 1, Y, w2)) { w_run(pred, 3 * m + 3, '1'); strcat(pred, "0"); strcat(pred, w2);
                if (weq(pred, w1)) ok3++; else { bad++; if (bad < 20) printf("DY3 FAIL m=%d\n", m); } } else skip++;
        }
        printf("LEM DY1 %ld DY2 %ld DY3 %ld identical; failures %ld; skipped %ld; G %ld\n", ok1, ok2, ok3, bad, skip, nG);
        return 0;
    }
    if (!strcmp(argv[1], "root")) {
        rs += strtoull(argv[2], 0, 10) * 2654435761ULL; long T = atol(argv[3]); long S = atol(argv[4]);
        long nmid = 0, nret = 0, nfail = 0, nGt = 0, nhalt = 0, nrbt = 0, ndefret = 0, nend = 0;
        for (long tr = 0; tr < T; tr++) {
            int n = rnd(3) == 0 ? 4 : rnd(2) ? 7 : 10;
            rand_gplus_word(60 + rnd(40), 1 + rnd(2)); strcpy(Y, wb[wcur]);
            if (!parseG(Y)) { printf("BUILD PARSE FAIL %s\n", Y); continue; }
            char *p = Rw; *p++ = '0'; for (int i = 0; i < n; i++) *p++ = '1'; *p++ = '0'; strcpy(p, Y);
            long h = setup("", Rw); int q = 0; long left = S; nG = 0;
            while (left > 0) {
                long t; long hb = 900; int r = run_tm(h, q, left, &t, 2, hb, w1, 0);
                nrbt += nRB; if (r == 1) { nhalt++; break; } if (r) break;
                left -= t;
                /* w1 = R after marker: 0 1^n 0 X */
                long i = 0; if (w1[0] != '0') { nmid++; h = setup("", w1); q = 0; continue; }   /* blank L, R starts with 1: the A0 event inside ROOTRS, not a root return */
                long k = 0; while (w1[1 + k] == '1') k++;
                if (nRA) { nend++; break; }                 /* reached the right end: stop this trial */
                if (k % 3 == 0) ndefret++;
                nret++;
                if (k == 2) { U[0] = '1'; strcpy(U + 1, w1 + 2 + k); } else strcpy(U, w1 + 2 + k);   /* root at n = 2 carries tl(Z): parse Z = 1 X (AGDY ROOTRS) */
                if (!parseG(U)) { nfail++; if (nfail < 20) printf("ROOT PARSE FAIL n=%ld X=%.120s\n", k, w1 + 2 + k); break; }
                (void)i;
                /* continue: find head: re-setup from the dumped tape (L blank) */
                h = setup("", w1); q = 0;
            }
            nGt += nG;
        }
        fflush(stdout); printf("ROOT mid %ld trials %ld returns %ld (n=0 mod 3: %ld) parsefail %ld G %ld halt %ld RB %ld stopped-at-end %ld\n", nmid, T, nret, ndefret, nfail, nGt, nhalt, nrbt, nend);
        return 0;
    }
    if (!strcmp(argv[1], "parse")) {
        FILE *fp = fopen(argv[2], "r"); if (!fp) return 1; static char line[2000000]; long nr = 0, nok = 0, nd = 0; long tmin = argc > 3 ? atol(argv[3]) : 0;
        static char cells[2000000];
        while (fgets(line, sizeof line, fp)) {
            if (strncmp(line, "RET ", 4)) continue;
            long t = atol(line + 6); if (t < tmin) continue;
            char *r = strstr(line, "R:"); if (!r) continue; r += 2; long n = 0; char *s = r; int first = 1; long nlen = -1;
            /* R: .1 aN .1 X... $ */
            while (*s && *s != '$') { while (*s == ' ') s++; if (*s == '$' || !*s) break; char c = *s++; long k = strtol(s, &s, 10);
                if (first) { first = 0; if (c != '.' || k < 1) break; if (k > 1) { /* n = 0? */ } cells[n++] = '0'; for (long y = 1; y < k; y++) cells[n++] = '0'; continue; }
                for (long y = 0; y < k && n < 1999000; y++) cells[n++] = c == 'a' ? '1' : '0'; }
            cells[n] = 0; nr++;
            long k = 0; while (cells[1 + k] == '1') k++;
            if (k == 2) cells[1 + k] = '1';   /* root at n = 2 (ROOTRS restart) carries tl(Z) */
            if (parseG(k == 2 ? cells + 1 + k : cells + 2 + k)) { nok++; if (strchr(PBUF, 'W') || strstr(PBUF, "b ") || PBUF[strlen(PBUF) - 1] == 'b') { nd++; printf("DEFECT t=%ld n=%ld:%s\n", t, k, PBUF); } }
            else printf("NOPARSE t=%ld n=%ld %.160s\n   partial:%s\n", t, k, cells + 2 + k, PBUF);
        }
        printf("PARSE roots %ld parsed %ld (with a defect digit %ld)\n", nr, nok, nd);
        return 0;
    }
    return 1;
}
