/* agDQ_y.c (agent DQ, 2026-12-31): the Y side of the F15 frame law (AGDQ).
 * The macro engine (I, II1, II0 on run-length stacks; RA/RB by the cell-level TM fallback) is agDJ_mac.c / agDI_mac.c, unchanged.
 * Usage:
 *   agDQ_y ret START MAXSTEPS           : every left-end return "RET t n X" (X = run lengths after 0 1^n 0; aK = 1-run, .K = 0-run)
 *   agDQ_y fr  START MAXSTEPS K          : every frame event (I event whose L top is a 0-run >= 3, or blank L):
 *                                         histogram of (n class, first K runs of Y), printed as "FR count n Y"
 *   agDQ_y frl START MAXSTEPS K EVERY    : print one frame event in EVERY as "FE t z n depth | Y(first K runs)"
 *   agDQ_y cat START MAXSTEPS K          : catalog: for every distinct (n, first K runs of Y) at a frame event, run Eval(n, Y) standalone
 *                                         (blank L, R = 0 1^n 0 Y truncated to K runs, blank after) once, and print at the end
 *                                         "CAT count n Y -> n' Y' depth=d rare=r ovr=o" (d = Y runs touched; ovr = Eval reached the truncation)
 *   agDQ_y tr  START MAXSTEPS [PR]       : frame transitions: every frame (opened at a frame event, closed at the next event of the same
 *                                         frame position, or when it is consumed), printed as a histogram
 *                                         "TR count kind n Y_touched -> n' Y'_touched" (kind: law / bad / cons / rare = an RA/RB inside)
 *   agDQ_y ih  START MAXSTEPS            : I events histogram "IH count Ltop k next" (Ltop: z1/z2/z3+ = top 0-run of that length,
 *                                         oR = top 1-run of residue R; k exact if <= 30; next = what R starts with after the I: 1, 01, 00)
 *   agDQ_y rare START MAXSTEPS           : every RA / RB event: "RARE t type Lcells Rcells | L top 8 runs | R first 8 runs"
 *                                         (Rcells = cells of R up to its last 1, i.e. the distance to the right end)
 *   agDQ_y ev  N K1 K2 ...               : Eval from blank L with R = 0 1^N 0 then the 0/1 word given as alternating run lengths
 *                                         starting with a 1-run (K1 ones, K2 zeros, ...), blank after; prints every A0 event (PRINT)  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
#define INF ((ll)1 << 60)
#define MAXR (1 << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static const char *M15 = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int Lb[MAXR], Rb[MAXR]; static ll Ll[MAXR], Rl[MAXR]; static int Ln, Rn;
static void pushL(int b, ll n) { if (n <= 0) return; if (Ln == 0 && b == 0) return; if (Ln && Lb[Ln - 1] == b) Ll[Ln - 1] += n; else { Lb[Ln] = b; Ll[Ln] = n; Ln++; } }
static void pushR(int b, ll n) { if (n <= 0) return; if (Rn == 0 && b == 0) return; if (Rn && Rb[Rn - 1] == b) Rl[Rn - 1] += n; else { Rb[Rn] = b; Rl[Rn] = n; Rn++; } }
static void decL(ll n) { if (Ln == 0) return; Ll[Ln - 1] -= n; if (Ll[Ln - 1] == 0) Ln--; }
static void decR(ll n) { if (Rn == 0) return; Rl[Rn - 1] -= n; if (Rl[Rn - 1] == 0) Rn--; }
static int bitL(int d) { return d < Ln ? Lb[Ln - 1 - d] : 0; }
static ll lenL(int d) { return d < Ln ? Ll[Ln - 1 - d] : INF; }
static int bitR(int d) { return d < Rn ? Rb[Rn - 1 - d] : 0; }
static ll lenR(int d) { return d < Rn ? Rl[Rn - 1 - d] : INF; }
static uint8_t *cb; static ll CB;
static unsigned long long nG1, nG2, nrare;
static int fallback(ll *tstep, int q0) {
    ll nl = 0, nr = 0; for (int i = 0; i < Ln; i++) nl += Ll[i]; for (int i = 0; i < Rn; i++) nr += Rl[i];
    ll pad = 4096; ll need = nl + nr + 2 + 2 * pad; if (need > CB) { CB = need * 2; cb = realloc(cb, CB); }
    memset(cb, 0, need); ll x = pad; for (int i = 0; i < Ln; i++) { memset(cb + x, Lb[i], Ll[i]); x += Ll[i]; }
    ll h = x; x += 2; for (int i = Rn - 1; i >= 0; i--) { memset(cb + x, Rb[i], Rl[i]); x += Rl[i]; }
    int q = q0; ll s = 0;
    for (;;) {
        int r = cb[h];
        if (s > 0 && q == 0 && r == 0) break;
        if (nx[q][r] < 0) { printf("HALT at t=%lld\n", *tstep + s); return 1; }
        if (q == 5 && r == 0 && cb[h - 1] == 0) { ll L = 0; while (cb[h - 2 - L]) L++; if (L % 3 == 2) { nG1++; printf("G1 t=%lld L=%lld\n", *tstep + s, L); } }
        if (q == 0 && r == 1) { ll L0 = 0; while (cb[h - 1 - L0]) L0++; if (L0 == 2 && cb[h - 3] == 0) { ll L = 0; while (cb[h - 4 - L]) L++; if (L % 3 == 2) { nG2++; printf("G2 t=%lld L=%lld\n", *tstep + s, L); } } }
        cb[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; s++;
        if (h < 8 || h >= need - 8) { printf("FALLBACK OVF\n"); exit(2); }
    }
    if (cb[h + 1] != 0) { printf("FACT1 FAIL\n"); exit(2); }
    *tstep += s;
    Ln = 0; for (ll i = 0; i < h; i++) pushL(cb[i], 1);
    Rn = 0; ll e = need - 1; while (e > h + 1 && !cb[e]) e--; for (ll i = e; i >= h + 2; i--) pushR(cb[i], 1);
    return 0;
}
static int ystr(char *o, int skip, int K) { int p = 0; o[0] = 0; if (skip == 3 && Rn >= 3 && Rl[Rn - 3] > 1) p += snprintf(o + p, 500 - p, " .%lld", Rl[Rn - 3] - 1); for (int d = skip; d < Rn && d < skip + K && p < 480; d++) p += snprintf(o + p, 500 - p, " %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); if (skip + K < Rn) p += snprintf(o + p, 500 - p, " ~"); else p += snprintf(o + p, 500 - p, " $"); return p; }
static void lstr(void) { for (int d = 0; d < Ln; d++) printf("%c%lld ", Lb[d] ? 'a' : '.', Ll[d]); }
static int sLb[MAXR], sRb[MAXR]; static ll sLl[MAXR], sRl[MAXR]; static int sLn, sRn;
static void save(void) { memcpy(sLb, Lb, sizeof(int) * Ln); memcpy(sLl, Ll, sizeof(ll) * Ln); memcpy(sRb, Rb, sizeof(int) * Rn); memcpy(sRl, Rl, sizeof(ll) * Rn); sLn = Ln; sRn = Rn; }
static void restore(void) { memcpy(Lb, sLb, sizeof(int) * sLn); memcpy(Ll, sLl, sizeof(ll) * sLn); memcpy(Rb, sRb, sizeof(int) * sRn); memcpy(Rl, sRl, sizeof(ll) * sRn); Ln = sLn; Rn = sRn; }
static ll sfb; /* standalone Eval: R top holds 0 1^n 0 Y; Y = the top K runs below it. returns result string */
static int evalK(ll n, int K, char *out) {
    /* build R: keep only K runs of Y */
    int base = Rn - 3; int lo = base - K; if (lo < 0) lo = 0; int m = 0;
    static int tb[4096]; static ll tl[4096]; for (int i = lo; i < Rn; i++) { tb[m] = Rb[i]; tl[m] = Rl[i]; m++; }
    Ln = 0; Rn = 0; for (int i = 0; i < m; i++) { if (Rn == 0 && tb[i] == 0) continue; Rb[Rn] = tb[i]; Rl[Rn] = tl[i]; Rn++; }
    int yruns = Rn - 3; int minRn = Rn; int rare = 0, ovr = 0; ll t = 0; ll steps = 0;
    for (;;) {
        if (Rn < minRn) minRn = Rn;
        if (t > 0 && Ln == 0) break;
        if (lo > 0 && Rn <= 1) { ovr = 1; break; }          /* reached the truncated run */
        if (++steps > 100000000) { ovr = 2; break; }
        if (bitR(0) == 0) {
            if (lenR(0) == 1 && bitR(1) == 1) { ll k = lenR(1); decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); t += k + 4; continue; }
            rare++; if (fallback(&sfb, 0)) { ovr = 3; break; } t++; continue;
        }
        ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
        if (z == 1) { if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); t += j + 8; continue; }
        if (z >= 3) { if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); t += j + 7; continue; }
        rare++; if (fallback(&sfb, 0)) { ovr = 3; break; } t++;
    }
    int depth = yruns - minRn + 1; if (depth > yruns) depth = yruns;
    int p = 0;
    if (!ovr && bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1) { p += snprintf(out + p, 2000 - p, "-> n'=%lld Y'", lenR(1)); int keep = Rn - 3 - (yruns - depth); for (int d = 3; d < 3 + keep + 2 && d < Rn && p < 1900; d++) p += snprintf(out + p, 2000 - p, " %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); }
    else p += snprintf(out + p, 2000 - p, "-> (no clean return)");
    p += snprintf(out + p, 2000 - p, "  depth=%d rare=%d ovr=%d", depth, rare, ovr);
    return ovr;
}
/* frame transition tracking (mode tr) */
#define FD 4096
#define FY 64
typedef struct { int i; ll z, n; int rn0, minrn; ll rare0; int ny; char yb[FY]; ll yl[FY]; } Fr;
static Fr fs[FD]; static int fsn; static ll rarecnt; static int trpr;
static int hadd(const char *s);
static void tr_close(int kind_cons) {
    Fr *f = &fs[fsn - 1]; char b[4000]; int p = 0;
    int cut = f->minrn - 1; if (cut < 0) cut = 0;  /* runs with index < cut are untouched */
    int rare = f->rare0 != rarecnt;
    int ok = 0; ll n2 = -1;
    if (bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1) { n2 = lenR(1); }
    if (!kind_cons) { ll dz = f->i < 0 ? 3 : f->z - lenL(0); ok = (dz == 3) && ((f->n == 2 && n2 == 4) || (f->n != 2 && n2 == f->n + 3)); }
    else ok = (n2 == ((f->n == 2) ? 4 : f->n + 3));
    p += snprintf(b + p, 4000 - p, "%s n=%lld z=%s |", rare ? "rare" : (ok ? (kind_cons ? "cons" : "law") : "BAD"), f->n, kind_cons ? "c" : "s");
    int ntouch = f->rn0 - cut + (f->ny && f->yb[0] == 0 ? 1 : 0); if (ntouch > FY) p += snprintf(b + p, 4000 - p, " LONG%d", ntouch);
    else for (int d = 0; d < ntouch; d++) p += snprintf(b + p, 4000 - p, " %c%lld", f->yb[d] ? 'a' : '.', f->yl[d]);
    p += snprintf(b + p, 4000 - p, " -> n'=%lld |", n2);
    int top = Rn - 1 - 3; int cnt = top - cut + 1; if (n2 > 0 && Rn >= 3 && Rl[Rn - 3] > 1) p += snprintf(b + p, 4000 - p, " .%lld", Rl[Rn - 3] - 1);
    if (cnt > FY) p += snprintf(b + p, 4000 - p, " LONG%d", cnt);
    else for (int x = top; x >= cut; x--) p += snprintf(b + p, 4000 - p, " %c%lld", Rb[x] ? 'a' : '.', Rl[x]);
    if (trpr) printf("T %s\n", b); else hadd(b);
    int m = f->minrn; fsn--; if (fsn > 0 && m < fs[fsn - 1].minrn) fs[fsn - 1].minrn = m;
}
static void tr_event(void) { /* called at every A0 event before it is processed */
    if (fsn > 0 && Rn < fs[fsn - 1].minrn) fs[fsn - 1].minrn = Rn;
    /* frames whose position vanished: consumed */
    while (fsn > 0) { Fr *f = &fs[fsn - 1];
        if (f->i > Ln - 1 || (f->i >= 0 && f->i == Ln - 1 && Lb[f->i] == 1) || (f->i >= 0 && f->i < Ln - 1 && Lb[f->i] == 1)) { tr_close(1); continue; }
        if (f->i == -1 && Ln == 0) break;
        break; }
    int isfe = bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1 && (Ln == 0 || (Lb[Ln - 1] == 0 && Ll[Ln - 1] >= 3));
    if (!isfe) return;
    int i = Ln - 1;
    if (fsn > 0 && fs[fsn - 1].i == i) { if (fs[fsn - 1].z != lenL(0)) tr_close(0); else return; }
    if (fsn >= FD) return;
    Fr *f = &fs[fsn++]; f->i = i; f->z = Ln ? Ll[Ln - 1] : -1; f->n = lenR(1); f->rn0 = Rn - 3; f->minrn = Rn - 3; f->rare0 = rarecnt;
    f->ny = 0; if (Rn >= 3 && Rl[Rn - 3] > 1) { f->yb[0] = 0; f->yl[0] = Rl[Rn - 3] - 1; f->ny = 1; }  /* Y starts with 0: the terminator 0 of 1^n is merged with it */
    for (int x = Rn - 4; x >= 0 && f->ny < FY; x--) { f->yb[f->ny] = Rb[x]; f->yl[f->ny] = Rl[x]; f->ny++; }
}
static void rareprint(ll t, const char *ty) { ll lc = 0, rc = 0; for (int i = 0; i < Ln; i++) lc += Ll[i]; for (int i = 0; i < Rn; i++) rc += Rl[i];
    printf("RARE t=%lld %s Lcells=%lld Rcells=%lld | L top:", t, ty, lc, rc); for (int d = (Ln > 10 ? Ln - 10 : 0); d < Ln; d++) printf(" %c%lld", Lb[d] ? 'a' : '.', Ll[d]);
    printf(" | R:"); for (int d = 0; d < Rn && d < 10; d++) printf(" %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); printf(Rn > 10 ? " ~\n" : " $\n"); }
/* histogram */
#define HS (1 << 22)
static char *hk[HS]; static unsigned long long hc[HS]; static int hn; static char *hv[HS];
static unsigned long hh(const char *s) { unsigned long h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h; }
static int hadd(const char *s);
static int hadd(const char *s) { unsigned long h = hh(s) & (HS - 1); while (hk[h] && strcmp(hk[h], s)) h = (h + 1) & (HS - 1); int isnew = 0; if (!hk[h]) { if (hn > HS / 2) return -1; hk[h] = strdup(s); hn++; isnew = 1; } hc[h]++; return isnew ? (int)h : -1; }
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    const char *mode = argv[1]; ll t = 0; ll maxs; int K = 8; ll every = 1; int ev = !strcmp(mode, "ev");
    Ln = Rn = 0;
    if (ev) { int N = atoi(argv[2]); int nw = argc - 3; /* build R top-first: 0 1^N 0 w1 w2 ... */
        for (int i = argc - 1; i >= 3; i--) pushR(((i - 3) % 2 == 0) ? 1 : 0, atoll(argv[i]));
        pushR(0, 1); pushR(1, N); pushR(0, 1); maxs = 1LL << 40; (void)nw; }
    else { int q0 = argv[2][0] - 'A'; maxs = atoll(argv[3]); if (argc > 4) K = atoi(argv[4]); if (argc > 5) every = atoll(argv[5]); if (fallback(&t, q0)) return 1; }
    int docat = !strcmp(mode, "cat"); int dofr = !strcmp(mode, "fr") || docat, dofrl = !strcmp(mode, "frl"), doret = !strcmp(mode, "ret"); ll nfe = 0;
    char buf[600]; int dotr = !strcmp(mode, "tr"); int doih = !strcmp(mode, "ih"); int dorare = !strcmp(mode, "rare"); if (dotr && argc > 4) trpr = atoi(argv[4]);
    while (t < maxs) {
        if (dotr) tr_event();
        if (ev) { printf("EV t=%lld L: ", t); lstr(); printf("| R:"); ystr(buf, 0, 30); printf("%s\n", buf); if (Ln == 0 && t > 0) break; }
        if (doret && Ln == 0 && bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1) { ystr(buf, 3, 400); printf("RET %lld n=%lld X%s\n", t, lenR(1), buf); }
        if (bitR(0) == 0) {
            if (lenR(0) == 1 && bitR(1) == 1) { ll k = lenR(1);
                if (dorare && Ln > 0 && Lb[Ln - 1] == 0 && Ll[Ln - 1] <= 2 && (Ll[Ln - 1] == 2 || (k >= 3 && k % 3 != 1) || (k % 3 == 1 && k >= 4 && lenR(2) > 1))) {
                    printf("BADREAD t=%lld z=%lld k=%lld next=%s\n", t, Ll[Ln - 1], k, lenR(2) > 1 ? (lenR(2) > 2 ? "00" : "01") : "1"); }
                if (doih) { char lt[16]; if (Ln == 0) strcpy(lt, "z3+"); else if (Lb[Ln - 1] == 0) strcpy(lt, Ll[Ln - 1] >= 3 ? "z3+" : (Ll[Ln - 1] == 1 ? "z1" : "z2")); else snprintf(lt, 16, "o%lld", Ll[Ln - 1] % 3);
                    const char *nxs = lenR(2) > 1 ? (lenR(2) >= INF ? "00" : (lenR(2) > 2 ? "00" : "01")) : "1";
                    char kb[16]; if (k <= 30) snprintf(kb, 16, "%lld", k); else snprintf(kb, 16, "big%lld", k % 3);
                    snprintf(buf, 600, "%s k=%s next=%s", lt, kb, nxs); hadd(buf); }
                if ((dofr || dofrl) && (Ln == 0 || (bitL(0) == 0 && lenL(0) >= 3))) {
                    nfe++;
                    if (dofr) { int p = snprintf(buf, 600, "n=%lld |", (k > 40 && !docat) ? 99 : k); ystr(buf + p, 3, K); int h = hadd(buf);
                        if (docat && h >= 0) { static char ob[2000]; save(); evalK(k, K, ob); restore(); hv[h] = strdup(ob); } }
                    else if (nfe % every == 0) { int dep = 0; for (int i = 0; i < Ln; i++) if (Lb[i] == 0 && Ll[i] >= 3) dep++; ystr(buf, 3, K);
                        printf("FE t=%lld z=%lld n=%lld dep=%d |%s\n", t, Ln ? lenL(0) : -1, k, dep, buf); }
                }
                decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); t += k + 4; continue; }
            nrare++; rarecnt++; if (dorare) rareprint(t, "RA"); if (fallback(&t, 0)) return 1; continue;
        }
        ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
        if (z == 1) { if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); t += j + 8; continue; }
        if (z >= 3) { if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); t += j + 7; continue; }
        nrare++; rarecnt++; if (dorare) rareprint(t, "RB"); if (fallback(&t, 0)) return 1;
    }
    if (doih) { for (int i = 0; i < HS; i++) if (hk[i]) printf("IH %llu %s\n", hc[i], hk[i]); }
    if (dotr) { for (int i = 0; i < HS; i++) if (hk[i]) printf("TR %llu %s\n", hc[i], hk[i]); }
    if (dofr) { for (int i = 0; i < HS; i++) if (hk[i]) printf("%s %llu %s %s\n", docat ? "CAT" : "FR", hc[i], hk[i], hv[i] ? hv[i] : ""); }
    printf("END t=%lld rare=%llu G1 %llu G2 %llu frame events %lld distinct %d\n", t, nrare, nG1, nG2, nfe, hn);
    return 0;
}
