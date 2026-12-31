/* agEM_ctx.c (agent EM, 2026-12-31): M06 (agEL_m06.c logic, same rules, same order) instrumented with
 * last-touch tracking.  For every cell: the M06 rule that last visited it at TM level (cells the TM wrote during the rule,
 * i.e. visited cells except the final head cell), its offset from the rule's anchor (x for E-rules, y for D-rules), and the
 * event index.  At each k=2 END (END-B/C/D: c(e+1..e+3) = 110) it prints the context and the writers of e+1..e+10, and the
 * events of the ring buffer that touched [e+1, e+10] since the last time the head was at a cell <= e ... (all recent ones).
 * Usage: agEM_ctx MAXT [RING_DUMP]   ; env SAVE / LOAD as agEL_m06 (plus the tracking arrays).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ], tr_[TSZ]; static signed char to_[TSZ]; static long te_[TSZ];
static int H, ST, lo, hi; static uint64_t T; static long EV; static int CR, CA;
enum { R_CAS, R_BNC, R_EA, R_EB, R_EC, R_ED, R_CH0, R_CH1, R_DR, R_ZIG, R_TURN, R_INIT, NR };
static const char *RN[NR] = { "CAS","BNC","ENDA","ENDB","ENDC","ENDD","CH0","CH1","DR","ZIG","TURN","INIT" };
static uint64_t cnt[NR];
#define RB 8192
static struct { long ev; uint64_t t; int r, anc, a, b; char st; } ring[RB];
static void touch(int a, int b) { for (int y = a; y <= b; y++) { tr_[y] = CR; to_[y] = (y - CA) > 127 ? 127 : (y - CA) < -127 ? -127 : (y - CA); te_[y] = EV; }
  int i = EV % RB; ring[i].ev = EV; ring[i].t = T; ring[i].r = CR; ring[i].anc = CA; ring[i].a = a; ring[i].b = b; }
static void wr(int y, int v) { tp[y] = v; if (y < lo) lo = y; if (y > hi) hi = y; }
static void die(const char *m) { printf("ABORT %s t=%llu\n", m, (unsigned long long)T); exit(3); }
static int RD; static uint64_t miss[16][8][2]; static uint64_t PSEEN;
static void scanP(int x, int rule) { /* occurrences of 0110100 / 0110110 starting at z = x+1..x+7, as seen at the E-event at x */
  for (int z = x + 1; z <= x + 7; z++) { if (tp[z] || !tp[z+1] || !tp[z+2] || tp[z+3] || !tp[z+4] || tp[z+6]) continue; miss[rule][z - x][tp[z+5]]++; } }
static void report(int x, int v) {
  int vh = hi > H ? hi : H;
  printf("K2 t=%llu ev=%ld e=%d hi-e=%d type=%s a=%d ctx=", (unsigned long long)T, EV, x - ORG, vh - x, RN[v], tp[x-1]);
  for (int y = x - 16; y <= x + 16; y++) { if (y == x) putchar('|'); putchar('0' + tp[y]); }
  printf(" W=");
  for (int j = 1; j <= 10; j++) printf(" %d:%s%+d@%ld", j, RN[tr_[x+j]], to_[x+j], EV - te_[x+j]);
  putchar('\n');
  if (RD) { /* events (newest first) that touched [x+1, x+10] since cell x+1's last touch minus some */
    long stop = te_[x+10]; int nshow = 0;
    for (long k = EV - 1; k >= 0 && k >= EV - RB + 1 && k >= stop - 2 && nshow < 60; k--) { int i = k % RB;
      if (ring[i].b >= x + 1 && ring[i].a <= x + 10) { printf("   ev-%ld %s anc=e%+d [e%+d,e%+d]\n", EV - k, RN[ring[i].r], ring[i].anc - x, ring[i].a - x, ring[i].b - x); nshow++; } }
  }
}
int main(int argc, char **argv) {
  uint64_t MAXT = strtoull(argv[1], 0, 10); RD = argc > 2 ? atoi(argv[2]) : 0;
  lo = hi = ORG; CR = R_INIT; CA = ORG; EV = 0; T = 0; touch(ORG - 2, ORG); wr(ORG - 1, 1); wr(ORG, 1); H = ORG + 1; ST = 'E'; T = 7; EV = 1;
  if (getenv("LOAD")) { FILE *f = fopen(getenv("LOAD"), "rb"); if (!f || fread(tp,1,TSZ,f)!=TSZ || fread(tr_,1,TSZ,f)!=TSZ || fread(to_,1,TSZ,f)!=TSZ ||
      fread(te_,8,TSZ,f)!=TSZ || fread(&H,4,1,f)!=1 || fread(&ST,4,1,f)!=1 || fread(&lo,4,1,f)!=1 || fread(&hi,4,1,f)!=1 || fread(&T,8,1,f)!=1 ||
      fread(&EV,8,1,f)!=1 || fread(cnt,8,NR,f)!=NR) die("load"); fclose(f); printf("LOADED t=%llu ev=%ld\n", (unsigned long long)T, EV); }
  while (T <= MAXT) {
    int r; uint64_t s;
    if (H < 64 || H > TSZ - 64) die("tape");
    if (ST == 'E') {
      if (tp[H]) die("E on 1");
      int x = H; CA = x;
      { int rr = tp[x+1] ? (tp[x+2] ? (tp[x+3] ? R_EA : R_EC) : (tp[x+3] ? R_CAS : R_BNC)) : R_CH0; scanP(x, rr); }
      if (tp[x+1] == 1) {
        if (tp[x+2] == 0) {
          if (tp[x+3] == 1) { int n = 0; while (tp[x+4+n]) n++;
            r = CR = R_CAS; touch(x, x + 3 + n);
            wr(x,1); wr(x+1,0); wr(x+2,1); wr(x+3,1); for (int i = 0; i < n; i++) wr(x+4+i,0); H = x+4+n; s = 4+(uint64_t)n;
          } else { r = CR = R_BNC; touch(x, x + 3); wr(x,1); wr(x+1,1); wr(x+2,1); H = x+3; s = 9; }
        } else {
          int ok = tp[x+3] == 1 || (tp[x+4] == 0) || tp[x+6] == 1;
          if (!ok) { printf("X06 XH t=%llu e=%d\n", (unsigned long long)T, x - ORG); break; }
          int v = tp[x+3] ? R_EA : (tp[x+4] == 0 ? R_EB : (tp[x+5] ? R_ED : R_EC));
          if (v != R_EA) report(x, v);
          r = CR = v; touch(x, x + 2); wr(x,0); wr(x+1,1); wr(x+2,0); H = x-1; ST = 'D'; s = 5;
        }
      } else {
        if (tp[x-1] == 1) { r = CR = R_CH0; touch(x-1, x+1); wr(x-1,0); wr(x,0); wr(x+1,1); H = x-1; ST = 'D'; s = 5; printf("CH0 t=%llu x=%d\n",(unsigned long long)T,x-ORG); }
        else { int n = 0; while (tp[x-2-2*n] == 1 && tp[x-1-2*n] == 0) n++;
          if (n >= 1 && tp[x-1-2*n] == 1) { int m = n-1, b = x-2*m-3; r = CR = R_CH1; touch(b, x+1);
            wr(b,0); wr(b+1,0); for (int y = b+2; y <= x+1; y++) wr(y,1); H = b; ST = 'D'; s = 7+2*(uint64_t)m; }
          else { printf("X06 XF t=%llu\n", (unsigned long long)T); break; } }
      }
    } else {
      int y = H; CA = y;
      if (tp[y] == 1) { int k = 0; while (tp[y-k] == 1) k++; r = CR = R_DR; touch(y-k+1, y); H = y-k; s = (uint64_t)k; }
      else if (tp[y-1] == 1) { r = CR = R_ZIG; touch(y-1, y); wr(y-1,0); wr(y,1); H = y-2; s = 2; }
      else { int n = 0; while (tp[y+1+n]) n++; r = CR = R_TURN; touch(y-1, y+n);
        wr(y-1,1); wr(y,1); for (int i = 0; i < n; i++) wr(y+1+i,0); H = y+1+n; ST = 'E'; s = 3+(uint64_t)n; }
    }
    T += s; cnt[r]++; EV++;
    if (getenv("SCAN") && EV % 9973 == 0) { for (int z = lo; z <= hi; z++) if (!tp[z] && tp[z+1] && tp[z+2] && !tp[z+3] && tp[z+4] && !tp[z+6]) {
        PSEEN++; if (PSEEN < 40) { printf("PAT t=%llu ev=%ld z-H=%d st=%c hi-z=%d ctx=", (unsigned long long)T, EV, z - H, ST, hi - z); for (int y = z - 12; y <= z + 14; y++) { if (y == z) putchar('['); putchar(tp[y] + '0'); if (y == z + 6) putchar(']'); } putchar('\n'); } } }
  }
  if (getenv("SAVE")) { FILE *f = fopen(getenv("SAVE"), "wb"); fwrite(tp,1,TSZ,f); fwrite(tr_,1,TSZ,f); fwrite(to_,1,TSZ,f); fwrite(te_,8,TSZ,f);
    fwrite(&H,4,1,f); fwrite(&ST,4,1,f); fwrite(&lo,4,1,f); fwrite(&hi,4,1,f); fwrite(&T,8,1,f); fwrite(&EV,8,1,f); fwrite(cnt,8,NR,f); fclose(f);
    printf("SAVED t=%llu\n", (unsigned long long)T); }
  for (int r = 0; r < NR; r++) for (int o = 1; o < 8; o++) for (int v = 0; v < 2; v++) if (miss[r][o][v]) printf("MISS at=%s z-x=%d pattern=0110%s count=%llu\n", RN[r], o, v ? "110" : "100", (unsigned long long)miss[r][o][v]);
  printf("PSEEN %llu\n", (unsigned long long)PSEEN);
  printf("DONE t=%llu ev=%ld\n", (unsigned long long)T, EV);
  for (int i = 0; i < NR; i++) printf("RULE %s %llu\n", RN[i], (unsigned long long)cnt[i]);
  return 0; }
