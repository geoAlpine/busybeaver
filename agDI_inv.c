/* agDI_inv.c (agent DI, 2026-12-20): learn a run-window language from the F15 macro orbit and test whether it is closed under one macro step.
 * Usage: agDI_inv STEPS B W TESTS SEED
 *   Run length class: exact if <= B, else B+1+(len mod 3) ("big, residue r").  W = window size (runs).
 *   Learned language S: all W-windows of L (bottom blank token prepended), all W-windows of R (right blank token appended), and the joint top
 *   (top W runs of L, top W runs of R), collected at every A0 event of the orbit (STEPS machine steps, start A).
 *   Test: TESTS random (L,R) built from S (joint top from S, then backward walks on the window sets), concrete lengths random within the class;
 *   apply one macro step (I, II1, II0 exactly; RA/RB: TM until the next A0 event, with halt and (G) = "A' faces a run of length = 2 mod 3" checks);
 *   report results outside S.  Own tool: results are "computed", not proofs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
#define INF ((ll)1 << 60)
#define MAXR 4096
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
static uint8_t cb[1 << 16];
static int gflag, hflag;
/* returns 0 ok, 1 halt; sets gflag if some A' faces a run of length = 2 mod 3 */
static int fallback(void) {
    ll nl = 0, nr = 0; for (int i = 0; i < Ln; i++) nl += Ll[i]; for (int i = 0; i < Rn; i++) nr += Rl[i];
    ll pad = 2000; ll need = nl + nr + 2 + 2 * pad; if (need > (ll)sizeof cb) return 2;
    memset(cb, 0, need); ll x = pad; for (int i = 0; i < Ln; i++) { memset(cb + x, Lb[i], Ll[i]); x += Ll[i]; }
    ll h = x; x += 2; for (int i = Rn - 1; i >= 0; i--) { memset(cb + x, Rb[i], Rl[i]); x += Rl[i]; }
    int q = 0; ll s = 0; int h1q = -1, h1r = 0, h2q = -1, h2r = 0;
    for (;;) {
        int r = cb[h];
        if (s > 0 && q == 0 && r == 0) break;
        if (nx[q][r] < 0) return 1;
        if (q == 0 && r == 1 && h1q == 3 && h1r == 0 && ((h2q == 5 && h2r == 0) || (h2q == 1 && h2r == 1))) { ll l = 1; while (cb[h - l]) l++; if (l % 3 == 2) gflag = 1; }
        h2q = h1q; h2r = h1r; h1q = q; h1r = r;
        cb[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; s++;
        if (h < 8 || h >= need - 8 || s > 10000000) return 2;
    }
    Ln = 0; for (ll i = 0; i < h; i++) pushL(cb[i], 1);
    Rn = 0; ll e = need - 1; while (e > h + 1 && !cb[e]) e--; for (ll i = e; i >= h + 2; i--) pushR(cb[i], 1);
    return 0;
}
static ll stepcost;
static int macro(void) { /* one macro step; 0 ok, 1 halt, 2 overflow */
    if (bitR(0) == 0) {
        if (lenR(0) == 1 && bitR(1) == 1) { ll k = lenR(1); decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); stepcost = k + 4; return 0; }
        return fallback();
    }
    ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
    if (z == 1) { if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); stepcost = j + 8; return 0; }
    if (z >= 3) { if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); stepcost = j + 7; return 0; }
    return fallback();
}
/* tokens: 0 = blank; otherwise 1 + bit*64 + class */
static int B, W;
static int cls(ll len) { return len <= B ? (int)len : B + 1 + (int)(len % 3); }
static int tok(int b, ll len) { return 1 + b * 64 + cls(len); }
/* hash sets of windows */
#define HS (1 << 22)
typedef struct { uint64_t k[HS]; } set_t;
static set_t SL, SR, ST;
static uint64_t key(const int *t, int n) { uint64_t h = 1469598103934665603ULL; for (int i = 0; i < n; i++) { h ^= (uint64_t)(t[i] + 1); h *= 1099511628211ULL; } return h | 1; }
static int ins(set_t *s, uint64_t k) { uint64_t i = k & (HS - 1); while (s->k[i]) { if (s->k[i] == k) return 0; i = (i + 1) & (HS - 1); } s->k[i] = k; return 1; }
static int has(set_t *s, uint64_t k) { uint64_t i = k & (HS - 1); while (s->k[i]) { if (s->k[i] == k) return 1; i = (i + 1) & (HS - 1); } return 0; }
/* window lists for generation */
static int *wlL, nwL, *wlR, nwR, *wlT, nwT; static int capL, capR, capT;
static void addw(int **wl, int *nw, int *cap, const int *t, int n) { if (*nw >= *cap) { *cap = *cap ? *cap * 2 : 1024; *wl = realloc(*wl, sizeof(int) * n * *cap); } memcpy(*wl + (ll)*nw * n, t, sizeof(int) * n); (*nw)++; }
static int seqL[MAXR + 8], seqR[MAXR + 8];
static void lseq(int *n) { seqL[0] = 0; for (int i = 0; i < Ln; i++) seqL[i + 1] = tok(Lb[i], Ll[i]); *n = Ln + 1; } /* bottom..top with leading blank */
static void rseq(int *n) { seqR[0] = 0; for (int i = 0; i < Rn; i++) seqR[i + 1] = tok(Rb[i], Rl[i]); *n = Rn + 1; } /* right end..top with leading blank */
/* membership / learning: windows of size W of the padded sequences (pad with blanks at the bottom so short words give windows) */
static int pad(int *src, int n, int *dst) { for (int i = 0; i < W - 1; i++) dst[i] = 0; memcpy(dst + W - 1, src, sizeof(int) * n); return n + W - 1; }
static int bufL[MAXR + 64], bufR[MAXR + 64];
static int check(int learn, int *why) {
    int nl, nr; lseq(&nl); rseq(&nr); int pl = pad(seqL, nl, bufL), prr = pad(seqR, nr, bufR); int ok = 1;
    for (int i = 0; i + W <= pl; i++) { uint64_t k = key(bufL + i, W); if (learn) { if (ins(&SL, k)) addw(&wlL, &nwL, &capL, bufL + i, W); } else if (!has(&SL, k)) { ok = 0; *why = 1; } }
    for (int i = 0; i + W <= prr; i++) { uint64_t k = key(bufR + i, W); if (learn) { if (ins(&SR, k)) addw(&wlR, &nwR, &capR, bufR + i, W); } else if (!has(&SR, k)) { ok = 0; *why = 2; } }
    int t[64]; memcpy(t, bufL + pl - W, sizeof(int) * W); memcpy(t + W, bufR + prr - W, sizeof(int) * W);
    uint64_t k = key(t, 2 * W); if (learn) { if (ins(&ST, k)) addw(&wlT, &nwT, &capT, t, 2 * W); } else if (!has(&ST, k)) { ok = 0; *why = 3; }
    return ok;
}
static uint64_t rs = 88172645463325252ULL; static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static ll concrete(int t) { int c = (t - 1) % 64; if (c <= B) return c; int r = c - B - 1; ll base = B + 1 + (rnd() % 12); while (base % 3 != r) base++; return base; }
/* build one side downward from a top W-window using window list wl: returns sequence bottom..top in out (with leading blank) */
static int build(int *wl, int nw, const int *top, int *out, int maxlen) {
    int tmp[MAXR + 64]; int n = 0; for (int i = W - 1; i >= 0; i--) tmp[n++] = top[i]; /* tmp: reversed (top first) */
    while (tmp[n - 1] != 0) { if (n > maxlen) return -1;
        /* find windows w with w[1..W-1] == current bottom W-1 tokens (tmp[n-1], tmp[n-2], ..., tmp[n-W+1]) reversed: w[i+1] = tmp[n-1-i] */
        int cand[256], nc = 0; for (int a = 0; a < nw && nc < 256; a++) { int *w = wl + (ll)a * W; int m = 1; for (int i = 0; i < W - 1; i++) if (w[i + 1] != tmp[n - 1 - i]) { m = 0; break; } if (m) cand[nc++] = a; }
        if (!nc) return -1; int *w = wl + (ll)cand[rnd() % nc] * W; tmp[n++] = w[0]; }
    /* strip blanks: tmp has top..bottom with blank(s) at the end */
    int m = 0; for (int i = n - 1; i >= 0; i--) if (tmp[i] != 0) out[m++] = tmp[i]; return m;
}
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    int grow = argc > 6 ? atoi(argv[6]) : 0; ll steps = atoll(argv[1]); B = atoi(argv[2]); W = atoi(argv[3]); ll tests = atoll(argv[4]); rs ^= atoll(argv[5]) * 2654435761ULL;
    /* learn on the orbit: start at t=0 (A0 event, blank) */
    Ln = Rn = 0; ll t = 0; ll nev = 0; int dummy;
    while (t < steps) { check(1, &dummy); int r = macro(); if (r) { printf("orbit stop %d\n", r); break; } t += stepcost; nev++; }
    printf("learned: %lld events, windows L %d R %d joint tops %d\n", nev, nwL, nwR, nwT);
    for (int round = 0; round < (grow ? grow : 1); round++) {
    ll bad[4] = {0}, nh = 0, ng = 0, nfail = 0, done = 0; int shown = grow ? 10 : 0;
    for (ll it = 0; it < tests; it++) {
        int *T = wlT + (ll)(rnd() % nwT) * 2 * W; int sl[MAXR], sr[MAXR];
        int nl = build(wlL, nwL, T, sl, 300), nr = build(wlR, nwR, T + W, sr, 300); if (nl < 0 || nr < 0) { nfail++; continue; }
        Ln = Rn = 0; for (int i = 0; i < nl; i++) { int tk = sl[i]; pushL((tk - 1) / 64, concrete(tk)); }
        for (int i = 0; i < nr; i++) { int tk = sr[i]; pushR((tk - 1) / 64, concrete(tk)); }
        /* the concrete word must itself be in S (merging can change it); skip otherwise */
        int why; if (!check(0, &why)) { nfail++; continue; }
        char before[2000]; int o = 0; for (int i = 0; i < Ln && o < 1900; i++) o += sprintf(before + o, "%c%lld ", Lb[i] ? 'a' : '.', Ll[i]); o += sprintf(before + o, "|");
        for (int i = Rn - 1; i >= 0 && o < 1900; i--) o += sprintf(before + o, " %c%lld", Rb[i] ? 'a' : '.', Rl[i]);
        gflag = 0; int r = macro(); done++;
        if (r == 1) { nh++; if (shown < 12) { printf("HALT from: %s\n", before); shown++; } continue; }
        if (r == 2) { nfail++; continue; }
        if (gflag) { ng++; if (shown < 12) { printf("G from: %s\n", before); shown++; } }
        if (!check(0, &why)) { bad[why]++; if (grow) check(1, &why); if (shown < 12) { printf("OUT(%d) from: %s\n   to: ", why, before); for (int i = 0; i < Ln; i++) printf("%c%lld ", Lb[i] ? 'a' : '.', Ll[i]); printf("|"); for (int i = Rn - 1; i >= 0; i--) printf(" %c%lld", Rb[i] ? 'a' : '.', Rl[i]); printf("\n"); shown++; } }
    }
    printf("tests done %lld (skipped %lld): halts %lld, G events %lld, results outside S: L-window %lld R-window %lld joint-top %lld\n", done, nfail, nh, ng, bad[1], bad[2], bad[3]);
    printf("round %d: windows L %d R %d joint tops %d\n", round, nwL, nwR, nwT); fflush(stdout);
    if (grow && bad[1] + bad[2] + bad[3] == 0) break; }
    return 0;
}
