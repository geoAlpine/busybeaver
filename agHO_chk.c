/* agHO_chk.c (agent HO, 2027-01-02): independent check of HO-1 on random small instances.
   Engine recursion (AGEI §0 / agFT_jump birth): x_0 = c = Cap - val, k = ceil(x/B), D = kB - x, y = 2k - 1 + s,
   x_next = (y + 2) 4^sigma - w; at the root D_root = (-x_H) mod 2^(m-1).
   Claim: with (E, A) from the composition rule, (floor((val - Cap)/2^A) - (D_root >> E)) mod 2^len is in [0, 2^(H+2)).
   Arithmetic in unsigned __int128 with values < 2^110. */
#include <stdio.h>
#include <stdlib.h>
typedef unsigned __int128 u128; typedef __int128 s128;
static unsigned long long rs = 88172645463325252ULL;
static unsigned long long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
int main(int argc, char **argv) {
    long N = argc > 1 ? atol(argv[1]) : 1000000; long bad = 0, tested = 0; int maxd = -1;
    for (long it = 0; it < N; it++) {
        int H = rnd() % 5; int j[6], sg[6], s[6]; u128 w[6];
        int nu = 20 + rnd() % 20; int capx = rnd() % 2;   /* Cap = 4^nu or 2*4^nu */
        int tot = 0;
        for (int l = 0; l < H; l++) { j[l] = 1 + rnd() % 12; s[l] = rnd() % 2; }
        for (int l = 1; l <= H; l++) { sg[l] = rnd() % 4; w[l] = 0; for (int q = 0; q < sg[l]; q++) w[l] = w[l] * 4 + rnd() % 4; }
        int m = 10 + rnd() % 30;
        u128 Cap = ((u128)1 << (2 * nu)) << capx;
        u128 val = (((u128)rnd() << 64) | rnd()) % Cap;
        if (val == 0) continue;
        /* engine recursion */
        u128 x = Cap - val;
        for (int l = 0; l < H; l++) {
            u128 B = (u128)1 << (j[l] - 1); u128 k = (x + B - 1) / B; u128 y = 2 * k - 1 + s[l];
            x = (y + 2) * ((u128)1 << (2 * sg[l + 1])) - w[l + 1];
            tot++;
        }
        u128 BR = (u128)1 << (m - 1); u128 kr = (x + BR - 1) / BR; u128 Droot = kr * BR - x;
        /* composition rule */
        long E = 0, A = 0;
        for (int l = 0; l < H; l++) { long a = j[l] - 1, b = 2 * sg[l + 1] + 1; if (a >= E) { A += a - E; E = b; } else E = b + E - a; }
        long len = m - 1 - E; if (len <= 0 || A + len > 100) continue;
        /* floor((val - Cap)/2^A) mod 2^len, via (val - Cap + 2^110) */
        u128 Z = val + (((u128)1 << 110) - Cap); Z >>= A; u128 M = ((u128)1 << len) - 1; Z &= M;
        u128 Y = (Droot >> E) & M;
        u128 d = (Z - Y) & M; int db = 0; while (db < 128 && (d >> db)) db++;
        tested++; if (db > maxd) maxd = db;
        if (d > (u128)H) { bad++; if (bad < 5) printf("BAD H=%d db=%d E=%ld A=%ld\n", H, db, E, A); }
    }
    printf("HOCHK tested=%ld bad(q > H)=%ld max delta bits=%d\n", tested, bad, maxd);
    return 0;
}
