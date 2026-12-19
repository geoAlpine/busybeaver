/* agBX_u.c -- agent BX, 2026-12-20: agBT_u.c (unchanged otherwise) plus M2TAPE=1 (tape at an M2 birth), M2HIST=K (last K steps),
 *   M2PRE=1 (tape before the LW chain and its start), BCEN=1/2/3 (census of all births by n parity, S, chain type, and for a1/c1
 *   the parity of the chain length nch and the next three tokens), BPRE/BPRET/BPRES/BHIST (print starts of n-even births).
 * Original header: agBT_u.c -- agent BT, 2026-12-20: agBQ_u.c (agent BQ) plus M2-birth instrumentation:
 *   - at every M2 birth (n even, S_eff starts 111, i.e. R = T[c+6..] starts C(n-2)) it records n, the LW-chain length and
 *     start type (AGBH L1/L2: a1, b, c1, c2, c3, other; from a ring buffer of the last 2^21 steps), and R as greedy tokens;
 *   - every excursion of an M2 pair (right move from c+5 .. next left arrival at c+5) is logged; at the life end
 *     (head next on c) one line "M2 ..." is printed (M2PR=1) and the event signature is counted; WPR=1 also prints w.
 *   - SUMMARY gets M2 counts by chain type, by the return of the first (E1) excursion, and by event signature.
 * Header of agBQ_u.c:
 * agBQ_u.c -- agent BQ, 2026-12-20: agBO_u.c (agent BO) plus
 *   - per (Pi) birth: the token before every C(-1) in Z (counts C(0)C(-1), C(2)C(-1), H(x)C(-1), other; ZCTX=1 prints them);
 *   - chain mode (TR>1): the I''' membership of every HOME reached (k1>=1, at most one odd k_i, k1 odd => a>=2) -> EXIT lines;
 *     the membership of an arbitrary predicate set H is done in Python from HPR=1 lines ("H id a r k...").
 *   - LINE=1: one line per input line: id, odd count, #Cm1-Z, #C0C-1, bad, halt, exits.
 * Original header of agBO_u.c:
 * agBO_u.c -- agent BO, 2026-12-20. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Stress test of (U) and (S0): one HOME transition (or a chain) from arbitrary HOME(a,k,r), with EVERY pair life checked
 * in-line on the main run (no copies).  Own simulator, written from the machine table.
 *
 * Input (stdin), mode HOME (default): lines "a r k1 .. km"  (tape 1 (001)^a 01 [(001)^ki 0001]_i (0001)^r, state D two cells
 *   right of the last 1, as agAY_step / agBM_pi).  Runs to the first next HOME (agAY_step recogniser).  env TR = chained
 *   transitions per line (default 1), MAXST = step cap per transition.
 * Mode BIRTH (env BIRTH=1, for validation): lines "w" (0/1 word); tape ... 1 [0] 1 1 0 w then blank, state A at c; the run
 *   stops when the head first reaches c-1 or after MAXST steps.  Prints BAD/ok for that pair (and nested ones).
 *
 * In-line life check.  A birth (Lemma C (ii)) = A0 at c with T[c-1]=1, T[c+1..c+3]=110.  The pair at c is ACTIVE from its birth
 * until the head next stands on c (AGBA life end).  By N9 (a life is a function of w; head stays >= c+1) the main run during
 * that time IS the life.  An excursion of pair c = a right move from c+5; it closes at the next left move arriving at c+5.
 * P7/P9 = the excursion is started by E0 with T[c+1]=T[c+3]=T[c+4]=0.  BAD = a P7/P9 excursion closes in state B or D.
 * Active pairs are nested, kept on a stack; per-cell flags.
 * Also counted on the main run: Z-events (B/D reading 0 with T[h-3]=T[h-2]=1), P1 (A0/E0 reading 0 with T[h-5]T[h-4]=11,
 * T[h-2]=T[h-1]=0), P3 (E1 with T[h-4]T[h-3]=11), halts, caps.
 * At (Pi) births (n odd, S_eff starts 10) Z = tape after that 1 is tokenised (AGAD greedy tokens) and flagged:
 *   cls as agBM_pi (0..7); hasCm1 (C(-1) token in Z); hasHev (H(even)); bkpre (Z starts C(even) C(0) C(-1));
 *   bkbad (Z = C(e) C(0) C(-1) C(u1) C(u2) E1(0), e even, u1=u2 mod 2, u2 in {n-8,n-7}: AGBK's bad family).
 * env NPR = number of example lines, TRPR=1 per-transition line.
 * cc -O2 -o _build/agBQ_u agBQ_u.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* A0 1RB  A1 0LC  B0 1LA  B1 0RD  C0 1LB  C1 1LF  D0 0LA  D1 0RE  E0 1RD  E1 0RA  F0 1LD  F1 halt */
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char *T, *ACT, *OPN, *KND; static long CAPN;
#define HB (1<<21)
static unsigned char HSt[HB], HRd[HB]; static long HHd[HB];
static int *M2F; static long m2n; static long m2cap;
typedef struct { long c; int n, nch; char typ[4]; long long t; long id; char ev[400]; int ep; char R[600]; } m2rec;
static m2rec *M2R;
static long long alltype[8], m2type[8], m2e1[8], m2p79, m2bad, m2dng; static char sigs[256][200]; static long long sigc[256]; static int nsig;
static long *STK; static long nst;
static long K[1 << 20], nk, ha, hr;
static int home(long lo, long h) {
    if (T[h - 2] != 1 || T[h - 1] != 0) return 0;
    long x = lo; while (x < h && !T[x]) x++;
    if (x >= h) return 0;
    long a = 0; nk = 0; long run = 0; int phase = 0; long y = x;
    for (;;) {
        long z = y + 1; while (z < h && !T[z]) z++;
        if (z >= h) break;
        long g = z - y - 1; y = z;
        if (phase == 0) { if (g == 2) a++; else if (g == 1) phase = 1; else return 0; }
        else { if (g == 2) run++; else if (g == 3) { if (nk >= (1 << 20)) return 0; K[nk++] = run; run = 0; } else return 0; }
    }
    if (phase != 1 || run != 0 || nk == 0) return 0;
    hr = 0; while (nk > 1 && K[nk - 1] == 0) { nk--; hr++; }
    ha = a; return 1;
}
/* greedy tokens of T[p..last], run-length compressed, into out */
static void toks(long p, long last, char *out, int maxo) {
    int o = 0; out[0] = 0; char prev[32] = ""; int rep = 0; char cur[32];
    if (p > last) { snprintf(out, maxo, "blank"); return; }
    for (;;) {
        long x = 0, q = p; int end = 0;
        while (q + 2 <= last && T[q] == 0 && T[q + 1] == 1 && T[q + 2] == 1) { x++; q += 3; }
        if (q > last) { snprintf(cur, 32, "E0(%ld)", x); end = 1; }
        else if (T[q] == 0 && T[q + 1] == 1 && q + 1 == last) { snprintf(cur, 32, "E1(%ld)", x); end = 1; }
        else if (T[q] == 1) { snprintf(cur, 32, "C(%ld)", x - 1); p = q + 1; }
        else { snprintf(cur, 32, "H(%ld)", x); p = q + 1; }
        if (rep && strcmp(cur, prev) == 0) rep++;
        else { if (rep && o < maxo - 48) o += sprintf(out + o, rep > 1 ? "%s^%d " : "%s ", prev, rep); strcpy(prev, cur); rep = 1; }
        if (end) break;
    }
    if (rep && o < maxo - 48) o += sprintf(out + o, rep > 1 ? "%s^%d" : "%s", prev, rep);
}
static const char *TYPN[8] = {"a1","b","c1","c2","c3","oth","a?",""};
static int chaintype(long long t, long c, int *nch) {
    /* step t is the A0 at c; ring entry (t-k)&(HB-1) holds step t-k */
    int nb = 0;
    for (;;) { long long b = t - 3LL * nb; if (b - 3 < 1 || 3LL * nb + 3 >= HB - 8) break;
        int i1 = (b - 1) & (HB - 1), i2 = (b - 2) & (HB - 1), i3 = (b - 3) & (HB - 1); long y = c + 3 * nb;
        if (HSt[i1] == 1 && HRd[i1] == 0 && HHd[i1] == y + 1 && HSt[i2] == 2 && HRd[i2] == 0 && HHd[i2] == y + 2 && HSt[i3] == 0 && HRd[i3] == 1 && HHd[i3] == y + 3) nb++;
        else break; }
    *nch = nb; long x = c + 3 * nb; long long s = t - 3LL * nb - 1; if (s < 1) return 5;
    int i = s & (HB - 1);
    if (HSt[i] == 1 && HRd[i] == 0 && HHd[i] == x + 1) { int j = (s - 1) & (HB - 1), k = (s - 2) & (HB - 1);
        if (HSt[j] == 0 && HRd[j] == 0 && HHd[j] == x && HSt[k] == 4 && HRd[k] == 1 && HHd[k] == x - 1) return 0;
        return 6; }
    if (HSt[i] == 3 && HRd[i] == 0 && HHd[i] == x + 1) return 1;
    if (HSt[i] == 4 && HRd[i] == 1 && HHd[i] == x - 1) { int k = (s - 2) & (HB - 1);
        if (HSt[k] == 4 && HRd[k] == 0 && HHd[k] == x - 3) return 2;
        if (HSt[k] == 1 && HRd[k] == 1 && HHd[k] == x - 3) return 3;
        if (HSt[k] == 5 && HRd[k] == 0 && HHd[k] == x - 1) return 4; }
    return 5;
}
static void m2end(long c) {
    int r = M2F[c] - 1; M2F[c] = 0; if (r < 0) return; m2rec *R = &M2R[r];
    int i; for (i = 0; i < nsig; i++) if (!strcmp(sigs[i], R->ev)) break;
    if (i == nsig && nsig < 255) { strncpy(sigs[nsig], R->ev, 199); nsig++; }
    if (i < 256) sigc[i]++;
    if (getenv("M2PR")) printf("M2 id=%ld t=%lld n=%d nch=%d typ=%s R=%s ev=%s\n", R->id, R->t, R->n, R->nch, R->typ, R->R, R->ev);
    if (r == m2n - 1) m2n--;
}
/* tokenise Z from p to last; fill flags */
static int zflags(long p, long last, int n, char *out, int maxo, int *hasCm1, int *hasHev, int *bkpre, int *bkbad) {
    int o = 0; out[0] = 0; *hasCm1 = *hasHev = *bkpre = *bkbad = 0;
    long tv[8]; int tt[8]; int ntok = 0, allc0 = 1, inC = 1, inL = 1, prevH = 0; long firstc = -9; int endt = -1; long endx = 0;
    if (p > last) { snprintf(out, maxo, "blank"); return 0; }
    for (;;) {
        long x = 0, q = p; while (q + 2 <= last && T[q] == 0 && T[q + 1] == 1 && T[q + 2] == 1) { x++; q += 3; }
        if (q > last) { endt = 0; endx = x; if (o < maxo - 40) o += sprintf(out + o, "E0(%ld)", x); if (ntok < 8) { tt[ntok] = 3; tv[ntok] = x; } break; }
        if (T[q] == 0 && T[q + 1] == 1 && q + 1 == last) { endt = 1; endx = x; if (o < maxo - 40) o += sprintf(out + o, "E1(%ld)", x); if (ntok < 8) { tt[ntok] = 2; tv[ntok] = x; } break; }
        if (T[q] == 1) { long y = x - 1; if (o < maxo - 40) o += sprintf(out + o, "C(%ld) ", y);
            if (ntok < 8) { tt[ntok] = 0; tv[ntok] = y; }
            if (y < 0) { inC = 0; inL = 0; *hasCm1 = 1; } if (y != 0) allc0 = 0; if (ntok == 0) firstc = y; prevH = 0; p = q + 1; }
        else { if (o < maxo - 40) o += sprintf(out + o, "H(%ld) ", x); if (ntok < 8) { tt[ntok] = 1; tv[ntok] = x; }
            inC = 0; allc0 = 0; if (x % 2 == 0) *hasHev = 1; if (x % 2 == 0 || prevH) inL = 0; prevH = 1; firstc = -99; p = q + 1; }
        ntok++;
    }
    if (ntok >= 3 && tt[0] == 0 && tv[0] >= 0 && tv[0] % 2 == 0 && tt[1] == 0 && tv[1] == 0 && tt[2] == 0 && tv[2] == -1) {
        *bkpre = 1;
        if (ntok == 5 && tt[3] == 0 && tt[4] == 0 && tt[5] == 2 && tv[5] == 0 && tv[3] >= 0 && tv[4] >= 0 && (tv[3] - tv[4]) % 2 == 0
            && (tv[4] == n - 8 || tv[4] == n - 7)) *bkbad = 1;
    }
    int endE10 = (endt == 1 && endx == 0);
    if (endt == 0 || !endE10) { inC = 0; inL = 0; }
    if (endE10 && ntok == 0) return 1;
    if (endE10 && allc0) return 2;
    if (endE10 && ntok == 1 && firstc >= 2 && firstc % 2 == 0) return 3;
    if (inC) return 5;
    if (inL) return 6;
    return 7;
}
static long long nbirth, npi, nm2, nbad, nZ, nP1, nP3, nhalt, ncap, ntr, totst, ncls[8], nCm1, nHev, nbkpre, nbkbad, nP79;
static long long maxdepth; static int NPR, nprt;
static long long nprevC0, nprevC2, nprevCev, nprevCodd, nprevH, nprevHodd, nprevM1, nprevNone, nexit, nhomes; static long long lC0m1, lCm1, lbad0, lOth, lBk;
/* scan Z for C(-1) contexts */
static void zctx(long p, long last, long id, int n) {
    int pt = -1; long pv = 0; long q;
    while (p <= last) {
        long x = 0; q = p; while (q + 2 <= last && T[q] == 0 && T[q + 1] == 1 && T[q + 2] == 1) { x++; q += 3; }
        if (q > last) break;
        if (T[q] == 0 && T[q + 1] == 1 && q + 1 == last) break;
        if (T[q] == 1) { long y = x - 1;
            if (y == -1) { lCm1++;
                if (pt < 0) nprevNone++; else if (pt == 0) { if (pv == 0) { nprevC0++; lC0m1++; } else if (pv == 2) nprevC2++; else if (pv == -1) nprevM1++; else if (pv % 2 == 0) nprevCev++; else nprevCodd++; }
                else { if (pv % 2) nprevHodd++; else nprevH++; }
                if (!((pt == 0 || pt == 1) && pv == 2)) lOth++;
                if (getenv("ZCTX")) printf("CTX id=%ld n=%d prev=%c(%ld)\n", id, n, pt < 0 ? '-' : pt == 0 ? 'C' : 'H', pv); }
            pt = 0; pv = y; p = q + 1; }
        else { pt = 1; pv = x; p = q + 1; }
    }
}
static char keys[4000][200]; static long long kcnt[4000]; static int nkey;
static long curid; static int bcen, bpre, bpret, bpren, bhist; static long long bcnt[2][8][8], bn[64][8];
static int run(long h, int st, long lo, long hi, int birthmode, long cstop) {
    long long t; int res = 0; nst = 0; static long long maxst = -1; if (maxst < 0) maxst = atoll(getenv("MAXST") ? getenv("MAXST") : "2000000000");
    for (t = 1; t <= maxst; t++) {
        int b = T[h];
        { int hi_ = t & (HB - 1); HSt[hi_] = st; HRd[hi_] = b; HHd[hi_] = h; }
        /* events on the main run */
        if ((st == 1 || st == 3) && b == 0 && T[h - 3] == 1 && T[h - 2] == 1) nZ++;
        if ((st == 0 || st == 4) && b == 0 && T[h - 5] == 1 && T[h - 4] == 1 && T[h - 2] == 0 && T[h - 1] == 0) nP1++;
        if (st == 4 && b == 1 && T[h - 4] == 1 && T[h - 3] == 1) nP3++;
        if (st == 0 && b == 0 && T[h - 1] == 1 && T[h + 1] == 1 && T[h + 2] == 1 && T[h + 3] == 0) {
            long c = h; nbirth++;
            if (getenv("ALLTYPE")) { int nc_; alltype[chaintype(t, c, &nc_)]++; }
            if (ACT[c]) { fprintf(stderr, "birth at active cell?\n"); }
            ACT[c] = 1; OPN[c] = 0; STK[nst++] = c; if (nst > maxdepth) maxdepth = nst;
            long p = c + 4; int m = 0; while (T[p] == 1 && T[p + 1] == 1 && T[p + 2] == 0) { m++; p += 3; }
            int nn = m + 1; long last = hi + 2; while (last > c && !T[last]) last--;
            if (bcen) { int ty_ = 7, nc__; if (bcen > 1) ty_ = chaintype(t, c, &nc__); int sb = T[p] * 4 + T[p + 1] * 2 + T[p + 2]; bcnt[nn % 2][sb][ty_]++; if (nn < 64) bn[nn][sb]++;
                if (bcen > 2 && (ty_ == 0 || ty_ == 2)) { long x = c + 3L * nc__; char key[200]; int o;
                    /* pre-start cells: a1: T[x]=0,T[x+1]=0 (tokens from x); c1: tokens from x+1 */
                    long q0; unsigned char sv0 = T[x], sv1 = T[x + 1];
                    if (ty_ == 0) { T[x] = 0; T[x + 1] = 0; q0 = x; } else q0 = x + 1;
                    o = sprintf(key, "%s nch%s n%s S%d%d%d |", TYPN[ty_], nc__ % 2 ? "odd" : "ev", nn % 2 ? "odd" : "ev", sb >> 2, (sb >> 1) & 1, sb & 1);
                    long q = q0; for (int k2 = 0; k2 < 3; k2++) { long xx = 0; while (q + 2 <= last + 3 && T[q] == 0 && T[q + 1] == 1 && T[q + 2] == 1) { xx++; q += 3; }
                        if (q > last) { o += sprintf(key + o, " E0%s", xx == 0 ? "(0)" : xx % 2 ? "o" : "e"); break; }
                        if (T[q] == 0 && T[q + 1] == 1 && q + 1 == last) { o += sprintf(key + o, " E1%s", xx == 0 ? "(0)" : xx % 2 ? "o" : "e"); break; }
                        if (T[q] == 1) { o += sprintf(key + o, " C%s", xx == 0 ? "(-1)" : xx == 1 ? "(0)" : (xx - 1) % 2 ? "o" : "e"); q++; }
                        else { o += sprintf(key + o, " H%s", xx == 0 ? "(0)" : xx % 2 ? "o" : "e"); q++; } }
                    T[x] = sv0; T[x + 1] = sv1;
                    int f = -1; for (int u = 0; u < nkey; u++) if (!strcmp(keys[u], key)) { f = u; break; }
                    if (f < 0 && nkey < 4000) { f = nkey++; strcpy(keys[f], key); } if (f >= 0) kcnt[f]++; }
                if (bpre && nn % 2 == 0 && ty_ == bpret && bpren < bpre && (!getenv("BPRES") || sb == atoi(getenv("BPRES")))) { bpren++; long x = c + 3L * nc__; static unsigned char W[1 << 16]; long a0 = c - 60, a1 = x + 90;
                    for (long u = a0; u <= a1; u++) W[u - a0] = T[u];
                    for (long b = 0; b < nc__; b++) { W[c + 1 + 3 * b - a0] = 0; W[c + 2 + 3 * b - a0] = 0; W[c + 3 + 3 * b - a0] = 1; }
                    if (ty_ == 0) { W[x - 1 - a0] = 1; W[x - a0] = 0; W[x + 1 - a0] = 0; }
                    printf("BPRE id=%ld t=%lld n=%d nch=%d S=%d: ", curid, t, nn, nc__, sb); for (long u = a0; u <= a1; u++) { if (u == c) printf("[c]"); if (u == x) printf("[x]"); putchar('0' + W[u - a0]); } printf("\n");
                    if (bhist) { printf("BHIST:"); for (long long u = t - bhist; u <= t; u++) { int ii = u & (HB - 1); printf(" %c%d@%ld", "ABCDEF"[HSt[ii]], HRd[ii], HHd[ii] - c); } printf("\n"); } } }
            if (nn % 2 == 1 && T[p] == 1 && T[p + 1] == 0) {
                char zs[700]; int a1, a2, a3, a4; npi++;
                int zc = zflags(p + 1, last, nn, zs, 700, &a1, &a2, &a3, &a4);
                if (a1) zctx(p + 1, last, curid, nn);
                ncls[zc]++; nCm1 += a1; lBk += a3; nHev += a2; nbkpre += a3; nbkbad += a4;
                if (getenv("ALLPI")) printf("Z %ld %d %d %s\n", curid, nn, zc, zs);
                if ((zc >= 5 || a1 || a3) && nprt < NPR) { nprt++; printf("PI id=%ld t=%lld n=%d cls=%d Cm1=%d Hev=%d bkpre=%d bkbad=%d Z=%s\n", curid, t, nn, zc, a1, a2, a3, a4, zs);  if (getenv("TAPE")) { printf("  tape: "); for (long u = lo; u <= last; u++) { if (u == c) putchar('['); putchar('0' + T[u]); if (u == c) putchar(']'); } printf("\n"); } }
            } else if (nn % 2 == 0 && T[p] == 1 && T[p + 1] == 1 && T[p + 2] == 1) { nm2++;
                if (m2n >= m2cap) { m2cap = m2cap ? 2 * m2cap : 1024; M2R = realloc(M2R, sizeof(m2rec) * m2cap); }
                m2rec *R = &M2R[m2n]; M2F[c] = ++m2n; R->c = c; R->n = nn; R->t = t; R->id = curid; R->ep = 0; R->ev[0] = 0;
                int ty = chaintype(t, c, &R->nch); m2type[ty]++; strcpy(R->typ, TYPN[ty]);
                toks(c + 6, last, R->R, 600);
                if (getenv("M2HIST")) { int K = atoi(getenv("M2HIST")); printf("M2HIST id=%ld:", curid); for (long long u = t - K; u <= t; u++) { if (u < 1) continue; int ii = u & (HB - 1); printf(" %c%d@%ld", "ABCDEF"[HSt[ii]], HRd[ii], HHd[ii] - c); } printf("\n"); }
                if (getenv("M2PRE")) { /* tape before the chain and its start (a1: E1@x-1 A0@x B0@x+1; c1: E0@x-3 D1@x-2 E1@x-1) */
                    long x = c + 3L * R->nch; static unsigned char W[1 << 16]; long a0 = c - 60, a1 = x + 120; if (a1 - a0 > 60000) a1 = a0 + 60000;
                    for (long u = a0; u <= a1; u++) W[u - a0] = T[u];
                    for (long b = 0; b < R->nch; b++) { W[c + 1 + 3 * b - a0] = 0; W[c + 2 + 3 * b - a0] = 0; W[c + 3 + 3 * b - a0] = 1; }
                    if (ty == 0) { W[x - 1 - a0] = 1; W[x - a0] = 0; W[x + 1 - a0] = 0; }
                    else if (ty == 2) { W[x - 3 - a0] = 0; W[x - 2 - a0] = 1; W[x - 1 - a0] = 1; W[x - a0] = 1; }
                    printf("M2PRE id=%ld n=%d typ=%s: ", curid, nn, TYPN[ty]); for (long u = a0; u <= a1; u++) { if (u == c) printf("[c]"); if (u == x) printf("[x]"); putchar('0' + W[u - a0]); } printf("\n"); }
                if (getenv("M2TAPE")) { printf("M2TAPE id=%ld n=%d lo=%ld c=%ld: ", curid, nn, lo, c); for (long u = lo; u <= last; u++) { if (u == c) printf("[c]"); if (u == c+4) printf("[w]"); if (u == c+6) printf("[R]"); putchar('0' + T[u]); } printf("\n"); }
                if (getenv("WPR")) { printf("W2 id=%ld n=%d ", curid, nn); for (long u = c + 4; u <= last; u++) putchar('0' + T[u]); printf("\n"); }
            }
        }
        int nx = NX[st][b]; if (nx < 0) { res = 1; break; }
        int mv = MV[st][b];
        if (mv > 0 && ACT[h - 5]) { long c = h - 5; OPN[c] = 1; KND[c] = (st == 4 && b == 0 && !T[c + 1] && !T[c + 3] && !T[c + 4]); if (KND[c]) nP79++;
            if (M2F[c]) { m2rec *R = &M2R[M2F[c] - 1]; if (R->ep < 360) R->ep += sprintf(R->ev + R->ep, "%s%c%d:%d%d%d%d", R->ep ? "," : "", "ABCDEF"[st], b, T[c+1], T[c+2], T[c+3], T[c+4]);
                if (KND[c]) m2p79++; } }
        T[h] = WR[st][b]; h += mv; st = nx;
        if (mv < 0) {
            while (nst && STK[nst - 1] >= h) { long c = STK[--nst]; ACT[c] = 0; OPN[c] = 0; if (M2F[c]) m2end(c); }
            if (ACT[h - 5] && OPN[h - 5]) { long c = h - 5; OPN[c] = 0;
                if (M2F[c]) { m2rec *R = &M2R[M2F[c] - 1]; if (R->ep < 390) R->ep += sprintf(R->ev + R->ep, ">%c", "ABCDEF"[st]);
                    if (R->ep <= 13) m2e1[st]++; if (KND[c] && (st == 1 || st == 3)) m2bad++; }
                if (KND[c] && (st == 1 || st == 3)) { nbad++; if (nprt < NPR) { nprt++; printf("BAD id=%ld t=%lld c=%ld ret=%c\n", curid, t, c, "ABCDEF"[st]); } } }
        }
        if (h < lo) lo = h;
        if (h < 16 || h > CAPN - 16) { res = 3; break; }
        if (birthmode) { if (h == cstop) { res = 4; break; } continue; }
        if (h > hi) { hi = h; if (st == 3 && home(lo, h)) { res = 2; break; } }
    }
    while (nst) { long c = STK[--nst]; ACT[c] = 0; OPN[c] = 0; if (M2F[c]) { m2rec *R = &M2R[M2F[c] - 1]; if (R->ep < 380) R->ep += sprintf(R->ev + R->ep, "|open"); m2end(c); } }
    totst += t;
    if (res == 1) { nhalt++; printf("HALT id=%ld t=%lld\n", curid, t); }
    else if (res == 2) ntr++; else if (res != 4) { ncap++; printf("CAP id=%ld res=%d t=%lld\n", curid, res, t); }
    if (getenv("TRPR")) printf("TR %ld res=%d t=%lld\n", curid, res, t);
    return res;
}
static void ensure(long need) {
    if (need > CAPN) { free(T); free(ACT); free(OPN); free(KND); free(STK); free(M2F); CAPN = need;
        T = malloc(CAPN); ACT = calloc(CAPN, 1); OPN = calloc(CAPN, 1); KND = calloc(CAPN, 1); STK = malloc(sizeof(long) * CAPN); M2F = calloc(CAPN, sizeof(int)); }
    memset(T, 0, CAPN);
}
static int one(long a, long *k, long n, long r) {
    long len = 4 + 3 * a + 2; for (long i = 0; i < n; i++) len += 3 * k[i] + 4; len += 4 * r;
    ensure(8 * len + 1000000);
    long x = CAPN / 2; long lo = x; T[x++] = 1;
    for (long u = 0; u < a; u++) { x += 2; T[x++] = 1; }
    x += 1; T[x++] = 1;
    for (long i = 0; i < n; i++) { for (long u = 0; u < k[i]; u++) { x += 2; T[x++] = 1; } x += 3; T[x++] = 1; }
    for (long i = 0; i < r; i++) { x += 3; T[x++] = 1; }
    long h = x + 1;
    return run(h, 3, lo, h, 0, 0);
}
int main(void) {
    NPR = getenv("NPR") ? atoi(getenv("NPR")) : 40; bcen = getenv("BCEN") ? atoi(getenv("BCEN")) : 0; bpre = getenv("BPRE") ? atoi(getenv("BPRE")) : 0; bpret = getenv("BPRET") ? atoi(getenv("BPRET")) : 0; bhist = getenv("BHIST") ? atoi(getenv("BHIST")) : 0;
    long TR = getenv("TR") ? atol(getenv("TR")) : 1;
    CAPN = 0; T = 0; ensure(1 << 22);
    static long k[1 << 20]; static char buf[1 << 22];
    if (getenv("BIRTH")) {
        while (fgets(buf, sizeof buf, stdin)) { long L = 0; while (buf[L] == '0' || buf[L] == '1') L++;
            ensure(16 * L + 4000000); long c = CAPN / 4;
            T[c - 1] = 1; T[c] = 0; T[c + 1] = 1; T[c + 2] = 1; T[c + 3] = 0; for (long i = 0; i < L; i++) T[c + 4 + i] = buf[i] - '0';
            long long b0 = nbad; run(c, 0, c - 1, c + 4 + L, 1, c - 1); printf("%s %ld\n", nbad > b0 ? "BAD" : "ok", curid); curid++; }
        return 0;
    }
    while (fgets(buf, sizeof buf, stdin)) { char *s = buf, *e; long a = strtol(s, &e, 10); if (e == s) continue; s = e;
        long r = strtol(s, &e, 10); if (e == s) continue; s = e; long n = 0;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; k[n++] = v; s = e; }
        int nodd0 = 0; for (long i = 0; i < n; i++) nodd0 += k[i] & 1;
        lC0m1 = lCm1 = lOth = lBk = 0; lbad0 = nbad; long long h0 = nhalt; int lex = 0;
        for (long it = 0; it < TR && n; it++) { if (one(a, k, n, r) != 2 || nk > (1 << 18)) break;
            a = ha; r = hr; n = nk; memcpy(k, K, nk * sizeof(long)); nhomes++;
            int nod = 0; for (long i = 0; i < n; i++) nod += k[i] & 1;
            int in3 = (k[0] >= 1 && nod <= 1 && (!(k[0] & 1) || a >= 2));
            if (getenv("HPR")) { printf("H %ld %ld %ld %ld", curid, it, a, r); for (long i = 0; i < n; i++) printf(" %ld", k[i]); printf("\n"); }
            if (!in3) { nexit++; lex++; if (getenv("EXPR") || nexit <= 20) { printf("EXIT id=%ld it=%ld HOME(%ld,[", curid, it, a); for (long i = 0; i < n && i < 40; i++) printf(i ? ",%ld" : "%ld", k[i]); printf("%s],%ld)\n", n > 40 ? ",..." : "", r); } } }
        if (getenv("LINE")) printf("LINE %ld odd=%d cm1=%lld oth=%lld bkpre=%lld c0m1=%lld bad=%lld halt=%lld exit=%d\n", curid, nodd0, lCm1, lOth, lBk, lC0m1, nbad - lbad0, nhalt - h0, lex);
        curid++; }
    if (bcen) { for (int a = 0; a < 2; a++) for (int b = 0; b < 8; b++) for (int c2 = 0; c2 < 8; c2++) if (bcnt[a][b][c2]) printf("BCEN n%s S=%d%d%d typ=%s %lld\n", a ? "odd" : "even", b >> 2, (b >> 1) & 1, b & 1, TYPN[c2], bcnt[a][b][c2]);
        for (int u = 0; u < nkey; u++) printf("BKEY %lld %s\n", kcnt[u], keys[u]);
        for (int a = 1; a < 64; a++) for (int b = 0; b < 8; b++) if (bn[a][b]) printf("BN n=%d S=%d%d%d %lld\n", a, b >> 2, (b >> 1) & 1, b & 1, bn[a][b]); }
    printf("SUMMARY lines=%ld transitions=%lld halts=%lld caps=%lld steps=%lld\n", curid, ntr, nhalt, ncap, totst);
    printf("  births=%lld (Pi)=%lld M2=%lld P7/P9 excursions=%lld BAD=%lld maxdepth=%lld\n", nbirth, npi, nm2, nP79, nbad, maxdepth);
    printf("  Z-events=%lld P1=%lld P3=%lld\n", nZ, nP1, nP3);
    printf("  all births by chain type:"); for (int i = 0; i < 7; i++) printf(" %s:%lld", TYPN[i], alltype[i]);
    printf("\n  M2 births by chain type:"); for (int i = 0; i < 7; i++) printf(" %s:%lld", TYPN[i], m2type[i]);
    printf("\n  M2 first-excursion return: A:%lld B:%lld C:%lld D:%lld E:%lld F:%lld;  M2 P7/P9 excursions=%lld M2 BAD=%lld\n", m2e1[0], m2e1[1], m2e1[2], m2e1[3], m2e1[4], m2e1[5], m2p79, m2bad);
    for (int i = 0; i < nsig; i++) printf("  M2SIG %lld %s\n", sigc[i], sigs[i]);
    printf("  Pi Z classes:"); for (int i = 0; i < 8; i++) printf(" %d:%lld", i, ncls[i]);
    printf("\n  C(-1) contexts: after C(0)=%lld C(2)=%lld C(even>=4)=%lld C(odd)=%lld C(-1)=%lld H(even)=%lld H(odd)=%lld none=%lld;  HOMEs reached=%lld exits from I'''=%lld", nprevC0, nprevC2, nprevCev, nprevCodd, nprevM1, nprevH, nprevHodd, nprevNone, nhomes, nexit);
    printf("\n  Pi Z with C(-1)=%lld H(even)=%lld prefix C(e)C(0)C(-1)=%lld BK-bad shape=%lld\n", nCm1, nHev, nbkpre, nbkbad);
    return 0;
}
