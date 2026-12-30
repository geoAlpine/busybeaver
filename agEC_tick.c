/* agEC_tick.c (agent EC, 2026-12-31): agDU_ra.c engine unchanged + absolute head position + per-cell count of II events
 * (an A-tick on a word Z = the II event that consumes Z's first cell). Prints CNT lines (absolute pos:count, cells >= R start)
 * after every RET/RA/RB/RAOUT/RBOUT dump.  usage agEC_tick START MAXSTEPS AFTER TMIN
 * --- original header: agDU_ra.c (agent DU, 2026-12-31): macro engine of agDQ_y.c (unchanged) with a new main: usage  agDU_ra START MAXSTEPS AFTER TMIN.
 * Prints the full tape (run lengths) at every root return (RET), RA, RB and the next A0 event after them (RAOUT/RBOUT),
 * plus AFTER further A0 events (EV), for t >= TMIN. */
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
static ll P; /* absolute position of the marker cell h */
#define OFF (1<<20)
static ll cnt[2*OFF];
static ll rightend(void){ ll nr=0; for(int i=0;i<Rn;i++) nr+=Rl[i]; return P+2+nr; }
static void pcnt(void){ printf("CNT P=%lld end=%lld:",P+2,rightend()); for(ll a=P+2;a<rightend();a++) if(cnt[a+OFF]) printf(" %lld:%lld",a,cnt[a+OFF]); printf("\n"); }
static int fallback(ll *tstep, int q0) {
    ll nl = 0, nr = 0; for (int i = 0; i < Ln; i++) nl += Ll[i]; for (int i = 0; i < Rn; i++) nr += Rl[i];
    ll pad = 4096; ll need = nl + nr + 2 + 2 * pad; if (need > CB) { CB = need * 2; cb = realloc(cb, CB); }
    memset(cb, 0, need); ll x = pad; for (int i = 0; i < Ln; i++) { memset(cb + x, Lb[i], Ll[i]); x += Ll[i]; }
    ll h = x; ll h0 = h; x += 2; for (int i = Rn - 1; i >= 0; i--) { memset(cb + x, Rb[i], Rl[i]); x += Rl[i]; }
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
    *tstep += s; P += h - h0;
    Ln = 0; for (ll i = 0; i < h; i++) pushL(cb[i], 1);
    Rn = 0; ll e = need - 1; while (e > h + 1 && !cb[e]) e--; for (ll i = e; i >= h + 2; i--) pushR(cb[i], 1);
    return 0;
}

static void dump(const char *tag, ll t) { printf("%s t=%lld L:", tag, t); for (int d = 0; d < Ln; d++) printf(" %c%lld", Lb[d] ? 'a' : '.', Ll[d]);
  printf(" | R:"); for (int d = 0; d < Rn; d++) printf(" %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); printf(" $\n"); pcnt(); }
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    ll t = 0; int q0 = argv[1][0] - 'A'; ll maxs = atoll(argv[2]); ll after = argc > 3 ? atoll(argv[3]) : 0; ll tmin = argc > 4 ? atoll(argv[4]) : 0;
    Ln = Rn = 0; if (fallback(&t, q0)) return 1; ll left = 0;
    while (t < maxs) {
        if (left > 0 && t >= tmin) { dump("EV", t); left--; }
        if (Ln == 0 && t >= tmin) dump("RET", t);
        if (bitR(0) == 0) {
            if (lenR(0) == 1 && bitR(1) == 1) { ll k = lenR(1); decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); t += k + 4; P += k + 2; continue; }
            if (t >= tmin) dump("RA", t); nrare++; if (fallback(&t, 0)) return 1; if (t >= tmin) dump("RAOUT", t); left = after; continue;
        }
        ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
        if (z == 1) { cnt[P+2+OFF]++; P -= j + 2; if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); t += j + 8; continue; }
        if (z >= 3) { cnt[P+2+OFF]++; P -= j + 3; if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); t += j + 7; continue; }
        if (t >= tmin) dump("RB", t); nrare++; if (fallback(&t, 0)) return 1; if (t >= tmin) dump("RBOUT", t); left = after;
    }
    printf("END t=%lld rare=%llu G1 %llu G2 %llu\n", t, nrare, nG1, nG2);
    return 0;
}
