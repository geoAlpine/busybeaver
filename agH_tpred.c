/* agH_tpred.c (agent H, round 7): step count between two home moments of candidate 3 from the observed law
 *   dt = 34 + 10 t1(X) + 8 t1(Y)   (t1 = number of trailing 1 bits; X, Y the values before the step)
 * summed exactly over x = X0 .. X0+K-1 and y = Y0 .. Y0+K-1 (unsigned __int128).   ./agH_tpred X0 Y0 K T0 */
#include <stdio.h>
#include <stdlib.h>
typedef unsigned __int128 u;
static u cnt(u b, u r, u m) { return b > r ? (b - r - 1) / m + 1 : 0; }     /* #{n in [0,b) : n = r mod m} */
static u t1sum(u a, u b) { u s = 0; for (int k = 1; k < 126; k++) { u m = (u)1 << k; if (m > b + 1) break; s += cnt(b, m - 1, m) - cnt(a, m - 1, m); } return s; }
static void pr(u x) { char b[64]; int n = 0; if (!x) b[n++] = '0'; while (x) { b[n++] = '0' + (int)(x % 10); x /= 10; } while (n) putchar(b[--n]); }
int main(int c, char **v) {
    u X0 = strtoull(v[1], 0, 10), Y0 = strtoull(v[2], 0, 10), K = strtoull(v[3], 0, 10), T0 = strtoull(v[4], 0, 10);
    u s = 34 * K + 10 * t1sum(X0, X0 + K) + 8 * t1sum(Y0, Y0 + K);
    pr(T0 + s); putchar('\n'); return 0;
}
