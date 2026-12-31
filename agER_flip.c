/* agER_flip.c (agent ER, 2026-12-31): random test of Lemma ER-A (head flip of one A-tick) on M's rules alone.
 * Lemma ER-A: if Z = 1 Z' and the frame step Phi(2, Z') (= one A-tick, AGDU DU-1) is clean (no RA, no RB before
 * its return), then the returned word W = A(Z) starts with "1 0" iff Z' starts with 1 (i.e. Z starts "1 1"), and
 * starts with "1 1" iff Z' starts with 0.  Also: the return value is 4 (frame law for k = 2, AGDQ DQ-B).
 * The engine below implements only MAC_I, MAC_II1, MAC_II0 of AGEJ 1.1 (cell level, written from the rule windows);
 * an RA (R starts 0 0 / blank) or an RB (z = 2) inside the call marks the trial dirty and it is skipped.
 * Start: L = 1^6 0^3 (a frame on a base), R = 0 1 1 0 Z'.  Return test: L = 1^6 0^3 1^j and R starts with 1.
 * usage: agER_flip MODE NTRIAL SEED     MODE g: Z' = tl(enc(random digit list + blank)), r: random run list
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (1 << 22)
static unsigned char Lc[N], Rc[N]; static int Ln, Rn;  /* index n-1 = cell next to the marker */
static unsigned long long rng;
static unsigned long long rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static int Lb(int d) { return d < Ln ? Lc[Ln - 1 - d] : 0; }
static int Rb(int d) { return d < Rn ? Rc[Rn - 1 - d] : 0; }
static void Lpush(int b) { Lc[Ln++] = b; }
static void Rpush(int b) { Rc[Rn++] = b; }
static void Lpop(void) { if (Ln) Ln--; }
static void Rpop(void) { if (Rn) Rn--; }
static void Ltrim(void) { while (Ln && Lc[0] == 0) { memmove(Lc, Lc + 1, Ln - 1); Ln--; } }
static int rbuf[N]; static int rk;
static void put(int b, int k) { for (int i = 0; i < k; i++) rbuf[rk++] = b; }
static void enc_digit(int t, int p, int s, int *borrowed) {   /* t 3 = D3, else D_p; appends, honouring a borrow */
    int st = rk;
    if (t == 3) { if (s == 0) { put(1,3); put(0,1); } else if (s == 1) { put(1,1); put(0,1); put(1,1); put(0,1); }
                  else if (s == 2) { put(1,4); put(0,1); } else { put(1,1); put(0,1); put(1,2); put(0,1); } }
    else { if (s == 1) { put(1, p + 2); put(0, 1); } else { put(1,1); put(0,1); put(1,p); put(0,1); } }
    if (*borrowed) { memmove(rbuf + st, rbuf + st + 1, sizeof(int) * (rk - st - 1)); rk--; }  /* tl: drop first cell */
    *borrowed = (t == 3 && s >= 2);
}
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agER_flip g|r NTRIAL SEED\n"); return 1; }
    char mode = argv[1][0]; long nt = atol(argv[2]); rng = 0x9E3779B97F4A7C15ULL ^ strtoull(argv[3], 0, 10);
    long clean = 0, dirty = 0, cap = 0, bad = 0, okflip[2] = {0, 0}, badval = 0;
    for (long t = 0; t < nt; t++) {
        rk = 0;
        if (mode == 'g') {   /* Z = enc(list); Z' = tl Z, Z must start with 1 (every digit does) */
            int m = 1 + (int)(rnd() % 12), bor = 0;
            for (int i = 0; i < m; i++) {
                int t3 = (rnd() % 4) != 0; int p = 4 + 3 * (int)(rnd() % 6); int s = t3 ? (int)(rnd() & 3) : (int)(rnd() & 1);
                if (i == m - 1 && t3 && s >= 2) s -= 2;           /* last digit must not borrow from the blank */
                enc_digit(t3 ? 3 : 1, p, s, &bor);
            }
            memmove(rbuf, rbuf + 1, sizeof(int) * (rk - 1)); rk--;  /* Z' = tl Z */
        } else {
            int m = 1 + (int)(rnd() % 30); if (rnd() & 1) put(0, 1);
            for (int i = 0; i < m; i++) { put(1, 1 + (int)(rnd() % 6)); put(0, 1 + (int)(rnd() % 3)); }
        }
        int z0 = rk ? rbuf[0] : 0;
        /* R = 0 1 1 0 Z' ; stack top = first cell */
        Rn = 0; for (int i = rk - 1; i >= 0; i--) Rpush(rbuf[i]); Rpush(0); Rpush(1); Rpush(1); Rpush(0);
        Ln = 0; for (int i = 0; i < 6; i++) Lpush(1); for (int i = 0; i < 3; i++) Lpush(0);
        int base = Ln; long ev = 0; int res = 0;   /* res 1 clean return, 2 dirty, 3 cap */
        for (;;) {
            if (++ev > 2000000) { res = 3; break; }
            /* return test: L = base 1^j (j >= 0) and R starts with 1, after the first event */
            if (ev > 1 && Rb(0) == 1 && Ln >= base) { int ok = 1; for (int i = base; i < Ln; i++) if (Lc[i] != 1) ok = 0; if (ok) { res = 1; break; } }
            if (Ln < base) { res = 2; break; }   /* the call ate into its base: not a clean call */
            if (Rb(0) == 0) {
                if (Rb(1) == 1) { /* MAC_I */ int k = 0; Rpop(); while (Rb(0) == 1) { Rpop(); k++; } Rpop();
                    Lpush(1); Lpush(1); Lpush(1); for (int i = 0; i < k - 1; i++) Lpush(0); continue; }
                res = 2; break;  /* RA */
            }
            int j = 0; while (j < Ln && Lb(j) == 1) j++;
            int z = 0; while (j + z < Ln && Lb(j + z) == 0) z++;
            if (j + z >= Ln) z = 1000000;   /* blank below */
            if (z == 1) { for (int i = 0; i < j + 2; i++) Lpop(); Rpop(); Rpush(0); for (int i = 0; i < j + 2; i++) Rpush(1); continue; }
            if (z >= 3) { for (int i = 0; i < j; i++) Lpop(); for (int i = 0; i < 3 && Ln; i++) Lpop(); Ltrim(); Rpop();
                Lpush(1); Lpush(1); Lpush(1); for (int i = 0; i < j + 1; i++) Lpush(0); continue; }
            res = 2; break;  /* RB */
        }
        if (res == 3) { cap++; continue; }
        if (res == 2) { dirty++; continue; }
        clean++;
        int j = Ln - base;
        if (j + 2 != 4) badval++;
        /* W = R without its first cell */
        int w0 = Rb(1), w1 = Rb(2);
        int pred10 = (z0 == 1);
        int is10 = (w0 == 1 && w1 == 0), is11 = (w0 == 1 && w1 == 1);
        if ((pred10 && is10) || (!pred10 && is11)) okflip[pred10]++; else { bad++; if (bad < 5) printf("MISMATCH t=%ld z0=%d w=%d%d\n", t, z0, w0, w1); }
    }
    printf("mode=%c trials=%ld clean=%ld dirty=%ld cap=%ld  flip-ok: Z'=1.. %ld, Z'=0.. %ld  MISMATCH=%ld  value!=4: %ld\n",
           mode, nt, clean, dirty, cap, okflip[1], okflip[0], bad, badval);
    return 0;
}
