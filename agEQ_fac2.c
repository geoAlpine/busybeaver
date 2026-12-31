/* agEQ_fac2.c (agent EQ): two-sided variant of agEM_fac.c (U = windows left of head, UR = right of head). Output: L, U, UR, M.
 * Original: agEM_fac.c (agent EM, 2026-12-31): M06 (the rule logic of agEL_m06.c, same case split) collecting the factor language of
 * the marked configuration word at M06 event times.
 * Marked word: the tape with the head marker (state E or D) on the head cell.  For a window length L:
 *   U = set of L-factors (cells s..s+L-1) not containing the head cell;
 *   M[st][i] = set of L-factors containing the head cell at index i, head state st (0 = E reading 0, 1 = D).
 * Only windows that can change are re-recorded at each event (those overlapping the rule's visited range, or the old/new head).
 * Usage: agEM_fac MAXT L OUTFILE      prints growth counts at t = 10^k.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ];
static int H, ST, lo, hi, L; static uint64_t T;
static unsigned char *U, *UR, *M; static uint64_t nU, nUR, nM;
static void wr(int y, int v) { tp[y] = v; if (y < lo) lo = y; if (y > hi) hi = y; }
static void die(const char *m) { printf("ABORT %s t=%llu\n", m, (unsigned long long)T); exit(3); }
static inline uint32_t win(int s) { uint32_t w = 0; for (int i = 0; i < L; i++) w |= (uint32_t)tp[s + i] << i; return w; }
static void rec(int a, int b) { /* windows starting in [a, b] */
  for (int s = a; s <= b; s++) { uint32_t w = win(s);
    if (H >= s && H < s + L) { size_t idx = (((size_t)(ST == 'D') * L + (H - s)) << L) | w; if (!(M[idx >> 3] >> (idx & 7) & 1)) { M[idx >> 3] |= 1 << (idx & 7); nM++; } }
    else if (s > H) { if (!(UR[w >> 3] >> (w & 7) & 1)) { UR[w >> 3] |= 1 << (w & 7); nUR++; } }
    else { if (!(U[w >> 3] >> (w & 7) & 1)) { U[w >> 3] |= 1 << (w & 7); nU++; } } } }
int main(int argc, char **argv) {
  uint64_t MAXT = strtoull(argv[1], 0, 10); L = atoi(argv[2]);
  U = calloc(((size_t)1 << L) / 8 + 1, 1); UR = calloc(((size_t)1 << L) / 8 + 1, 1); M = calloc(((size_t)2 * L << L) / 8 + 1, 1);
  lo = hi = ORG; wr(ORG - 1, 1); wr(ORG, 1); H = ORG + 1; ST = 'E'; T = 7;
  rec(ORG - 40, ORG + 40);
  uint64_t nextp = 10;
  while (T <= MAXT) {
    if (H < 64 || H > TSZ - 64) die("tape");
    int oh = H, a, b; uint64_t s;
    if (ST == 'E') {
      if (tp[H]) die("E on 1");
      int x = H;
      if (tp[x+1] == 1) {
        if (tp[x+2] == 0) {
          if (tp[x+3] == 1) { int n = 0; while (tp[x+4+n]) n++; a = x; b = x + 4 + n;
            wr(x,1); wr(x+1,0); wr(x+2,1); wr(x+3,1); for (int i = 0; i < n; i++) wr(x+4+i,0); H = x+4+n; s = 4+(uint64_t)n;
          } else { a = x; b = x + 3; wr(x,1); wr(x+1,1); wr(x+2,1); H = x+3; s = 9; }
        } else {
          int ok = tp[x+3] == 1 || (tp[x+4] == 0) || tp[x+6] == 1;
          if (!ok) { printf("X06 XH t=%llu\n", (unsigned long long)T); break; }
          a = x - 1; b = x + 2; wr(x,0); wr(x+1,1); wr(x+2,0); H = x-1; ST = 'D'; s = 5;
        }
      } else {
        if (tp[x-1] == 1) { a = x - 1; b = x + 1; wr(x-1,0); wr(x,0); wr(x+1,1); H = x-1; ST = 'D'; s = 5; }
        else { int n = 0; while (tp[x-2-2*n] == 1 && tp[x-1-2*n] == 0) n++;
          if (n >= 1 && tp[x-1-2*n] == 1) { int m = n-1, bb = x-2*m-3; a = bb; b = x + 1;
            wr(bb,0); wr(bb+1,0); for (int y = bb+2; y <= x+1; y++) wr(y,1); H = bb; ST = 'D'; s = 7+2*(uint64_t)m; }
          else { printf("X06 XF t=%llu\n", (unsigned long long)T); break; } }
      }
    } else {
      int y = H;
      if (tp[y] == 1) { int k = 0; while (tp[y-k] == 1) k++; a = y - k; b = y; H = y-k; s = (uint64_t)k; }
      else if (tp[y-1] == 1) { a = y - 2; b = y; wr(y-1,0); wr(y,1); H = y-2; s = 2; }
      else { int n = 0; while (tp[y+1+n]) n++; a = y - 1; b = y + 1 + n;
        wr(y-1,1); wr(y,1); for (int i = 0; i < n; i++) wr(y+1+i,0); H = y+1+n; ST = 'E'; s = 3+(uint64_t)n; }
    }
    if (oh < a) a = oh; if (oh > b) b = oh;
    rec(a - L + 1, b);
    T += s;
    if (T >= nextp) { printf("t>=%llu U=%llu UR=%llu M=%llu\n", (unsigned long long)nextp, (unsigned long long)nU, (unsigned long long)nUR, (unsigned long long)nM); fflush(stdout); nextp *= 10; }
  }
  printf("FINAL t=%llu L=%d U=%llu UR=%llu M=%llu\n", (unsigned long long)T, L, (unsigned long long)nU, (unsigned long long)nUR, (unsigned long long)nM);
  FILE *f = fopen(argv[3], "wb"); fwrite(&L, 4, 1, f); fwrite(U, 1, ((size_t)1 << L) / 8 + 1, f); fwrite(UR, 1, ((size_t)1 << L) / 8 + 1, f); fwrite(M, 1, ((size_t)2 * L << L) / 8 + 1, f); fclose(f);
  return 0; }
