/* agEQ_occ.c (agent EQ, 2026-12-31): M06 (the rule logic of agEL_m06.c, same case split, no TM table) with phase snapshots,
 * tracking every occurrence of the bad factors w1 = 0110110 and w2 = 0110100 (cells q..q+6) across phases.
 * An E-phase runs from a TURN landing (or the start) to END/CH0/CH1; a D-phase from there to the next TURN landing.
 * At each phase boundary every occurrence is classified against the snapshot at the previous boundary:
 *   SAME     same factor at the same q, none of its 7 cells written during the phase;
 *   DSHIFT   (D-phase only) the D-phase input had the same factor at q+1 and q+1..q+7 lies in (y0, ys];
 *   CREATE   anything else.  A creation is a root; each occurrence carries its root id, so at an X_H the root is known.
 * Creations are histogrammed by (phase kind, the rule that ended the phase, side, offset of q from the rule's anchor).
 * Roots in the first phase of a random start (before the first TURN) are counted as INITIAL (the start is not a TURN landing).
 * Usage: agEQ_occ MAXEV MODE SEED W   MODE 0 = the real orbit (INIT), 1 = random cells in [-W, W], E at 0 reading 0.
 * env FULL=1: scan the whole tape at every boundary (slow; used to validate the region scan).  NDUMP: dumps per creation class.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ], snap[TSZ]; static int H, ST, lo, hi; static uint64_t T; static long ev;
static long lw[TSZ]; static int org[TSZ], orgS[TSZ];
#define MAXR (1<<20)
static int norig; static int otype[MAXR]; static long oev[MAXR]; static char octx[MAXR][100];
static int wmin, wmax, FULL, firstphase = 1; static long NDUMP;
static long hist[2][8][3][64]; /* [phase 0=E,1=D][rule kind][side 0 left,1 right,2 straddle][offset+32] */
static long hroot_xh[2][8][3][64];
static int otk[MAXR], otr[MAXR], ots[MAXR], oto[MAXR];
static const char *KN[] = { "ENDA", "ENDB", "ENDC", "ENDD", "CH0", "CH1", "TURN", "INIT" };
static int pat(const unsigned char *t, int q) { if (t[q]||!t[q+1]||!t[q+2]||t[q+3]||!t[q+4]||t[q+6]) return 0; return t[q+5] ? 1 : 2; }
static void wr(int y, int v) { if (tp[y] != v) { lw[y] = ev; if (y < wmin) wmin = y; if (y > wmax) wmax = y; } tp[y] = v; if (y < lo) lo = y; if (y > hi) hi = y; }
static long snapev; static int snapH, snapST, s_ys, s_x, s_kind;
static long zexp[16]; static int lastnT; static long r1par[2], r1xh[2]; static int otn[MAXR]; static long cls_same, cls_shift, ncreate, ninit;
static int sdump(char *o, const unsigned char *t, int a, int b, int mark, char m) { int k = 0; for (int y = a; y <= b; y++) { if (y == mark) { o[k++] = '['; o[k++] = m; o[k++] = ']'; } o[k++] = '0' + t[y]; } o[k] = 0; return k; }
static void newroot(int q, int phase, int kind, int side, int off) {
  int id = norig; if (norig < MAXR - 1) norig++; org[q] = id;
  if (firstphase) { otype[id] = -1; ninit++; return; }
  otype[id] = 1; oev[id] = ev; ncreate++;
  if (off < -32) off = -32; if (off > 31) off = 31;
  otk[id] = phase; otr[id] = kind; ots[id] = side; oto[id] = off;
  long *hh = &hist[phase][kind][side][off + 32]; (*hh)++; otn[id] = lastnT; if (phase == 1 && kind == 6 && side == 0) r1par[lastnT & 1]++;
  char *o = octx[id]; int k = sdump(o, snap, q - 6, q + 12, snapH, snapST); o[k++] = ' '; o[k++] = '>'; o[k++] = ' '; sdump(o + k, tp, q - 6, q + 12, H, ST);
  if (*hh <= NDUMP) printf("CREATE %s %s side=%d off=%d ev=%ld q=%d: %s\n", phase ? "D" : "E", KN[kind], side, off, ev, q - ORG, o);
}
/* kind = rule kind that ended the phase; anchor = x (E-phase) or y0 (D-phase) */
static void boundary(int phase, int kind, int anchor, int y0) {
  int a, b;
  if (FULL) { a = lo - 8; b = hi + 8; } else { a = wmin - 7; b = wmax; if (phase == 1) { if (y0 - 7 < a) a = y0 - 7; if (s_ys + 1 > b) b = s_ys + 1; } }
  if (phase == 1) for (int q = a; q <= b + 1; q++) orgS[q] = org[q];
  for (int q = a; q <= b; q++) {
    int p = pat(tp, q); if (!p) { org[q] = -1; continue; }
    int untouched = 1; for (int i = 0; i < 7; i++) if (lw[q+i] > snapev) untouched = 0;
    if (untouched && pat(snap, q) == p) { org[q] = phase ? orgS[q] : org[q]; cls_same++; continue; }
    if (phase == 1 && pat(snap, q+1) == p && q+1 > y0 && q+7 <= s_ys) { org[q] = orgS[q+1]; cls_shift++; continue; }
    int side = q > H ? 1 : (q + 6 < H ? 0 : 2);
    newroot(q, phase, kind, side, q - anchor);
  }
  /* refresh the snapshot on the changed region (unchanged cells are equal already) */
  int sa = (FULL ? lo - 8 : (wmin < a ? wmin : a)), sb = (FULL ? hi + 8 : wmax + 8);
  if (sa < 0) sa = 0; memcpy(snap + sa, tp + sa, sb - sa + 1);
  snapev = ev; snapH = H; snapST = ST; wmin = 1 << 30; wmax = -(1 << 30);
}
static void report(const char *tag, long xh, long xf) {
  printf("%s ev=%ld t=%llu width=%d X_H=%ld X_F=%ld same=%ld dshift=%ld create=%ld initial=%ld R1(nT even/odd)=%ld/%ld R1-XH(even/odd)=%ld/%ld\n", tag, ev, (unsigned long long)T, hi - lo + 1, xh, xf, cls_same, cls_shift, ncreate, ninit, r1par[0], r1par[1], r1xh[0], r1xh[1]);
  for (int i = 2; i < 16; i++) if (zexp[i]) printf("  TURN-at-zero-run-after-0110110: L0=%d count=%ld\n", i, zexp[i]);
  for (int p = 0; p < 2; p++) for (int k = 0; k < 8; k++) for (int s = 0; s < 3; s++) for (int o = 0; o < 64; o++) if (hist[p][k][s][o])
    printf("  HIST %s %s side=%d off=%d count=%ld xh_roots=%ld\n", p ? "D" : "E", KN[k], s, o - 32, hist[p][k][s][o], hroot_xh[p][k][s][o]);
  fflush(stdout); }
int main(int argc, char **argv) {
  long MAXEV = atol(argv[1]); int MODE = atoi(argv[2]); unsigned seed = atoi(argv[3]); int W = atoi(argv[4]);
  NDUMP = getenv("NDUMP") ? atol(getenv("NDUMP")) : 3; FULL = getenv("FULL") != 0;
  srand(seed); memset(org, -1, sizeof org); memset(orgS, -1, sizeof orgS);
  lo = hi = ORG; wmin = 1 << 30; wmax = -(1 << 30);
  if (MODE == 0) { wr(ORG - 1, 1); wr(ORG, 1); H = ORG + 1; ST = 'E'; T = 7; firstphase = 0; }
  else { for (int y = ORG - W; y <= ORG + W; y++) wr(y, rand() & 1); wr(ORG, 0); H = ORG; ST = 'E'; T = 0; }
  for (int q = lo - 8; q <= hi + 8; q++) if (pat(tp, q)) { org[q] = norig; otype[norig] = -1; norig++; ninit++; }
  memcpy(snap, tp, TSZ); snapev = 0; snapH = H; snapST = ST; s_ys = H; wmin = 1 << 30; wmax = -(1 << 30);
  long xh = 0, xf = 0;
  while (ev < MAXEV) {
    if (H < 200 || H > TSZ - 200) { printf("TAPE-END ev=%ld\n", ev); break; }
    ev++; if (MODE == 0 && ev % 200000000 == 0) report("PROGRESS", 0, 0);
    if (ST == 'E') {
      if (tp[H]) { printf("E on 1\n"); return 3; }
      int x = H;
      if (tp[x+1] == 1) {
        if (tp[x+2] == 0) {
          if (tp[x+3] == 1) { int n = 0; while (tp[x+4+n]) n++;
            wr(x, 1); wr(x+1, 0); wr(x+2, 1); wr(x+3, 1); for (int i = 0; i < n; i++) wr(x+4+i, 0); H = x + 4 + n; T += 4 + n;
          } else { wr(x, 1); wr(x+1, 1); wr(x+2, 1); H = x + 3; T += 9; }
        } else {
          int ok = tp[x+3] == 1 || (tp[x+4] == 0) || tp[x+6] == 1;
          if (!ok) { xh++; int id = org[x];
            if (id < 0) printf("X_H ev=%ld e=%d root=NONE(bug)\n", ev, x - ORG);
            else if (otype[id] < 0) printf("X_H ev=%ld e=%d root=INITIAL\n", ev, x - ORG);
            else { printf("X_H ev=%ld e=%d root=%s-%s side=%d off=%d rootev=%ld ctx: %s\n", ev, x - ORG, otk[id] ? "D" : "E", KN[otr[id]], ots[id], oto[id], oev[id], octx[id]);
              hroot_xh[otk[id]][otr[id]][ots[id]][oto[id] + 32]++; if (otk[id] == 1 && otr[id] == 6 && ots[id] == 0) { r1xh[otn[id] & 1]++; printf("   R1 root nT=%d\n", otn[id]); } }
            break; }
          int kind = tp[x+3] ? 0 : (tp[x+4] == 0 ? 1 : (tp[x+5] ? 3 : 2));
          wr(x, 0); wr(x+1, 1); wr(x+2, 0); H = x - 1; ST = 'D'; T += 5; s_x = x; boundary(0, kind, x, 0); s_ys = H;
        }
      } else {
        if (tp[x-1] == 1) { wr(x-1, 0); wr(x, 0); wr(x+1, 1); H = x - 1; ST = 'D'; T += 5; s_x = x; boundary(0, 4, x, 0); s_ys = H; }
        else { int n = 0; while (tp[x-2-2*n] == 1 && tp[x-1-2*n] == 0) n++;
          if (n >= 1 && tp[x-1-2*n] == 1) { int m = n - 1, bb = x - 2*m - 3;
            wr(bb, 0); wr(bb+1, 0); for (int y = bb + 2; y <= x + 1; y++) wr(y, 1); H = bb; ST = 'D'; T += 7 + 2*m; s_x = x; boundary(0, 5, x, 0); s_ys = H; }
          else { xf++; printf("X_F ev=%ld\n", ev); break; } }
      }
    } else {
      int y = H; if (y < wmin) wmin = y;
      if (tp[y] == 1) { int k = 0; while (tp[y-k] == 1) k++; H = y - k; T += k; }
      else if (tp[y-1] == 1) { wr(y-1, 0); wr(y, 1); H = y - 2; T += 2; }
      else { { int z0 = y; while (tp[z0-1] == 0 && z0 > y - 60) z0--; int L0 = y - z0 + 1;
          if (tp[z0-1] && tp[z0-2] && !tp[z0-3] && tp[z0-4] && tp[z0-5] && !tp[z0-6]) { if (L0 > 15) L0 = 15; zexp[L0]++; } }
        int n = 0; while (tp[y+1+n]) n++; lastnT = n; wr(y-1, 1); wr(y, 1); for (int i = 0; i < n; i++) wr(y+1+i, 0); H = y + 1 + n; ST = 'E'; T += 3 + n;
        boundary(1, 6, y, y); firstphase = 0; }
    }
  }
  report("DONE", xh, xf);
  return 0; }
