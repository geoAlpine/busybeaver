/* agAP_initchk.c (agent AP, 2026-12-19): check an INIT line with rule_check's OWN functions (rule_check.c included unchanged,
 * its main renamed, as agAJ_gen.c does): the configuration after t steps from the blank tape (runblank) is a member of the
 * form F[m:=M, n:=N] (member(), the test rule_check's INIT uses).  This is the INIT test only; it is not a PASS.
 *   ./_build/agAP_initchk SPEC FORMFILE t M N */
#define main rc_main
#include "rule_check.c"
#undef main
int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage\n"); return 2; }
    const char *spec = argv[1];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; } }
    static char buf[1 << 20]; FILE *fp = fopen(argv[2], "r"); if (!fp || !fgets(buf, sizeof buf, fp)) return 2; fclose(fp);
    buf[strcspn(buf, "\n")] = 0;
    Cf F; allowset = 1; if (!pform(buf, &F)) { printf("form: %s\n", why); return 1; }
    Ex A[NV]; memset(A, 0, sizeof A); A[1].k = atol(argv[4]); A[0].k = atol(argv[5]);
    Cf c; if (!runblank(atoll(argv[3]), &c)) { printf("FAIL %s\n", why); return 1; }
    Cf G = fsub(&F, A);
    if (!member(&c, &G, &F, 0)) { printf("NOT A MEMBER\n"); return 1; }
    printf("INIT OK: after %s steps from blank the configuration is in the form at m=%s n=%s\n", argv[3], argv[4], argv[5]); return 0;
}
