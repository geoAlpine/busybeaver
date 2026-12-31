/* agEH_fast.c (agent EH, 2026-12-31) = agEE_fast.c unchanged except: after every RB with exit=S the absolute position
 * of the frame owner's base top cell is recorded, and the II1 event that eats that cell (the owner's early return,
 * AGDY DY-1 / AGEA EA-1) prints an OWNRET line with the tick count at V's first cell (and its two neighbours) since the
 * D'1 and since that RB.  This measures the DY-1 term C3 of AGEG EG-2 exactly (AGEE's N_act stops at the last RB).
 * Original header of agEE_fast.c follows.
 * agEE_fast.c (agent EE, 2026-12-31): accelerated F15 simulator = the macro engine of agDU_ra.c (I, II1, II0H on
 * run-length stacks; RA/RB and anything else by the cell-level TM fallback, which also detects G1/G2/HALT), plus
 * CALL SKIPPING at I events:
 *   at  L = G 0^z 1^b | 0 1^n 0 Y   with n = 2, or n = 3m+1 >= 4 and Y starting with 1,
 *   if the A-odometer (AGDU DU-2, digits D3.0-3 and D_p.0/1) applied to the word (1Y for n = 2, Y otherwise) with
 *   N = 1 (n = 2) or N = 2^(m-1) ticks never passes a tick or a D3 borrow into the first cell that does not parse as
 *   a normal digit (the "wall": end segment, Delta/Omega digits, blank, anything else),
 *   then the call is replaced by its return event (DW-G / DU-1):  L = G 0^z 1^(b+n+1) (n = 2: b+2),  R = 1 T_n(Y).
 *   The odometer is a carry propagation with big integers, stopped as soon as the carry is 0, so a call of 2^k
 *   ticks costs O(k + digits touched).  Everything else is executed exactly as agDU_ra does it.
 * Absolute head position P is kept (as in agEC_tick.c).  Tick counter: every A-tick on the word whose first cell is
 * at absolute x (an I(2) event, or a skipped call's odometer input to the digit starting at x) adds to cnt[x].
 *
 * usage: agEE_fast START SKIP NMAX MODE [TMAX]
 *   START A|B; SKIP 0|1; stop at root return number NMAX+1 (or t >= TMAX in SKIP=0 mode);
 *   MODE 0: full dumps exactly like agDU_ra (without t) for validation: RET/RA/RAOUT/RB/RBOUT lines
 *   MODE 1: compact: RET n digits..., RA/RB classification lines, CNT data around D'1 events
 *   MODE 2: like 0 but each RET line also prints cnt at the digit starts of the parsed root word (for SKIP 0/1 compare)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
typedef unsigned long long ull;
#define INF ((ll)1 << 60)
#define MAXR (1 << 22)
#define MAXD 4096
static int wr[6][2], mv[6][2], nx[6][2];
static const char *M15 = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int *Lb, *Rb; static ll *Ll, *Rl; static int Ln, Rn;
static void pushL(int b, ll n) { if (n <= 0) return; if (Ln == 0 && b == 0) return; if (Ln && Lb[Ln - 1] == b) Ll[Ln - 1] += n; else { Lb[Ln] = b; Ll[Ln] = n; Ln++; } }
static void pushR(int b, ll n) { if (n <= 0) return; if (Rn == 0 && b == 0) return; if (Rn && Rb[Rn - 1] == b) Rl[Rn - 1] += n; else { Rb[Rn] = b; Rl[Rn] = n; Rn++; } }
static void decL(ll n) { if (Ln == 0) return; Ll[Ln - 1] -= n; if (Ll[Ln - 1] == 0) Ln--; }
static void decR(ll n) { if (Rn == 0) return; Rl[Rn - 1] -= n; if (Rl[Rn - 1] == 0) Rn--; }
static int bitL(int d) { return d < Ln ? Lb[Ln - 1 - d] : 0; }
static ll lenL(int d) { return d < Ln ? Ll[Ln - 1 - d] : INF; }
static int bitR(int d) { return d < Rn ? Rb[Rn - 1 - d] : 0; }
static ll lenR(int d) { return d < Rn ? Rl[Rn - 1 - d] : INF; }
static uint8_t *cb; static ll CB;
static unsigned long long nG1, nG2, nrare, nhalt;
static ll P;                      /* absolute position of the marker cell */
#define OFF (1 << 21)
static ull *cnt;                  /* cnt[x+OFF]: A-ticks to the word starting at x (saturating) */
static void cadd(ll x, ull v) { ll i = x + OFF; if (i < 0 || i >= 2 * OFF) { printf("CNT OVF\n"); exit(3); } cnt[i] += v; }   /* mod 2^64: window differences are exact */
/* fallback faces (for classification of chains) */
static ll lastface[64]; static int nface;
static int fallback(ll *tstep, int q0) {
    ll nl = 0, nr = 0; for (int i = 0; i < Ln; i++) nl += Ll[i]; for (int i = 0; i < Rn; i++) nr += Rl[i];
    ll pad = 4096; ll need = nl + nr + 2 + 2 * pad; if (need > CB) { CB = need * 2; cb = realloc(cb, CB); }
    memset(cb, 0, need); ll x = pad; for (int i = 0; i < Ln; i++) { memset(cb + x, Lb[i], Ll[i]); x += Ll[i]; }
    ll h = x; ll h0 = h; x += 2; for (int i = Rn - 1; i >= 0; i--) { memset(cb + x, Rb[i], Rl[i]); x += Rl[i]; }
    int q = q0; ll s = 0; nface = 0;
    for (;;) {
        int r = cb[h];
        if (s > 0 && q == 0 && r == 0) break;
        if (nx[q][r] < 0) { printf("HALT at s=%lld\n", s); nhalt++; return 1; }
        if (q == 5 && r == 0 && cb[h - 1] == 0) { ll L = 0; while (cb[h - 2 - L]) L++; if (nface < 64) lastface[nface++] = L; if (L % 3 == 2) { nG1++; printf("G1 L=%lld\n", L); } }
        if (q == 0 && r == 1) { ll L0 = 0; while (cb[h - 1 - L0]) L0++; if (L0 == 2 && cb[h - 3] == 0) { ll L = 0; while (cb[h - 4 - L]) L++; if (nface < 64) lastface[nface++] = L; if (L % 3 == 2) { nG2++; printf("G2 L=%lld\n", L); } } }
        cb[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; s++;
        if (h < 8 || h >= need - 8) { printf("FALLBACK OVF\n"); exit(2); }
    }
    if (cb[h + 1] != 0) { printf("FACT1 FAIL\n"); exit(2); }
    *tstep += s; P += h - h0;
    Ln = 0; for (ll i = 0; i < h; i++) pushL(cb[i], 1);
    Rn = 0; ll e = need - 1; while (e > h + 1 && !cb[e]) e--; for (ll i = e; i >= h + 2; i--) pushR(cb[i], 1);
    return 0;
}
static void dump(const char *tag) { printf("%s L:", tag); for (int d = 0; d < Ln; d++) printf(" %c%lld", Lb[d] ? 'a' : '.', Ll[d]);
  printf(" | R:"); for (int d = 0; d < Rn; d++) printf(" %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); printf(" $\n"); }

/* ---------------- big integers (non-negative; n = number of limbs in use, w[i] = 0 for i >= n) ---------------- */
#define NL 160
typedef struct { int n; ull w[NL]; } bn;
static void bn_zero(bn *a) { a->n = 0; }
static void bn_trim(bn *a) { while (a->n > 0 && a->w[a->n - 1] == 0) a->n--; }
static int bn_isz(const bn *a) { return a->n == 0; }
static void bn_pow2(bn *a, ll k) { if (k / 64 >= NL - 2) { printf("BN OVF pow2 %lld\n", k); exit(4); } a->n = k / 64 + 1; memset(a->w, 0, sizeof(ull) * a->n); a->w[k / 64] = 1ULL << (k % 64); }
static void bn_addsm(bn *a, ull s) { int i = 0; while (s) { if (i >= a->n) { if (i >= NL) { printf("BN OVF add\n"); exit(4); } a->w[i] = 0; a->n = i + 1; } ull o = a->w[i]; a->w[i] += s; s = a->w[i] < o; i++; } }
static void bn_shr(bn *a, int s) { for (int i = 0; i < a->n; i++) { a->w[i] >>= s; if (i + 1 < a->n) a->w[i] |= a->w[i + 1] << (64 - s); } bn_trim(a); }
static int bn_bits(const bn *a) { return a->n ? (a->n - 1) * 64 + 64 - __builtin_clzll(a->w[a->n - 1]) : 0; }
static void bn_shl(bn *a, ll s) {
    if (s <= 0 || a->n == 0) return;
    if (bn_bits(a) + s > (NL - 2) * 64) { printf("BN OVF shl\n"); exit(4); }
    ll q = s / 64; int r = s % 64; int nn = a->n + q + 1;
    for (int i = nn - 1; i >= 0; i--) { ull v = 0; ll src = i - q; if (src >= 0 && src < a->n) v = a->w[src] << r; if (r && src - 1 >= 0 && src - 1 < a->n) v |= a->w[src - 1] >> (64 - r); a->w[i] = v; }
    a->n = nn; bn_trim(a);
}
static ull bn_low(const bn *a) { return a->n ? a->w[0] : 0; }
static int bn_ge_sm(const bn *a, ull s) { if (a->n > 1) return 1; return bn_low(a) >= s; }
static ull bn_sat(const bn *a) { if (a->n > 1) return 1ULL << 62; ull v = bn_low(a); return v > (1ULL << 62) ? (1ULL << 62) : v; }
static int maxbits;

/* ---------------- digit parser on R runs ---------------- */
typedef struct { int typ; ll p; int s; } digit;   /* typ 3: D3 state s; typ 1: D_p state s */
typedef struct { int d; ll used; } cur;
static ll remR(cur *c) { ll L = lenR(c->d); return L >= INF ? INF : L - c->used; }
static void norm(cur *c) { while (c->d < Rn && c->used >= lenR(c->d)) { c->d++; c->used = 0; } }
/* parse one normal digit; returns 1 on success. *virt: in = first cell borrowed (virtual 1), out = this digit borrows */
static int pdig(cur *c, int *virt, digit *g) {
    norm(c);
    ll a = *virt;
    if (c->d < Rn && bitR(c->d) == 1) { a += remR(c); c->d++; c->used = 0; }
    if (a == 0) return 0;
    if (c->d >= Rn) {             /* blank after the 1-run */
        if (a >= 2) { if (a == 3) { g->typ = 3; g->s = 0; *virt = 0; } else if (a == 4) { g->typ = 3; g->s = 2; *virt = 1; } else if (a % 3 == 0 && a >= 6) { g->typ = 1; g->p = a - 2; g->s = 1; *virt = 0; } else return 0; return 1; }
        return 0;
    }
    ll z = remR(c);
    if (a >= 2) {
        if (a == 3) { g->typ = 3; g->s = 0; *virt = 0; }
        else if (a == 4) { g->typ = 3; g->s = 2; *virt = 1; }
        else if (a % 3 == 0 && a >= 6) { g->typ = 1; g->p = a - 2; g->s = 1; *virt = 0; }
        else return 0;
        c->used++; return 1;
    }
    if (z != 1) return 0;
    c->d++; c->used = 0;
    if (c->d >= Rn || bitR(c->d) != 1) return 0;
    ll a2 = remR(c); c->d++; c->used = 0;
    if (a2 == 1) { g->typ = 3; g->s = 1; *virt = 0; }
    else if (a2 == 2) { g->typ = 3; g->s = 3; *virt = 1; }
    else if (a2 >= 4 && a2 % 3 == 1) { g->typ = 1; g->p = a2; g->s = 0; *virt = 0; }
    else return 0;
    if (c->d < Rn) c->used++;     /* one 0 of the following 0-run (or blank) */
    return 1;
}
static ll dlen(const digit *g) { return g->typ == 3 ? 4 : g->p + 3; }
/* encoding as runs appended left to right */
static int eb[4 * MAXD + 16]; static ll el[4 * MAXD + 16]; static int en;
static void eput(int b, ll n) { if (n <= 0) return; if (en && eb[en - 1] == b) el[en - 1] += n; else { eb[en] = b; el[en] = n; en++; } }
static void enc(const digit *g, int virtin) {
    int cells_b[5]; ll cells_l[5]; int k = 0;
#define C(b_, l_) { cells_b[k] = b_; cells_l[k] = l_; k++; }
    if (g->typ == 3) {
        switch (g->s) { case 0: C(1, 3) C(0, 1) break; case 1: C(1, 1) C(0, 1) C(1, 1) C(0, 1) break;
                        case 2: C(1, 4) C(0, 1) break; case 3: C(1, 1) C(0, 1) C(1, 2) C(0, 1) break; }
    } else { if (g->s == 1) { C(1, g->p + 2) C(0, 1) } else { C(1, 1) C(0, 1) C(1, g->p) C(0, 1) } }
    if (virtin) cells_l[0]--;
    for (int i = 0; i < k; i++) eput(cells_b[i], cells_l[i]);
}
static digit dg[MAXD];
static unsigned long long nskip, nskipfail;
/* try to skip the call at an I event (R = 0 1^n 0 Y). returns 1 if skipped */
static int tryskip(void) {
    ll n = lenR(1);
    int virt0; bn N;
    if (n == 2) { virt0 = 1; N.n = 1; N.w[0] = 1; }
    else if (n >= 4 && n % 3 == 1) { if (lenR(2) != 1 || Rn < 4) return 0; virt0 = 0; bn_pow2(&N, (n - 4) / 3); }
    else return 0;
    cur c = { 2, 1 };
    if (lenR(2) >= INF) return 0;
    int virt = virt0; int nd = 0; ll x = P + 2 + n + 2 - virt0;   /* absolute start of digit 0 */
    static ull inc[MAXD]; static ll pos[MAXD];
    for (;;) {
        if (nd >= MAXD - 2) { nskipfail++; return 0; }
        digit g; int vin = virt;
        if (!pdig(&c, &virt, &g)) { nskipfail++; return 0; }
        pos[nd] = x; x += dlen(&g);
        inc[nd] = bn_low(&N);
        int b = bn_bits(&N); if (b > maxbits) maxbits = b;
        int needNext = 0;
        if (g.typ == 3) {
            int s = g.s; int k0 = ((1 - s) % 4 + 4) % 4 + 1;
            if (bn_ge_sm(&N, k0)) needNext = 1;                /* a 1->2 borrow happens */
            bn_addsm(&N, s); g.s = bn_low(&N) & 3; bn_shr(&N, 2);
        } else {
            int s = g.s; ll j = (g.p - 1) / 3;
            int ns = (int)((bn_low(&N) + s) & 1);
            if (s == 0) bn_addsm(&N, 1);
            bn_shr(&N, 1); bn_shl(&N, j - 1);
            g.s = ns;
        }
        (void)vin;
        dg[nd++] = g;
        if (bn_isz(&N)) {
            if (needNext) {
                int v2 = virt; digit g2; cur c2 = c;
                if (!pdig(&c2, &v2, &g2)) { nskipfail++; return 0; }
                c = c2; virt = v2; pos[nd] = x; inc[nd] = 0; dg[nd++] = g2;
            }
            break;
        }
    }
    /* commit: tick counts */
    for (int i = 0; i < nd; i++) if (inc[i]) cadd(pos[i], inc[i]);
    /* new R: pop runs 0..c.d-1 and c.used cells of run c.d */
    norm(&c);
    int dpop = c.d; ll upop = c.used;
    for (int i = 0; i < dpop && Rn > 0; i++) Rn--;
    if (Rn > 0 && upop > 0) decR(upop);
    en = 0; int v = 0;
    for (int i = 0; i < nd; i++) { int vv = v; enc(&dg[i], vv); v = (dg[i].typ == 3 && dg[i].s >= 2); }
    if (v != virt) { printf("SKIP BORROW MISMATCH\n"); exit(5); }
    for (int i = en - 1; i >= 0; i--) pushR(eb[i], el[i]);
    pushR(1, 1);
    ll addL = (n == 2) ? 2 : n + 1;
    pushL(1, addL); P += addL;
    nskip++;
    return 1;
}
/* ---------------- printing helpers ---------------- */
static void prdigits(FILE *f, int withcnt) {
    /* parse the root word at a root return: R = 0 1^n 0 X */
    cur c = { 2, 1 }; int virt = 0; ll x = P + 2 + lenR(1) + 2; int nd = 0;
    for (;;) {
        digit g; cur c0 = c; int v0 = virt;
        if (!pdig(&c, &virt, &g)) { c = c0; virt = v0; break; }
        if (g.typ == 3) fprintf(f, " 3.%d", g.s); else fprintf(f, " D%lld.%d", g.p, g.s);
        if (withcnt) fprintf(f, "@%lld:%llu", x, cnt[x + OFF]);
        x += dlen(&g); nd++;
    }
    norm(&c);
    fprintf(f, " |%s", virt ? "b" : "");
    int k = 0; for (int d = c.d; d < Rn && k < 12; d++, k++) fprintf(f, " %c%lld", bitR(d) ? 'a' : '.', lenR(d) - (d == c.d ? c.used : 0));
    if (c.d < Rn && Rn - c.d > 12) fprintf(f, " ...(%d runs)", Rn - c.d);
    fprintf(f, " $\n");
}
/* classify an RA: L = Gamma0 (1110)^r */
static ll xVcur = -(1LL<<40); static ull cnt0, cnt0m, cnt0p; static ll ownTop = -(1LL<<40); static ull rbV, rbVm, rbVp; static int ownS; static ll xroot; static ull cntroot0; static ll nrootcur;
static void prdV(void) { if (xVcur > -(1LL<<40)) printf("  dV=%llu", cnt[xVcur + OFF] - cnt0); }
static void clsRA(void) {
    int d = 0; ll r = 0;
    if (bitL(0) == 1) { printf("RA EXT top1=%lld", lenL(0)); prdV(); printf("\n"); return; }
    while (d + 1 < Ln && bitL(d) == 0 && lenL(d) == 1 && bitL(d + 1) == 1 && lenL(d + 1) == 3) { r++; d += 2; }
    /* now at d: 0-run */
    ll z = lenL(d);
    if (z == 1 && d + 1 < Ln) { ll e = lenL(d + 1); ll below = lenL(d + 2);
        printf("RA DP1 r=%lld face=%lld face%%3=%lld below0=%lld xV=%lld xroot=%llu m=%lld", r, e, e % 3, below >= INF ? -1 : below, P - 4 * r, cnt[xroot + OFF] - cntroot0, (nrootcur - 1) / 3); prdV(); printf("\n");
        xVcur = P - 4 * r; cnt0 = cnt[xVcur + OFF]; cnt0m = cnt[xVcur - 1 + OFF]; cnt0p = cnt[xVcur + 1 + OFF]; return; }
    if (z >= INF) { printf("RA CUTROOT r=%lld\n", r); return; }
    ll c = lenL(d + 1);
    printf("RA CUT r=%lld f=%lld f%%3=%lld base=%lld", r, z, z % 3, c >= INF ? -1 : c); prdV(); printf("\n");
}
static void clsRB0(void);
static void clsRB(void) { clsRB0(); prdV(); printf(" P=%lld\n", P); }
static void clsRB0(void) {
    /* L = L' 1^f1 0 0 1^j  (top 1-run j may be absent) */
    int d = 0; ll j = 0;
    if (bitL(0) == 1) { j = lenL(0); d = 1; }
    ll f1 = lenL(d + 1);
    if (f1 >= INF) { printf("RB j=%lld f1=blank", j); return; }
    if (f1 != 3) { printf("RB DW3 j=%lld face=%lld face%%3=%lld below0=%lld", j, f1, f1 % 3, lenL(d + 2) >= INF ? -1 : lenL(d + 2)); return; }
    int e = d + 2; ll sg = 0;
    while (e + 1 < Ln && lenL(e) == 1 && lenL(e + 1) == 3) { sg++; e += 2; }
    ll z = lenL(e);
    if (z >= INF) { printf("RB DY0 j=%lld sigma=%lld exit=ROOT", j, sg); return; }
    if (z >= 2) { printf("RB DY0 j=%lld sigma=%lld exit=S f=%lld base=%lld", j, sg, z, lenL(e + 1) >= INF ? -1 : lenL(e + 1));
        if (lenL(e + 1) < INF && xVcur > -(1LL<<40)) { ll sum = 0; for (int dd = 0; dd <= e; dd++) sum += lenL(dd); ownTop = P - 1 - sum; ownS = 1; rbV = cnt[xVcur + OFF]; rbVm = cnt[xVcur - 1 + OFF]; rbVp = cnt[xVcur + 1 + OFF]; }
        return; }
    ll ee = lenL(e + 1);
    printf("RB DY0 j=%lld sigma=%lld exit=C e=%lld e%%3=%lld", j, sg, ee, ee % 3);
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: agEE_fast START SKIP NMAX MODE [TMAX]\n"); return 1; }
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    Lb = malloc(sizeof(int) * MAXR); Rb = malloc(sizeof(int) * MAXR); Ll = malloc(sizeof(ll) * MAXR); Rl = malloc(sizeof(ll) * MAXR);
    cnt = calloc(2 * OFF, sizeof(ull));
    int q0 = argv[1][0] - 'A'; int skip = atoi(argv[2]); ll nmax = atoll(argv[3]); int mode = atoi(argv[4]);
    ll tmax = argc > 5 ? atoll(argv[5]) : INF;
    ll t = 0; P = 0;
    Ln = Rn = 0; if (fallback(&t, q0)) return 1;
    ull nroot = 0, nev = 0;
    for (;;) {
        nev++;
        if (!skip && t >= tmax) break;
        if (Ln == 0) {
            ll n = (bitR(0) == 0 && lenR(0) == 1) ? lenR(1) : -1;
            if ((ll)nroot >= nmax) break;
            xroot = P + 2 + n + 2; cntroot0 = cnt[xroot + OFF]; nrootcur = n;
            nroot++;
            if (mode == 0) dump("RET");
            else if (mode == 2) { dump("RET"); printf("RETD n=%lld", n); prdigits(stdout, 1); }
            else { printf("RET #%llu n=%lld P=%lld Rruns=%d skips=%llu maxbits=%d", nroot, n, P, Rn, nskip, maxbits); prdV(); printf(" :"); prdigits(stdout, 0); }
            fflush(stdout);
        }
        if (bitR(0) == 0) {
            if (lenR(0) == 1 && bitR(1) == 1) {
                ll k = lenR(1);
                if (skip && tryskip()) continue;
                if (k == 2) cadd(P + 2 + k + 2 - 1, 1);
                decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); t += k + 4; P += k + 2; continue;
            }
            nrare++;
            if (mode == 0 || mode == 2) dump("RA"); else { clsRA(); }
            if (fallback(&t, 0)) break;
            if (mode == 0 || mode == 2) dump("RAOUT"); else { printf("  faces:"); for (int i = 0; i < nface; i++) printf(" %lld", lastface[i]); printf("\n"); }
            continue;
        }
        ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
        if (z == 1) { if (ownS && P - j - 2 == ownTop) { printf("OWNRET dV=%llu dVm=%llu dVp=%llu C3=%llu C3m=%llu C3p=%llu\n", cnt[xVcur + OFF] - cnt0, cnt[xVcur - 1 + OFF] - cnt0m, cnt[xVcur + 1 + OFF] - cnt0p, cnt[xVcur + OFF] - rbV, cnt[xVcur - 1 + OFF] - rbVm, cnt[xVcur + 1 + OFF] - rbVp); ownS = 0; }
            P -= j + 2; if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); t += j + 8; continue; }
        if (z >= 3) { P -= j + 3; if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); t += j + 7; continue; }
        nrare++;
        if (mode == 0 || mode == 2) dump("RB"); else clsRB();
        if (fallback(&t, 0)) break;
        if (mode == 0 || mode == 2) dump("RBOUT"); else { printf("  faces:"); for (int i = 0; i < nface; i++) printf(" %lld", lastface[i]); printf("\n"); }
    }
    printf("END%s t=%lld rare=%llu G1 %llu G2 %llu HALT %llu roots=%llu skips=%llu skipfail=%llu events=%llu maxbits=%d\n", skip ? "(t not counted in skipped calls)" : "", t, nrare, nG1, nG2, nhalt, nroot, nskip, nskipfail, nev, maxbits);
    return 0;
}
