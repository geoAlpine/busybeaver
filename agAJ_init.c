/* agAJ_init.c (agent AJ, 2026-12-19): plain simulation of machine #9 from the blank tape; whenever no 1 is left of the head,
 * test whether the tape (head first, trailing blanks dropped) equals a template T(x, y) = s0[:iu] uw^x s0[iu:iv] vw^y s0[iv:]
 * (lines of `agAJ_gen --tplinfo`: name s0 iu iv uw vw; s0 starts with "[S]" = the head state).  Prints every match up to MAX.
 *   ./_build/agAJ_init TPLINFO MAXSTEPS [MAXMATCH]
 * This only FINDS the step count; rule_check's INIT line re-runs the machine itself and checks the configuration. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC = "1RB0RE_1LC0LB_1RD0LB_1RF0LA_1RC---_0RA0LD";
typedef struct { char name[8]; char *s0, *uw, *vw; int iu, iv, lu, lv, st, l0; } Tpl;
static Tpl tp[8]; static int nt;
#define SPAN (1L << 26)
static unsigned char *tape;
int main(int argc, char **argv) {
    int W[6][2], D[6][2], N[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) { const char *f = SPEC + 7 * s + 3 * b; H[s][b] = f[0] == '-'; W[s][b] = f[0] - '0'; D[s][b] = f[1] == 'R' ? 1 : -1; N[s][b] = f[2] - 'A'; }
    FILE *f = fopen(argv[1], "r"); static char line[1 << 22];
    while (fgets(line, sizeof line, f)) { Tpl *t = &tp[nt]; char *a = strtok(line, " \n"), *s0 = strtok(0, " \n"), *iu = strtok(0, " \n"), *iv = strtok(0, " \n"), *uw = strtok(0, " \n"), *vw = strtok(0, " \n");
        if (!vw) continue; strcpy(t->name, a); t->st = s0[1] - 'A'; t->s0 = strdup(s0 + 3); t->iu = atoi(iu) - 3; t->iv = atoi(iv) - 3; t->uw = strdup(uw); t->vw = strdup(vw);
        t->lu = strlen(uw); t->lv = strlen(vw); t->l0 = strlen(t->s0); nt++; }
    double maxs = atof(argv[2]); long maxm = argc > 3 ? atol(argv[3]) : 1;
    tape = calloc(2 * SPAN, 1); long p = SPAN, hi = SPAN; int st = 0; long left1 = 0; long long t = 0; long nm = 0;
    for (; t < (long long)maxs; t++) {
        if (left1 == 0) {
            for (int k = 0; k < nt; k++) { Tpl *T = &tp[k]; if (T->st != st) continue;
                long q = p; int ok = 1;
                for (int i = 0; i < T->iu && ok; i++) if (tape[q + i] != T->s0[i] - '0') ok = 0;
                if (!ok) continue; q += T->iu;
                long x = 0; for (;;) { int m = 1; for (int i = 0; i < T->lu; i++) if (tape[q + i] != T->uw[i] - '0') { m = 0; break; } if (!m) break; q += T->lu; x++; }
                for (long xx = x; xx >= 0 && xx >= x - 3; xx--) {
                    long q1 = p + T->iu + xx * T->lu; int ok2 = 1;
                    for (int i = T->iu; i < T->iv && ok2; i++) if (tape[q1 + i - T->iu] != T->s0[i] - '0') ok2 = 0;
                    if (!ok2) continue; q1 += T->iv - T->iu;
                    long y = 0, q2 = q1; for (;;) { int m = 1; for (int i = 0; i < T->lv; i++) if (tape[q2 + i] != T->vw[i] - '0') { m = 0; break; } if (!m) break; q2 += T->lv; y++; }
                    for (long yy = y; yy >= 0 && yy >= y - 3; yy--) {
                        long q3 = q1 + yy * T->lv; int ok3 = 1;
                        for (int i = T->iv; i < T->l0 && ok3; i++) if (tape[q3 + i - T->iv] != T->s0[i] - '0') ok3 = 0;
                        if (!ok3) continue; q3 += T->l0 - T->iv;
                        for (long r = q3; r <= hi && ok3; r++) if (tape[r]) ok3 = 0;
                        if (ok3) { printf("MATCH t=%lld template %s x=%ld y=%ld\n", t, T->name, xx, yy); fflush(stdout); if (++nm >= maxm) return 0; goto next; }
                    }
                }
            }
        }
        next:;
        int b = tape[p]; if (H[st][b]) { printf("HALT t=%lld\n", t); return 0; }
        tape[p] = W[st][b];
        if (D[st][b] > 0) { left1 += tape[p]; p++; } else { p--; left1 -= tape[p]; }
        st = N[st][b]; if (p > hi) hi = p;
        if (p < 2 || p > 2 * SPAN - 2) { printf("SPAN\n"); return 1; }
    }
    printf("END t=%lld\n", t); return 0;
}
