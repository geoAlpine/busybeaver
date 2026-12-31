/* agEV_m06v.c (agent EV, 2026-12-31): copy of agEL_m06.c with env DUMPE=k (full-tape dump every k-th event) and VIOL=1 (run-parity census of the right side at TURN landings).
 * Original header: agEL_m06.c (agent EL, 2026-12-31): the sweep system M06 of agEL_m06.rule, executed rule by rule.
 * No Turing-machine transition table and no TM step: the program only applies the 19 certified rules (P -> Q cell rewrites
 * with the step counts of their rule_check proofs).  It starts from the right-hand side of rule INIT.
 * State: a cell array, the head, and the event kind (E reading 0, or D).
 * Usage: agEL_m06 MAXT CKALL CKEVERY [STARTS]
 *   runs until time > MAXT or X06; prints "CK t hash rule" (agEF_chk format, hash as agEF_acc/agEF_chk) for every event with
 *   t <= CKALL, then for every CKEVERY-th event; STARTS=1 prints the front STARTs (END with first run 4/6/8, hi-f > 12).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ];
static int H, ST, lo, hi;           /* ST: 'E' or 'D' */
static uint64_t T;
enum { R_CAS, R_BNC, R_END, R_CH0, R_CH1, R_DR, R_ZIG, R_TURN, NR };
static const char *RN[NR] = { "CAS", "BNC", "END", "CH0", "CH1", "DR", "ZIG", "TURN" };
static long DUMPE; static long vh[2][3][80][80], nturn; static uint64_t cnt[NR], stp[NR], endv[4]; static int LOG;
static uint64_t hash_tape(void) {
  uint64_t h = 1469598103934665603ULL; int a = lo - 5, e = hi + 5;
  while (a < e && !tp[a]) a++;
  while (e > a && !tp[e]) e--;
  h ^= (uint64_t)(a - ORG) + 1000000; h *= 1099511628211ULL;
  for (int y = a; y <= e; y++) { h ^= tp[y]; h *= 1099511628211ULL; }
  h ^= (uint64_t)(H - ORG) + 7777777; h *= 1099511628211ULL;
  h ^= (uint64_t)(ST == 'E' ? 4 : 3); h *= 1099511628211ULL;   /* state index A0 B1 C2 D3 E4 F5 */
  return h; }
static void wr(int y, int v) { tp[y] = v; if (y < lo) lo = y; if (y > hi) hi = y; }
static void die(const char *m) { printf("ABORT %s t=%llu\n", m, (unsigned long long)T); exit(3); }
int main(int argc, char **argv) {
  uint64_t MAXT = strtoull(argv[1], 0, 10), CKALL = strtoull(argv[2], 0, 10); long CKEVERY = atol(argv[3]);
  int STARTS = argc > 4 ? atoi(argv[4]) : 0; LOG = getenv("LOG") != 0; DUMPE = getenv("DUMPE") ? atol(getenv("DUMPE")) : 0;
  /* INIT: P A $ | $  ->  Q E $ 1 1 | $ , 7 steps (head at cell 1, cells -1, 0 = 1 1) */
  lo = hi = ORG; wr(ORG - 1, 1); wr(ORG, 1); H = ORG + 1; ST = 'E'; T = 7;
  long ev = 0; uint64_t xcount = 0;
  if (getenv("LOAD")) { FILE *f = fopen(getenv("LOAD"), "rb"); if (!f || fread(tp, 1, TSZ, f) != TSZ || fread(&H, 4, 1, f) != 1 ||
      fread(&ST, 4, 1, f) != 1 || fread(&lo, 4, 1, f) != 1 || fread(&hi, 4, 1, f) != 1 || fread(&T, 8, 1, f) != 1 || fread(&ev, 8, 1, f) != 1 ||
      fread(cnt, 8, NR, f) != NR || fread(stp, 8, NR, f) != NR || fread(endv, 8, 4, f) != 4) die("load"); fclose(f);
    printf("LOADED t=%llu events=%ld\n", (unsigned long long)T, ev); }
  FILE *cf = getenv("CKFILE") ? fopen(getenv("CKFILE"), "r") : 0; unsigned long long ct = 0, chh = 0; char cw[64];
  long c_eq = 0, c_bad = 0, c_skip = 0; int c_have = cf && fscanf(cf, " CK %llu %llx %63s", &ct, &chh, cw) == 3;
  if (!getenv("LOAD")) printf("CK %llu %016llx INIT\n", (unsigned long long)T, (unsigned long long)hash_tape());
  while (T <= MAXT) {
    int r; uint64_t s;
    if (H < 64 || H > TSZ - 64) die("tape");
    if (ST == 'E') {
      if (tp[H]) die("E on 1");
      int x = H;
      if (tp[x+1] == 1) {
        if (tp[x+2] == 0) {
          if (tp[x+3] == 1) {        /* CAS: E | 0 1 0 1 1^n 0  ->  E 1 0 1 1 0^n | 0 */
            int n = 0; while (tp[x+4+n]) n++;
            wr(x, 1); wr(x+1, 0); wr(x+2, 1); wr(x+3, 1); for (int i = 0; i < n; i++) wr(x+4+i, 0);
            H = x + 4 + n; r = R_CAS; s = 4 + (uint64_t)n;
          } else {                   /* BNC: E | 0 1 0 0  ->  E 1 1 1 | 0 */
            if (LOG) printf("BNC t=%llu x=%d\n", (unsigned long long)T, x - ORG);
            wr(x, 1); wr(x+1, 1); wr(x+2, 1); H = x + 3; r = R_BNC; s = 9;
          }
        } else {                     /* END: E a | 0 1 1 w  ->  D | a 0 1 0 w,  w in {1, 00, 0101, 0111} */
          int ok = tp[x+3] == 1 || (tp[x+4] == 0) || tp[x+6] == 1;
          if (!ok) { printf("X06 XH t=%llu e=%d right=%d%d%d%d%d%d\n", (unsigned long long)T, x - ORG,
                            tp[x+1], tp[x+2], tp[x+3], tp[x+4], tp[x+5], tp[x+6]); xcount++; break; }
          if (STARTS) { int k = 0; while (tp[x+1+k] == 1) k++;   /* k >= 2; cells x+1.. read before the rewrite */
            int vh = hi > H ? hi : H;
            if ((k == 4 || k == 6 || k == 8) && vh - x > 12) printf("START t=%llu f=%d k=%d hi-f=%d\n", (unsigned long long)T, x - ORG, k, vh - x); }
          { int v = tp[x+3] ? 0 : (tp[x+4] == 0 ? 1 : (tp[x+5] ? 3 : 2)); endv[v]++;
            if (v >= 2 && LOG) printf("ENDCD t=%llu e=%d w=%c a=%d\n", (unsigned long long)T, x - ORG, 'A' + v, tp[x-1]); }
          wr(x, 0); wr(x+1, 1); wr(x+2, 0); H = x - 1; ST = 'D'; r = R_END; s = 5;
        }
      } else {                       /* round 00: chain */
        if (tp[x-1] == 1) {          /* CH0: E 1 | 0 0  ->  D | 0 0 1 */
          if (LOG) printf("CH0 t=%llu x=%d\n", (unsigned long long)T, x - ORG);
          wr(x-1, 0); wr(x, 0); wr(x+1, 1); H = x - 1; ST = 'D'; r = R_CH0; s = 5;
        } else {
          int n = 0; while (tp[x-2-2*n] == 1 && tp[x-1-2*n] == 0) n++;
          if (n >= 1 && tp[x-1-2*n] == 1) {   /* CH1 (m = n-1): E 1 1 (01)^m 0 | 0 0  ->  D | 0 0 1^(2m+3) */
            int m = n - 1, b = x - 2*m - 3;
            wr(b, 0); wr(b+1, 0); for (int y = b + 2; y <= x + 1; y++) wr(y, 1);
            H = b; ST = 'D'; r = R_CH1; s = 7 + 2*(uint64_t)m;
          } else { printf("X06 XF t=%llu x=%d n=%d (halting chain)\n", (unsigned long long)T, x - ORG, n); xcount++; break; }
        }
      }
    } else {                         /* ST == 'D' */
      int y = H;
      if (tp[y] == 1) {              /* DR: D 0 1^n | 1  ->  D | 0 1^n 1 */
        int k = 0; while (tp[y-k] == 1) k++;
        H = y - k; r = R_DR; s = (uint64_t)k;
      } else if (tp[y-1] == 1) {     /* ZIG0/ZIG1: D a 1 | 0  ->  D | a 0 1 */
        wr(y-1, 0); wr(y, 1); H = y - 2; r = R_ZIG; s = 2;
      } else {                       /* TURN: D 0 | 0 1^n 0  ->  E 1 1 0^n | 0 */
        int n = 0; while (tp[y+1+n]) n++;
        wr(y-1, 1); wr(y, 1); for (int i = 0; i < n; i++) wr(y+1+i, 0);
        H = y + 1 + n; ST = 'E'; r = R_TURN; s = 3 + (uint64_t)n;
      }
    }
    T += s; cnt[r]++; stp[r] += s; ev++;
    if (getenv("VIOL") && r == R_TURN) { nturn++; int y = H; while (y <= hi) { int b = tp[y], k = 0; while (y + k <= hi && tp[y + k] == b) k++;
        if (y + k > hi) break;   /* last run touches hi */
        int bad = b ? (k % 2 == 0 ? 1 : 0) : (k >= 2 ? (k % 2 ? 2 : 1) : 0);
        if (bad) { int dh = y - H, de = hi - y; vh[b][bad][dh < 79 ? dh : 79][de < 79 ? de : 79]++; } y += k; } }
    if (DUMPE && ev % DUMPE == 0) { printf("DUMP t=%llu ev=%ld %c%s H=%d lo=%d hi=%d :", (unsigned long long)T, ev, ST, RN[r], H-ORG, lo-ORG, hi-ORG);
      for (int y = lo; y <= hi+1; y++) { if (y==H) printf("[%c]", ST); putchar('0'+tp[y]); } putchar('\n'); }
    while (c_have && ct <= T) {
      if (ct == T) { if (hash_tape() == chh) c_eq++; else { c_bad++; if (c_bad < 20) printf("CKFILE MISMATCH t=%llu %s\n", ct, cw); } }
      else c_skip++;
      c_have = fscanf(cf, " CK %llu %llx %63s", &ct, &chh, cw) == 3; }
    if (T <= CKALL || (CKEVERY > 0 && ev % CKEVERY == 0))
      printf("CK %llu %016llx %s\n", (unsigned long long)T, (unsigned long long)hash_tape(), RN[r]);
  }
  if (getenv("SAVE") && !xcount) { FILE *f = fopen(getenv("SAVE"), "wb"); fwrite(tp, 1, TSZ, f); fwrite(&H, 4, 1, f); fwrite(&ST, 4, 1, f);
    fwrite(&lo, 4, 1, f); fwrite(&hi, 4, 1, f); fwrite(&T, 8, 1, f); fwrite(&ev, 8, 1, f); fwrite(cnt, 8, NR, f); fwrite(stp, 8, NR, f);
    fwrite(endv, 8, 4, f); fclose(f); printf("SAVED t=%llu\n", (unsigned long long)T); }
  if (getenv("VIOL")) { printf("TURN landings %ld\n", nturn); for (int b = 0; b < 2; b++) for (int bad = 1; bad < 3; bad++) { long tot = 0, far = 0;
      for (int i = 0; i < 80; i++) for (int j = 0; j < 80; j++) { tot += vh[b][bad][i][j]; if (i >= 12 && j >= 40) far += vh[b][bad][i][j]; }
      printf("%s-run %s: total %ld, with dist-from-head>=12 and dist-from-hi>=40: %ld\n", b ? "1" : "0", bad == 1 ? "even(>=2)" : "odd>=3", tot, far);
      printf("  by dist-from-head:"); for (int i = 0; i < 80; i++) { long c = 0; for (int j = 0; j < 80; j++) c += vh[b][bad][i][j]; if (c) printf(" %d:%ld", i, c); } printf("\n");
      printf("  by dist-from-hi:"); for (int j = 0; j < 80; j++) { long c = 0; for (int i = 0; i < 80; i++) c += vh[b][bad][i][j]; if (c) printf(" %d:%ld", j, c); } printf("\n"); } }
  if (cf) printf("CKFILE equal=%ld mismatch=%ld not_an_event_time=%ld\n", c_eq, c_bad, c_skip);
  printf("DONE t=%llu events=%ld width=%d X06=%llu\n", (unsigned long long)T, ev, hi - lo + 1, (unsigned long long)xcount);
  printf("END windows: A(c(e+3)=1)=%llu B(00)=%llu C(0101)=%llu D(0111)=%llu\n", (unsigned long long)endv[0], (unsigned long long)endv[1], (unsigned long long)endv[2], (unsigned long long)endv[3]);
  for (int i = 0; i < NR; i++) printf("RULE %s count=%llu steps=%llu\n", RN[i], (unsigned long long)cnt[i], (unsigned long long)stp[i]);
  return 0; }
