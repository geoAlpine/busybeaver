/* agDJ_mac.c (agent DJ, 2026-12-31): agDI_mac.c plus three counters (AGDJ).
 *   PRINT=3/4: "FRAMELAW" line: frames split by whether an RA/RB event happened during their lifetime (law holds / fails / consumed).
 *   always   : "DK" line: I events whose L ends in exactly 0 0 (a 1-run, then a 0-run of length 2), with k = 1, and with k = 1 and an odd run below.
 *   PRINT=5  : one line per RA / RB event with its R word ("RAEV" / "RBEV").
 * Everything else is agDI_mac.c unchanged (same usage, same output).  */
/* agDI_mac.c (agent DI, 2026-12-20): F15 / F14 as the run-length A0-event macro system of AGDF (rules I, II1, II0; RA/RB by cell-level fallback).
 * Usage: agDI_mac mac|tm START(A|B) MAXSTEPS [PRINT]
 *   mac: L and R are stacks of runs; I, II1, II0 cost O(1) each; RA and RB events are expanded to cells and run on the TM until the next A0 event,
 *        with every F0/A1 step checked for (G1)/(G2) (AGDD definitions) and every A1 left-run residue recorded.
 *   tm : the plain TM (for cross-checking the mac output line by line).
 * PRINT=1 prints every left-end return (A0 event with all cells left of it blank):  "RET t n X" with X as run lengths (aK = 1-run, .K = 0-run). */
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
/* remove n cells from the top of L, which must be inside the run at depth d (0 = top), only used for d = 0 */
static void decL(ll n) { if (Ln == 0) return; Ll[Ln - 1] -= n; if (Ll[Ln - 1] == 0) Ln--; }
static void decR(ll n) { if (Rn == 0) return; Rl[Rn - 1] -= n; if (Rl[Rn - 1] == 0) Rn--; }
static int bitL(int d) { return d < Ln ? Lb[Ln - 1 - d] : 0; }
static ll lenL(int d) { return d < Ln ? Ll[Ln - 1 - d] : INF; }
static int bitR(int d) { return d < Rn ? Rb[Rn - 1 - d] : 0; }
static ll lenR(int d) { return d < Rn ? Rl[Rn - 1 - d] : INF; }
static int pr;
/* frame-law statistics (PRINT=3) */
static unsigned long long rarecnt, fr_rare[MAXR], lawok_clean, lawbad_clean, lawok_rare, lawbad_rare, cons_clean_ok, cons_clean_bad, cons_rare;
static int fpi[MAXR]; static ll fpz[MAXR], fpn[MAXR], fpt[MAXR]; static int fpn_n;
static unsigned long long fhist[8][16], fdestroy, fother, fstart;
static char fys[1<<16][200];
static void ystr(char *o, int skip){ int p=0; o[0]=0; for (int d = skip; d < Rn && p<180; d++) p+=snprintf(o+p,200-p," %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); }
static void frame_check(ll t) {
    while (fpn_n > 0) { int k = fpn_n - 1, i = fpi[k];
        if (Ln - 1 > i) break;
        if (Ln - 1 == i && Lb[i] == 0 && Ll[i] == fpz[k]) break; /* unchanged */
        if (Ln - 1 == i && Lb[i] == 0 && Ll[i] < fpz[k] && bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1) {
            ll dz = fpz[k] - Ll[i], dn = lenR(1) - fpn[k]; { int ok = (dz==3) && ((fpn[k]==2 && dn==2) || (fpn[k]!=2 && dn==3)); int rr = fr_rare[k]!=rarecnt; if (rr) { if (ok) lawok_rare++; else lawbad_rare++; } else { if (ok) lawok_clean++; else lawbad_clean++; } } if (dz >= 0 && dz < 8 && dn + 8 >= 0 && dn + 8 < 16) fhist[dz][dn + 8]++; else fother++;
            if (pr >= 4) { char yb[200]; ystr(yb,3); printf("FRAME t=%lld..%lld z %lld->%lld n %lld->%lld d=%d | Y%s -> Y%s\n", fpt[k], t, fpz[k], Ll[i], fpn[k], lenR(1), i, k<(1<<16)?fys[k]:"?", yb); }
        } else { fdestroy++; if (fr_rare[k]!=rarecnt) cons_rare++; else if (fpz[k]==3) cons_clean_ok++; else cons_clean_bad++; if (pr >= 4) { char yb[200]; ystr(yb,0); printf("FRAMEX t=%lld..%lld z=%lld n=%lld d=%d Y%s -> R%s\n", fpt[k], t, fpz[k], fpn[k], i, k<(1<<16)?fys[k]:"?", yb);}  }
        fpn_n--; }
    if (Ln >= 2 && Lb[Ln - 1] == 0 && Ll[Ln - 1] >= 3 && Ll[Ln - 2] == 3 && bitR(0) == 0 && lenR(0) == 1 && bitR(1) == 1 && (fpn_n == 0 || fpi[fpn_n - 1] < Ln - 1)) {
        fpi[fpn_n] = Ln - 1; fpz[fpn_n] = Ll[Ln - 1]; fpn[fpn_n] = lenR(1); fpt[fpn_n] = t; fr_rare[fpn_n] = rarecnt; if (fpn_n<(1<<16)) ystr(fys[fpn_n],3); fpn_n++; fstart++; }
}
static unsigned long long Ijoint[4][3], II0bad, dkK1, dkAll, dkK1any00;
static unsigned long long faced[64], nchainB0, nchainF0A1;
static unsigned long long cntI, cntII1, cntII0, cntRA, cntRB, nG1, nG2, a1res[3], nret;
static void printX(void) { for (int d = 0; d < Rn; d++) printf(" %c%lld", Rb[Rn - 1 - d] ? 'a' : '.', Rl[Rn - 1 - d]); printf("\n"); }
/* cell-level fallback: run the TM from the current A0 event until the next A0 event (t>0) */
static uint8_t *cb; static ll CB;
static int fallback(ll *tstep, int q0) {
    ll nl = 0, nr = 0; for (int i = 0; i < Ln; i++) nl += Ll[i]; for (int i = 0; i < Rn; i++) nr += Rl[i];
    ll pad = 4096; ll need = nl + nr + 2 + 2 * pad; if (need > CB) { CB = need * 2; cb = realloc(cb, CB); }
    memset(cb, 0, need); ll x = pad; for (int i = 0; i < Ln; i++) { memset(cb + x, Lb[i], Ll[i]); x += Ll[i]; }
    ll h = x; x += 2; for (int i = Rn - 1; i >= 0; i--) { memset(cb + x, Rb[i], Rl[i]); x += Rl[i]; }
    int q = q0; ll s = 0; int h1q = -1, h1r = 0, h2q = -1, h2r = 0; /* previous two steps */
    for (;;) {
        int r = cb[h];
        if (s > 0 && q == 0 && r == 0) break;
        if (nx[q][r] < 0) { printf("HALT at t=%lld\n", *tstep + s); return 1; }
        if (q == 5 && r == 0) { /* F0: (G1) = left side ends 0 1^L 0 with L = 2 mod 3 */
            if (cb[h - 1] == 0) { ll L = 0; while (cb[h - 2 - L]) L++; if (L % 3 == 2) { nG1++; printf("G1 t=%lld L=%lld\n", *tstep + s, L); } } }
        if (q == 0 && r == 1) { ll L0 = 0; while (cb[h - 1 - L0]) L0++; a1res[L0 % 3]++;
            if (L0 == 2 && cb[h - 3] == 0) { ll L = 0; while (cb[h - 4 - L]) L++; if (L % 3 == 2) { nG2++; printf("G2 t=%lld L=%lld\n", *tstep + s, L); } } }
        if (q == 0 && r == 1 && h1q == 3 && h1r == 0 && ((h2q == 5 && h2r == 0) || (h2q == 1 && h2r == 1))) { /* A' faces a run (D' entered by F0 or B1, read 0) */
            ll l = 1; while (cb[h - l]) l++; faced[l < 63 ? l : 63]++; }
        if (q == 1 && r == 0 && h1q == 4) nchainB0++; /* B0 entered by E1: the chain-B0 continuation (C1, F walk) */
        h2q = h1q; h2r = h1r; h1q = q; h1r = r;
        cb[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; s++;
        if (h < 8 || h >= need - 8) { printf("FALLBACK OVF\n"); exit(2); }
    }
    if (cb[h + 1] != 0) { printf("FACT1 FAIL\n"); exit(2); }
    *tstep += s;
    /* recompress */
    Ln = 0; for (ll i = 0; i < h; i++) pushL(cb[i], 1);
    Rn = 0; ll e = need - 1; while (e > h + 1 && !cb[e]) e--; for (ll i = e; i >= h + 2; i--) pushR(cb[i], 1);
    return 0;
}
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    int tm = !strcmp(argv[1], "tm"); int q0 = argv[2][0] - 'A'; ll maxs = atoll(argv[3]); pr = argc > 4 ? atoi(argv[4]) : 0; ll tlo = argc > 5 ? atoll(argv[5]) : 0, thi = argc > 6 ? atoll(argv[6]) : 0;
    ll t = 0;
    if (tm) {
        ll TP = 1 << 24; uint8_t *tp = calloc(TP, 1); ll h = TP / 2, lo = h, hi = h; int q = q0;
        for (; t < maxs; t++) {
            int r = tp[h]; if (nx[q][r] < 0) { printf("HALT at t=%lld\n", t); break; }
            if (t > 0 && q == 0 && r == 0 && h == lo) { nret++; if (pr) { ll e = hi; while (e > h && !tp[e]) e--; Rn = 0;
                    for (ll i = e; i >= h + 2; i--) pushR(tp[i], 1); printf("RET %lld", t); printX(); } }
            tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; if (h < lo) lo = h; if (h > hi) hi = h;
            if (h < 8 || h > TP - 8) { printf("OVF\n"); return 2; }
        }
        printf("END t=%lld returns=%llu\n", t, nret); return 0;
    }
    Ln = Rn = 0;
    if (q0 != 0) { if (fallback(&t, q0)) return 1; }  /* start B: run to the first A0 event */
    else { if (fallback(&t, 0)) return 1; cntRA++; } /* t=0 is an A0 event with R = 0^inf */
    while (t < maxs) {
        if (Ln == 0) { nret++; if (pr == 1 || pr == 2) { printf("RET %lld", t); printX(); } }
        if (pr == 3 || pr == 4) frame_check(t);
        if (pr == 2 && t >= tlo && t <= thi) { printf("EV %lld ", t); for (int d = 0; d < Ln; d++) printf("%c%lld ", Lb[d] ? 'a' : '.', Ll[d]); printf("|"); printX(); }
        if (bitR(0) == 0) {
            if (lenR(0) == 1 && bitR(1) == 1) { ll k = lenR(1); Ijoint[bitL(0) ? 1 + (int)(lenL(0) % 3) : 0][k % 3]++; if (bitL(0)==0 && lenL(0)==2) { dkAll++; if (k==1) dkK1any00++; if (k==1 && bitL(1)==1 && (lenL(1)&1)) dkK1++; } decR(1); decR(k); decR(1); pushL(1, 3); pushL(0, k - 1); t += k + 4; cntI++; continue; }
            cntRA++; rarecnt++; if (pr==5) { printf("RAEV t=%lld Rn=%d R:",t,Rn); printX(); } if (fallback(&t, 0)) return 1; continue;
        }
        ll j, z; if (bitL(0) == 1) { j = lenL(0); z = lenL(1); } else { j = 0; z = lenL(0); }
        if (z == 1) { if (j) decL(j); decL(1); decL(1); decR(1); pushR(0, 1); pushR(1, j + 2); t += j + 8; cntII1++; continue; }
        if (z >= 3) { if (j % 3 == 1 && z == 3 && bitL(j ? 2 : 1) == 1 && lenL(j ? 2 : 1) % 3 == 2) II0bad++; if (j) decL(j); if (z < INF) decL(3); decR(1); pushR(0, 1); pushR(1, j + 2); pushR(0, 1); t += j + 7; cntII0++; continue; } /* to the A0 event L' | 0 1^(j+2) 0 R'' */
        cntRB++; rarecnt++; if (pr==5) { printf("RBEV t=%lld Rn=%d R:",t,Rn); printX(); } if (fallback(&t, 0)) return 1;
    }
    printf("END t=%lld returns=%llu  I %llu II1 %llu II0 %llu RA %llu RB %llu  G1 %llu G2 %llu  A1 left-run residues 0:%llu 1:%llu 2:%llu\n", t, nret,
           cntI, cntII1, cntII0, cntRA, cntRB, nG1, nG2, a1res[0], a1res[1], a1res[2]);
    if (pr >= 3) { printf("frame starts %llu, destroyed %llu, other %llu; (z decrease, n increase): count\n", fstart, fdestroy, fother);
        for (int a = 0; a < 8; a++) for (int b = 0; b < 16; b++) if (fhist[a][b]) printf("  dz=%d dn=%d : %llu\n", a, b - 8, fhist[a][b]); }
    printf("I events by (L top: 0-run / 1-run of residue 0,1,2) x (k mod 3):"); for (int a = 0; a < 4; a++) for (int b = 0; b < 3; b++) printf(" [%s,k%d]%llu", a ? (a == 1 ? "r0" : a == 2 ? "r1" : "r2") : "z", b, Ijoint[a][b]); printf("\n");
    if (pr==3||pr==4) printf("FRAMELAW: frames without an RA/RB in their lifetime: law holds %llu, fails %llu; consumed at z=3 %llu, consumed at z!=3 %llu.  frames with an RA/RB inside: law holds %llu, fails %llu, consumed %llu\n", lawok_clean, lawbad_clean, cons_clean_ok, cons_clean_bad, lawok_rare, lawbad_rare, cons_rare);
    printf("DK: I events with L ending exactly 00: %llu; with k=1: %llu; with k=1 and odd 1-run below the 00: %llu\n", dkAll, dkK1any00, dkK1);
    printf("II0 events with j=1 mod 3, z=3 and an odd run below: %llu\n", II0bad);
    printf("chain-B0 steps %llu   runs faced by A' (length:count):", nchainB0); for (int i = 0; i < 64; i++) if (faced[i]) printf(" %d:%llu", i, faced[i]); printf("\n");
    return 0;
}
