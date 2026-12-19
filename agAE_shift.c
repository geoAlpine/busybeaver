/* agAE_shift.c (agent AE, 2026-12-19): machine #1, enumerate SHIFT RULES (walks) on a word w of length 1..6:
 *   right:  S | w   ->  w' S |        (the head enters w at its left end in state S and leaves at the right end in S)
 *   left:   S w | c ->  S | c w'      (the head on c, w left of it; after the run the head is on the cell left of w'... in S, that cell is c again)
 * Prints them as rule_check INDUCTION rules (names W<dir><S><w>), to be checked by rule_check. */
#include <stdio.h>
#include <string.h>
static const char *M = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
int W[6][2], D[6][2], S[6][2], H[6][2];
int main(void) {
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = M + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    for (int L = 1; L <= 6; L++) for (int w = 0; w < (1 << L); w++) {
        int prim = 1; for (int d = 1; d < L; d++) if (L % d == 0) { int ok = 1; for (int i = 0; i < L; i++) if (((w >> (L - 1 - i)) & 1) != ((w >> (L - 1 - (i % d))) & 1)) ok = 0; if (ok) prim = 0; }
        int rootL = L; for (int d = 1; d < L; d++) if (L % d == 0) { int ok = 1; for (int i = 0; i < L; i++) if (((w >> (L - 1 - i)) & 1) != ((w >> (L - 1 - (i % d))) & 1)) ok = 0; if (ok) { rootL = d; break; } } (void)prim;
        char ws[8]; for (int i = 0; i < L; i++) ws[i] = '0' + ((w >> (L - 1 - i)) & 1); ws[L] = 0;
        for (int s0 = 0; s0 < 6; s0++) {
            /* right */
            int t[8]; for (int i = 0; i < L; i++) t[i] = ws[i] - '0'; int p = 0, s = s0, ok = 0, n = 0;
            while (n < 100) { if (p < 0) break; if (p >= L) { ok = (s == s0); break; } int x = t[p]; if (H[s][x]) break; t[p] = W[s][x]; p += D[s][x]; s = S[s][x]; n++; }
            if (ok && n > 0 && (rootL == L || n % (L / rootL) != 0 || 1)) { printf("RULE WR%c%s INDUCTION n\nP %c | %s^n\nQ %c ", 'A' + s0, ws, 'A' + s0, ws, 'A' + s0); for (int i = 0; i < L; i++) printf("%d", t[i]); printf("^n |\nBASE\nINDSTEP\nSTEP %d\nAPPLY WR%c%s\nEND\n", n, 'A' + s0, ws); }
            /* left with carried cell c */
            for (int c = 0; c < 2; c++) {
                int u[8]; for (int i = 0; i < L; i++) u[i] = ws[i] - '0'; u[L] = c; p = L; s = s0; ok = 0; n = 0;
                while (n < 100) { if (p < 0 || p > L) break; if (p == 0 && n > 0 && s == s0 && u[0] == c) { ok = 1; break; } int x = u[p]; if (H[s][x]) break; u[p] = W[s][x]; p += D[s][x]; s = S[s][x]; n++; }
                if (ok) { printf("RULE WL%c%s%d INDUCTION n\nP %c %s^n | %d\nQ %c | %d ", 'A' + s0, ws, c, 'A' + s0, ws, c, 'A' + s0, c); for (int i = 1; i <= L; i++) printf("%d", u[i]); printf("^n\nBASE\nINDSTEP\nSTEP %d\nAPPLY WL%c%s%d\nEND\n", n, 'A' + s0, ws, c); }
            }
        }
    }
}
