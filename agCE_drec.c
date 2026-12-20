/* agCE_drec.c (agent CE, 2026-12-20): digit view of the right-end records of machine b (state C at the right end, tape "...01 C0").
 *   ./_build/agCE_drec SPEC T1 EVERY [T0 T2]   env INITD=<digit string>: start from the record whose digits (011=0, 111=1) are given.
 *   Prints every EVERY-th record (or all with T0<=t<=T2): digits grouped from the head, RLE "(w)^k." ; L lines = left-end records. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char buf[1<<26];
int main(int c, char **v) {
    const char *s = v[1]; long long t1 = atoll(v[2]); long long every = atoll(v[3]); long long t0 = c>4?atoll(v[4]):-1, t2=c>5?atoll(v[5]):-1;
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 27; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int q = 0; long long nr=0;
    if (getenv("INITD")) { const char *d = getenv("INITD"); long n = strlen(d); long r = span - 3*n - 2; lo = r;
        for (long k=0;k<n;k++){ t[r++] = d[k]=='1'; t[r++]=1; t[r++]=1; } t[r++]=0; t[r++]=1; p = r; hi = p; q = 2; }
    for (long long i = 1; i <= t1; i++) {
        int x = t[p]; if (H[q][x]) { printf("HALT %lld\n", i); return 0; }
        t[p] = W[q][x]; p += D[q][x]; q = S[q][x];
        if (p < lo) { lo = p; if (lo<2) {printf("OVF\n");return 0;} printf("L %lld w=%ld\n", i, hi-lo+1); continue; }
        if (p > hi) { hi = p; if (q!=2) continue; nr++;
            if (!(nr%every==0 || (i>=t0 && i<=t2))) continue;
            /* digits */
            long r = p-1; int n=0; char *d = buf + sizeof(buf)/2; char *e = d; 
            if (!(t[r]==1 && t[r-1]==0)) { printf("R %lld #%lld odd\n", i, nr); continue; }
            r -= 2;
            while (r - 2 >= lo) { int a=t[r-2],b=t[r-1],cc=t[r]; char ch;
                if (b==1&&cc==1) ch = a?'1':'0'; else break;
                *--d = ch; r -= 3; n++; }
            /* leftover prefix cells */
            printf("R %lld #%lld pre=", i, nr); for (long k=lo;k<=r;k++) putchar('0'+t[k]); printf(" D=");
            /* RLE */
            char *z=d; while (z<e) { int best=0,bp=0; for (int pp=1;pp<=2;pp++){ int k=0; while (z+pp*(k+1)<=e && !memcmp(z,z+pp*k,pp)) k++; if (k>=6 && k*pp>best){best=k*pp;bp=pp;} }
                if (best){ printf("(%.*s)^%d.", bp, z, best/bp); z+=best/bp*bp; } else { putchar(*z); z++; } }
            putchar('\n');
        }
    }
}
