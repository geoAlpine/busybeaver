/* agHE_call.c (agent HE, 2027-01-02): one F15 root call on a random small root word, three ways:
 *   (1) the plain TM (own simulator, transition table written from the machine string below),
 *   (2) the arithmetic engine agFT_jump.c (run as a subprocess on a V line; its printed next V line is the prediction),
 *   (3) for non-birth calls, an independent re-implementation of the three call rules as AGFL/AGFO/AGFT state them:
 *         clean (FL-1)      val += 2^e                       (val + 2^e < th; th = 2*4^(nu-1) for blank W, else 4^nu)
 *         EXT (FO-1, gen.)  W blank, 2*4^(nu-1) <= val+2^e < 4^nu: low nu-1 digits = (val+2^e) mod 4^(nu-1),
 *                           top digit t = (val+2^e) div 4^(nu-1) in {2,3} becomes the end word E_a (t=2) / A(E_a) (t=3)
 *         absorb (FO-2)     W in {11, E_b, E_a}, 4^nu <= val+2^e < 2*4^nu: val -= 4^nu, W -> 1 / A(E_b) / A(E_a)
 *       and n -> n+3, prefix unchanged, in all three.
 * The result of (2) and (3) is encoded as cells (G+ encoding; W words as in agFW_inst.py; a top D3.2/3 under a blank W
 * is the E_a/A(E_a) pseudo-digit) and compared with the TM's next root return cell by cell.
 * No Python; every TM step is here.  usage: agHE_call SEED NINST MAXM JUMPBIN [MODE]
 *   MODE 0: random (prefix, V, W, m); MODE 1: m chosen so that the call is special (EXT/absorb/birth) more often.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long ull;
/* F15 = 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF, states A..F = 0..5 */
static const char *MSTR = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int TW[6][2], TM_[6][2], TN[6][2];
static void mktable(void) {
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) {
        const char *q = MSTR + 7 * s + 3 * b;
        if (q[0] == '-') { TN[s][b] = -1; TW[s][b] = 0; TM_[s][b] = 0; continue; }
        TW[s][b] = q[0] - '0'; TM_[s][b] = q[1] == 'R' ? 1 : -1; TN[s][b] = q[2] - 'A';
    }
}
#define TL (1 << 21)
static unsigned char tp[TL];
/* run from "state A on the first cell of cells" (everything left blank) to the next root return:
   state A, no 1 left of the head, cells 0 0 0 1 at the head.  out = cells from the head to the last 1. */
static int tmrun(const char *cells, long long lim, char *out, int outcap) {
    memset(tp, 0, sizeof tp);
    int base = TL / 4, hd = base, st = 0, nl = 0; int len = (int)strlen(cells);
    for (int i = 0; i < len; i++) tp[base + i] = (unsigned char)(cells[i] - '0');
    for (long long t = 0;; t++) {
        if (t > 0 && st == 0 && nl == 0 && !tp[hd] && !tp[hd + 1] && !tp[hd + 2] && tp[hd + 3]) break;
        if (t > lim) return -3;
        int b = tp[hd]; if (TN[st][b] < 0) return -1;            /* halt */
        int w = TW[st][b]; int old = tp[hd]; tp[hd] = (unsigned char)w; (void)old;
        if (TM_[st][b] > 0) { nl += w; hd++; } else { hd--; nl -= tp[hd]; }
        st = TN[st][b];
        if (hd < 4 || hd > TL - 8) return -2;
    }
    int e = TL - 1; while (e > hd && !tp[e]) e--;
    int k = 0; for (int i = hd; i <= e && k < outcap - 1; i++) out[k++] = (char)('0' + tp[i]);
    out[k] = 0; return 0;
}
/* digits: t=3 D3.s, t=1 D_p.s */
typedef struct { int t, p, s; } dg;
typedef struct { long long n; int np; dg pre[64]; int nu; ull val; int W; } state;   /* W: 0 blank 1 one 2 11 3 Eb 4 AEb 5 Ea 6 AEa */
static const char *WC[7] = { "", "1", "11", "11011", "10011", "1101011", "1001011" };
static const char *WN[7][2] = { { "| $", "|b ?" }, { "| a1 $", "|b $" }, { "| a2 $", "|b a1 $" }, { "| a2 .1 a2 $", "|b a1 .1 a2 $" },
                                { "| a1 .2 a2 $", "|b .2 a2 $" }, { "| a2 .1 a1 .1 a2 $", "|b a1 .1 a1 .1 a2 $" }, { "| a1 .2 a1 .1 a2 $", "|b .2 a1 .1 a2 $" } };
static int dcells(const dg *d, char *o) {
    int k = 0;
    if (d->t == 3) { static const char *c[4] = { "1110", "1010", "11110", "10110" }; strcpy(o, c[d->s]); return (int)strlen(o); }
    if (d->s == 1) { for (int i = 0; i < d->p + 2; i++) o[k++] = '1'; o[k++] = '0'; }
    else { o[k++] = '1'; o[k++] = '0'; for (int i = 0; i < d->p; i++) o[k++] = '1'; o[k++] = '0'; }
    o[k] = 0; return k;
}
/* encode a state; returns 0 if a borrow meets a 0 cell (not encodable) */
static int encode(const state *S, char *o) {
    int k = 0; o[k++] = '0'; o[k++] = '0'; o[k++] = '0'; for (long long i = 0; i < S->n; i++) o[k++] = '1'; o[k++] = '0';
    dg all[200]; int na = 0; for (int i = 0; i < S->np; i++) all[na++] = S->pre[i];
    int nu = S->nu, W = S->W;
    int top = nu ? (int)((S->val >> (2 * (nu - 1))) & 3) : 0;
    if (W == 0 && nu && top >= 2) { W = top == 2 ? 5 : 6; nu--; }        /* E_a convention */
    for (int i = 0; i < nu; i++) { dg d = { 3, 0, (int)((S->val >> (2 * i)) & 3) }; all[na++] = d; }
    int borrow = 0; char c[256];
    for (int i = 0; i < na; i++) {
        int L = dcells(&all[i], c); const char *q = c;
        if (borrow) { if (c[0] != '1') return 0; q++; L--; }
        memcpy(o + k, q, (size_t)L); k += L;
        borrow = all[i].t == 3 && all[i].s >= 2;
    }
    const char *w = WC[W];
    if (borrow) { if (w[0] != '1') return 0; w++; }
    strcpy(o + k, w); k += (int)strlen(w);
    while (k > 0 && o[k - 1] == '0') k--;
    o[k] = 0; return 1;
}
static int walk(const state *S, long long *eV) {
    long long e = (S->n - 1) / 3 - 1;
    for (int i = 0; i < S->np; i++) {
        if (S->pre[i].t == 3) { if (e < 2) return 0; e -= 2; }
        else { if (e < 1) return 0; e += (S->pre[i].p - 1) / 3 - 2; }
    }
    *eV = e; return 1;
}
static void vline(const state *S, char *o, long long root) {
    int k = sprintf(o, "V %lld n=%lld :", root, S->n);
    for (int i = 0; i < S->np; i++) k += S->pre[i].t == 3 ? sprintf(o + k, " 3.%d", S->pre[i].s) : sprintf(o + k, " D%d.%d", S->pre[i].p, S->pre[i].s);
    int top = S->nu ? (int)((S->val >> (2 * (S->nu - 1))) & 3) : 0;
    sprintf(o + k, " | nu=%d val=%llx %s", S->nu, S->val, WN[S->W][top >= 2]);
}
static int parsev(const char *s, state *S) {
    int off; long long root;
    if (sscanf(s, "V %lld n=%lld :%n", &root, &S->n, &off) != 2) return 0;
    s += off; S->np = 0; char tk[128];
    while (sscanf(s, " %127s%n", tk, &off) == 1 && tk[0] != '|') {
        if (tk[0] == '3') { dg d = { 3, 0, tk[2] - '0' }; S->pre[S->np++] = d; }
        else if (tk[0] == 'D') { dg d = { 1, 0, 0 }; sscanf(tk, "D%d.%d", &d.p, &d.s); S->pre[S->np++] = d; }
        else return 0;
        if (S->np >= 60) return 0;
        s += off;
    }
    const char *vp = strstr(s, "nu="); if (!vp) return 0;
    char hex[256]; if (sscanf(vp, "nu=%d val=%255s%n", &S->nu, hex, &off) != 2) return 0; vp += off;
    if (strlen(hex) > 15) return 0;
    S->val = strtoull(hex, 0, 16);
    while (*vp == ' ') vp++;
    S->W = -1; for (int a = 0; a < 7; a++) for (int b = 0; b < 2; b++) if (!strncmp(vp, WN[a][b], strlen(WN[a][b]))) S->W = a;
    return S->W >= 0;
}
/* the engine on one call; returns 1 with the state, 0 on STOP (reason in why) */
static int subt;   /* birth subtype from the END line: 0 CUT, 1 D1 S0 level 0, 2 D1 S0 up, 3 D1 S up */
static int engine(const char *bin, const state *S, state *O, char *why) {
    char vl[4096], cmd[8192]; vline(S, vl, 99);
    snprintf(cmd, sizeof cmd, "%s '%s' 100", bin, vl);
    FILE *f = popen(cmd, "r"); if (!f) { strcpy(why, "popen"); return 0; }
    char line[8192], last[8192] = ""; int nv = 0; why[0] = 0;
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "V ", 2)) { strcpy(last, line); nv++; }
        if (!strncmp(line, "STOP", 4)) { strncpy(why, line, 200); why[200] = 0; }
        if (!strncmp(line, "END", 3)) { const char *q; subt = -1;
            if ((q = strstr(line, "CUT=")) && atoi(q + 4)) subt = 0;
            if ((q = strstr(line, "D1_S0_level0=")) && atoi(q + 13)) subt = 1;
            if ((q = strstr(line, "D1_S0_up=")) && atoi(q + 9)) subt = 2;
            if ((q = strstr(line, "D1_S_up=")) && atoi(q + 8)) subt = 3; }
    }
    pclose(f);
    if (why[0]) return 0;
    if (nv < 2) { strcpy(why, "noV"); return 0; }
    if (!parsev(last, O)) { strcpy(why, "parse"); return 0; }
    return 1;
}
/* independent non-birth call rules; returns kind 1 clean 2 EXT 3 absorb, 0 = birth/other */
static int PLANT;
static int mine(const state *S, state *O) {
    long long e; if (!walk(S, &e)) return -1;
    if (e > 60) return -1;
    *O = *S; O->n = S->n + 3;
    ull g = S->val + (1ULL << e), c4 = 1ULL << (2 * S->nu);
    if (S->W == 0) {
        ull th = 1ULL << (2 * S->nu - 1);
        if (g < th) { O->val = g; return 1; }
        if (g < c4) { O->val = g & ((1ULL << (2 * (S->nu - 1))) - 1); O->nu = S->nu - 1; O->W = (g >> (2 * (S->nu - 1))) == 2 ? 5 : 6; if (PLANT == 1) O->W = 11 - O->W; return 2; }
        return 0;
    }
    if (g < c4) { O->val = g; if (PLANT == 3 && e == 0) O->val += 4; return 1; }
    if ((S->W == 2 || S->W == 3 || S->W == 5) && g < 2 * c4) { O->val = g - c4; O->W = S->W == 2 ? 1 : S->W == 3 ? 4 : 6; if (PLANT == 2) O->val ^= 1; return 3; }
    return 0;
}
static ull rng = 88172645463325252ULL;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static int ri(int a, int b) { return a + (int)(rnd() % (ull)(b - a + 1)); }
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: agHE_call SEED NINST MAXM JUMPBIN [MODE]\n"); return 1; }
    rng ^= (ull)atoll(argv[1]) * 0x9E3779B97F4A7C15ULL; for (int i = 0; i < 10; i++) rnd();
    int N = atoi(argv[2]), MAXM = atoi(argv[3]); const char *bin = argv[4]; int mode = argc > 5 ? atoi(argv[5]) : 0;
    mktable(); PLANT = getenv("PLANT") ? atoi(getenv("PLANT")) : 0;   /* planted errors in the own rules (negative test) */
    static char c0[1 << 16], c1[1 << 16], c2[1 << 16], out[1 << 20];
    long long cnt[8][4] = { { 0 } };  /* [kind][0 ok eng, 1 bad eng, 2 ok mine, 3 bad mine] */
    long long bsub[4][2] = { { 0 } }; long long stops = 0, tmfail = 0, unenc = 0, done = 0, tries = 0, minedis = 0;
    static const char *KN[8] = { "birth", "clean", "EXT", "absorb", "", "", "", "" };
    while (done < N && tries < 1000LL * N) {
        tries++;
        state S; memset(&S, 0, sizeof S);
        int H = ri(0, 3); S.np = 0;
        for (int h = 0; h < H; h++) {
            int nd3 = ri(0, 3); if (ri(0, 1)) nd3 = 0;
            for (int q = 0; q < nd3; q++) { dg d = { 3, 0, ri(0, 3) }; S.pre[S.np++] = d; }
            static const int P[] = { 4, 4, 7, 7, 10, 13, 16, 19 }; dg d = { 1, P[ri(0, 7)], ri(0, 1) }; S.pre[S.np++] = d;
        }
        S.nu = ri(1, 6); S.W = ri(0, 6);
        for (int i = 0; i < S.nu; i++) S.val |= (ull)ri(0, 3) << (2 * i);
        if (S.W == 0 && (S.val >> (2 * (S.nu - 1))) >= 2) continue;   /* engine invariant: val < 2*4^(nu-1) under a blank W */
        long long kp = 0; for (int i = 0; i < S.np; i++) kp += S.pre[i].t == 3 ? 2 : 2 - (S.pre[i].p - 1) / 3;
        int m;
        if (mode == 1) { int et = ri(2 * S.nu - 3, 2 * S.nu + 2); if (et < 0) et = 0; m = (int)(et + 1 + kp); }
        else m = ri(1, MAXM);
        if (m < 1 || m > MAXM) continue;
        S.n = 3 * m + 1;
        long long e; if (!walk(&S, &e)) continue;
        if (!encode(&S, c0)) { unenc++; continue; }
        state E, Mn; char why[256];
        int ok = engine(bin, &S, &E, why);
        int kind = mine(&S, &Mn);
        if (!ok) { stops++; continue; }
        int r = tmrun(c0, 400000000LL, out, sizeof out);
        if (r) { tmfail++; if (r == -1) printf("HALT on %s\n", c0); continue; }
        if (!encode(&E, c1)) { unenc++; continue; }
        int k = kind > 0 ? kind : 0;
        int good = !strcmp(c1, out);
        cnt[k][good ? 0 : 1]++; if (k == 0 && subt >= 0) bsub[subt][good ? 0 : 1]++;
        if (!good) { char vl[4096]; vline(&S, vl, 99); printf("BAD-ENGINE kind=%s start: %s\n  TM : %s\n  ENG: %s\n", KN[k], vl, out, c1); }
        if (kind > 0) {
            encode(&Mn, c2); int g2 = !strcmp(c2, out); cnt[k][g2 ? 2 : 3]++;
            if (!g2) { char vl[4096]; vline(&S, vl, 99); printf("BAD-MINE kind=%s start: %s\n  TM : %s\n  MINE: %s\n", KN[k], vl, out, c2); }
            if (strcmp(c1, c2)) minedis++;
        }
        done++;
    }
    for (int k = 0; k < 4; k++) printf("kind %-6s engine ok %lld bad %lld | own rules ok %lld bad %lld\n", KN[k], cnt[k][0], cnt[k][1], cnt[k][2], cnt[k][3]);
    { static const char *BN[4] = { "CUT", "D1-S0-level0", "D1-S0-up(Omega)", "D1-S-up(Omega)" };
      for (int q = 0; q < 4; q++) printf("  birth %-16s ok %lld bad %lld\n", BN[q], bsub[q][0], bsub[q][1]); }
    printf("done %lld tries %lld engine-STOP %lld tm-fail %lld unencodable %lld engine!=own %lld\n", done, tries, stops, tmfail, unenc, minedis);
    return 0;
}
