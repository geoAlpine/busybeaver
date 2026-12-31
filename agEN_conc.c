/* agEN_conc.c (agent EN): runs M (agEJ_rules.c included unchanged; FLAGS 4 = the pure 9 rules, 3 = SKIP+FRAMERUN)
 * and at every event of the pure system (I events inside MAC_II0 / after FRAMERUN are skipped) records the
 * membership of the whole R in L(F), L(B), 1.L(F), 1.L(B) of the NFA of agEN_nfa.h, keyed by L's top run (LAW lines),
 * and, for R in none of them, the context where the forward parse dies (DIE lines).
 * usage: agEN_conc A|B NEVMAX FLAGS PRINT ROOTMAX    (SIGTERM from timeout prints the tables so far) */
#define main ej_main
#include "agEJ_rules.c"
#undef main
typedef uint64_t u64;
#define MAXQ 64
static int NQ; static u64 D[MAXQ][2]; static u64 FLAG; static int qF, qB;
static int newq(void) { D[NQ][0] = D[NQ][1] = 0; return NQ++; }
static void tr(int a, int b, int c) { D[a][b] |= 1ULL << c; }
static void path(int from, const char *s, int to) { int cur = from; for (int i = 0; s[i]; i++) { int b = s[i] - '0'; int nx; if (!s[i + 1] && to >= 0) nx = to; else nx = newq(); tr(cur, b, nx); cur = nx; } if (to < 0) FLAG |= 1ULL << cur; }
#include "agEN_nfa.h"
static u64 pre1(u64 X, int b) { u64 r = 0; for (int q = 0; q < NQ; q++) if (D[q][b] & X) r |= 1ULL << q; return r; }
static u64 BLANKQ;
static u64 prerunq(u64 X, int b, ll l) { if (l > 40) l = 40 + (l - 40) % 3 + 3 * 0; for (ll i = 0; i < l; i++) X = pre1(X, b); return X; }
static ull jhist[64]; static ull nevc;
static int PRINT;
static ull nevc; static int PRINT;
/* minimal cell split: R = P . S with S accepted from F or B; P described as runs (bit,len) with the last possibly partial */
#define HS2 (1 << 16)
static char hkey2[HS2][80]; static ull hcnt2[HS2]; static int nkeys;
static void hadd2(const char *k) { unsigned h = 5381; for (const char *p = k; *p; p++) h = h * 33 + (unsigned char)*p; h &= HS2 - 1;
    while (hcnt2[h] && strcmp(hkey2[h], k)) h = (h + 1) & (HS2 - 1); if (!hcnt2[h]) { strncpy(hkey2[h], k, 79); nkeys++; } hcnt2[h]++; }
static u64 Qs[MAXR + 1];
static ll capl(ll l) { return l > 12 ? 12 + (l % 3) : l; }
static ll capl2(ll l) { return l >= 8 ? 8 + (l % 3) : l; }
/* membership pattern of R: bit0 R in L(F), bit1 L(B), bit2 L(J0F) = 1.Lang_F, bit3 L(J0B) */
static int mem(void) {
    u64 X = BLANKQ; for (int d = R.n - 1; d >= 0; d--) X = prerunq(X, sbit(&R, d), slen(&R, d));
    return (X >> qF & 1) | (X >> qB & 1) << 1 | (X >> qJF & 1) << 2 | (X >> qJB & 1) << 3;
}
/* incremental Q of the whole R: Qb[i] = Q(runs i, i-1, ..., 0) (stack index 0 = the bottom run) */
static u64 *Qb; static int *pb; static ll *pl; static int pn;
static int T8 = 8;
static int cl8(ll l) { if (l < T8) return (int)l; int r = (int)(l % 3); int v = T8; while (v % 3 != r) v++; return v; }
static u64 Qall(void) {
    int k = 0; int m = R.n < pn ? R.n : pn;
    while (k < m && R.b[k] == pb[k] && R.l[k] == pl[k]) k++;
    for (int i = k; i < R.n; i++) { Qb[i] = prerunq(i ? Qb[i - 1] : BLANKQ, R.b[i], R.l[i]); pb[i] = R.b[i]; pl[i] = R.l[i]; }
    pn = R.n;
    return R.n ? Qb[R.n - 1] : BLANKQ;
}
static ull law[2][16][16]; static ull lawb[16];
static int skipc; static ll gl_root2;
static void junk(void) {
    if (skipc) { skipc = 0; return; }   /* an I event inside MAC_II0 (accelerated split): not an event of the pure system */
    u64 X = Qall();
    int m = (X >> qF & 1) | (X >> qB & 1) << 1 | (X >> qJF & 1) << 2 | (X >> qJB & 1) << 3;
    if (m == 0) {   /* forward parse from START' and record where it dies */
        u64 Xf = (1ULL << qF) | (1ULL << qB) | (1ULL << qJ); int d;
        for (d = 0; d < R.n; d++) { u64 Y = Xf; for (ll t = 0; t < (slen(&R, d) > 40 ? 40 + slen(&R, d) % 3 : slen(&R, d)) && Y; t++) { u64 r = 0; for (int q = 0; q < NQ; q++) if (Y >> q & 1) r |= D[q][sbit(&R, d)]; Y = r; } if (!Y) break; Xf = Y; }
        char k[120]; int kl = 0; for (int e = d - 4; e <= d + 2; e++) { if (e < 0) continue; if (e >= R.n) { kl += snprintf(k + kl, 120 - kl, " $"); break; } kl += snprintf(k + kl, 120 - kl, "%s%c%lld", e == d ? " *" : " ", sbit(&R, e) ? 'a' : '.', slen(&R, e) > 20 ? 20 + slen(&R, e) % 3 : slen(&R, e)); }
        hadd2(k);
    }
    if (m == 0 && PRINT) { static int np; if (np++ < PRINT) { printf("MEM0 root=%lld ev=%llu R:", gl_root2, nevc); for (int d = 0; d < R.n && d < 24; d++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); printf(" (R.n=%d)\n   L top:", R.n); for (int e = 9; e >= 0; e--) printf(" %c%lld", sbit(&L, e) ? 'a' : '.', slen(&L, e)); printf("\n"); } }
    if (L.n == 0) { lawb[m]++; return; }
    law[sbit(&L, 0)][cl8(slen(&L, 0))][m]++;
}
#include <signal.h>
static ll gl_root;
static void dumpall(int sig) {
    printf("events=%llu root=%lld%s\n", nevc, gl_root, sig ? " (stopped by signal)" : "");
    for (int m = 0; m < 16; m++) if (lawb[m]) printf("LAW blank mem=%d n=%llu\n", m, lawb[m]);
    for (int b = 0; b < 2; b++) for (int v = 0; v < 16; v++) for (int m = 0; m < 16; m++) if (law[b][v][m]) printf("LAW %c%d mem=%d n=%llu\n", b ? 'a' : '.', v, m, law[b][v][m]);
    for (int h = 0; h < HS2; h++) if (hcnt2[h]) printf("DIE %llu %s\n", hcnt2[h], hkey2[h]);
    fflush(stdout); if (sig) _exit(0);
}
int main(int argc, char **argv) {
    signal(SIGTERM, dumpall);
    int B = argv[1][0] == 'B'; ull nevmax = strtoull(argv[2], 0, 10); FLAGS = atoi(argv[3]); PRINT = atoi(argv[4]); MODE = 9;
    build(); BLANKQ = FLAG; for (int it = 0; it < 64; it++) BLANKQ |= pre1(BLANKQ, 0);
    sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR);
    { const char *p = B ? INIT14 : INIT15; int bb[256]; ll ll_[256]; int k = 0;
      while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; ll_[k] = strtoll(p, (char **)&p, 10); k++; }
      for (int i = k - 1; i >= 0; i--) spush(&R, bb[i], ll_[i]); }
    ll root = B ? 32 : 30; ll rootmax = atoll(argv[5]);
    Qb = malloc(sizeof(u64) * MAXR); pb = malloc(sizeof(int) * MAXR); pl = malloc(sizeof(ll) * MAXR); pn = 0;
    for (nevc = 0; nevc < nevmax; nevc++) {
        junk();
        if (L.n == 0) { root++; gl_root = root; gl_root2 = root; if (root > rootmax) break; }
        if (sbit(&R, 0) == 0) {
            if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {
                ll k = slen(&R, 1);
                if (!(FLAGS & 4)) { if ((FLAGS & 2) && tryrun()) { skipc = 1; continue; } if (tryskip()) continue; }
                spop(&R, 0, 1); spop(&R, 1, k); if (R.n) spop(&R, 0, 1);
                spush(&L, 1, 3); spush(&L, 0, k - 1); continue;
            }
            doRA(); continue;
        }
        ll j, z; if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
        if (z == 1) { if (j) spop(&L, 1, j); spop(&L, 0, 1); spop(&L, 1, 1); spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, j + 2); continue; }
        if (z >= 3) { if (j) spop(&L, 1, j); if (z < INF) spop(&L, 0, 3); spop(&R, 1, 1);
            if ((FLAGS & 4) && L.n > 0) { spush(&L, 1, 3); spush(&L, 0, j + 1); continue; }
            spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); skipc = 1; continue; }
        doRB();
    }
    gl_root = root; dumpall(0);
    return 0;
}
