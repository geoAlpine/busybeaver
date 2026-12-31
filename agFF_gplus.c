/* agFF_gplus.c (agent FF, 2026-12-31): exhaustive injectivity check of the G+ encoding (AGDY §2) on short lists.
 * Digits: D3.0 1110|enc, D3.1 1010|enc, D3.2 11110|tl, D3.3 10110|tl, D_p.1 1^(p+2)0|enc, D_p.0 10 1^p 0|enc (p = 4, 7, 10),
 * D3.0b 1110|tl, D3.1b 1010|tl (each followed by D_u.0 or D3.3), Omega_q.1 1^(q+2)0|enc, Omega_q.0 10 1^q 0|enc (q = 3, 6, 9,
 * at most one per list).  Ends: blank, E_a = 1101011, A(E_a) = 1001011, E_b = 11011, A(E_b) = 10011.  A borrower may be the
 * last digit only before the blank ("borrowing from the blank", tl(blank) = blank) unless mode 1 (borrow from an end segment
 * also allowed).  Words are compared with the blank tail stripped.  usage: agFF_gplus MAXLEN MODE
 * Prints the number of lists, and every pair of different lists with the same word (hash collisions are re-checked). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long ull;
enum { D30, D31, D32, D33, DP1, DP0, B0, B1, O1, O0, NK };
typedef struct { int k, p; } Dg;
static const int PV[3] = {4, 7, 10};
#ifdef NEGTEST
static const int QV[3] = {4, 6, 9};   /* negative test: Omega_4 = D_4 must give collisions */
#else
static const int QV[3] = {3, 6, 9};
#endif
static const char *ENDS[5] = {"", "1101011", "1001011", "11011", "10011"};
static int borrower(int k) { return k == D32 || k == D33 || k == B0 || k == B1; }
static int encode(const Dg *d, int n, int end, char *out) {   /* returns length, or -1 if not encodable */
    char buf[512]; strcpy(buf, ENDS[end]);
    for (int i = n - 1; i >= 0; i--) {
        char code[64]; int c = 0, k = d[i].k, p = d[i].p;
        switch (k) {
            case D30: case B0: strcpy(code, "1110"); c = 4; break;
            case D31: case B1: strcpy(code, "1010"); c = 4; break;
            case D32: strcpy(code, "11110"); c = 5; break;
            case D33: strcpy(code, "10110"); c = 5; break;
            case DP1: case O1: for (int j = 0; j < p + 2; j++) code[c++] = '1'; code[c++] = '0'; code[c] = 0; break;
            case DP0: case O0: code[c++] = '1'; code[c++] = '0'; for (int j = 0; j < p; j++) code[c++] = '1'; code[c++] = '0'; code[c] = 0; break;
        }
        const char *rest = buf;
        if (borrower(k)) { if (buf[0] == '1') rest = buf + 1; else if (buf[0] == 0) rest = buf; else return -1; }
        char nb[512]; strcpy(nb, code); strcat(nb, rest); strcpy(buf, nb);
    }
    int L = (int)strlen(buf); while (L > 0 && buf[L - 1] == '0') L--; buf[L] = 0; strcpy(out, buf); return L;
}
static int valid(const Dg *d, int n, int end, int mode) {
    int om = 0;
    for (int i = 0; i < n; i++) {
        if (d[i].k == O0 || d[i].k == O1) om++;
        if (d[i].k == B0 || d[i].k == B1) { if (i + 1 >= n) return 0; if (!(d[i + 1].k == DP0 || d[i + 1].k == D33)) return 0; }
    }
    if (om > 1) return 0;
    if (n > 0 && borrower(d[n - 1].k) && end != 0 && !mode) return 0;
    return 1;
}
/* digit alphabet */
static Dg AL[64]; static int NA = 0;
typedef struct { ull h; unsigned idx; } Rec;
static int cmpr(const void *a, const void *b) { ull x = ((const Rec *)a)->h, y = ((const Rec *)b)->h; return x < y ? -1 : x > y; }
static ull hs(const char *s) { ull h = 1469598103934665603ULL; for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; } return h; }
static int maxlen, mode;
static void decode_idx(ull idx, Dg *d, int *n, int *end) {   /* idx -> (n, list, end) in the same order as the enumeration */
    *end = (int)(idx % 5); idx /= 5; *n = (int)(idx % (maxlen + 1)); idx /= (maxlen + 1);
    for (int i = 0; i < *n; i++) { d[i] = AL[idx % NA]; idx /= NA; }
}
int main(int argc, char **argv) {
    maxlen = argc > 1 ? atoi(argv[1]) : 4; mode = argc > 2 ? atoi(argv[2]) : 0;
    AL[NA++] = (Dg){D30, 0}; AL[NA++] = (Dg){D31, 0}; AL[NA++] = (Dg){D32, 0}; AL[NA++] = (Dg){D33, 0};
    AL[NA++] = (Dg){B0, 0}; AL[NA++] = (Dg){B1, 0};
    for (int i = 0; i < 3; i++) { AL[NA++] = (Dg){DP1, PV[i]}; AL[NA++] = (Dg){DP0, PV[i]}; AL[NA++] = (Dg){O1, QV[i]}; AL[NA++] = (Dg){O0, QV[i]}; }
    ull tot = 1; for (int i = 0; i < maxlen; i++) tot *= (ull)NA;
    size_t cap = 1 << 20, nr = 0; Rec *R = malloc(cap * sizeof(Rec));
    char w[512]; Dg d[16];
    ull nl = 0;
    for (int n = 0; n <= maxlen; n++) {
        ull lim = 1; for (int i = 0; i < n; i++) lim *= (ull)NA;
        for (ull c = 0; c < lim; c++) {
            ull x = c; for (int i = 0; i < n; i++) { d[i] = AL[x % NA]; x /= NA; }
            for (int e = 0; e < 5; e++) {
                if (!valid(d, n, e, mode)) continue;
                if (encode(d, n, e, w) < 0) continue;
                if (nr == cap) { cap *= 2; R = realloc(R, cap * sizeof(Rec)); if (!R) { fprintf(stderr, "oom\n"); return 2; } }
                ull idx = ((c * (ull)(maxlen + 1)) + (ull)n) * 5 + (ull)e;
                if (idx > 0xffffffffULL) { fprintf(stderr, "index overflow\n"); return 2; }
                R[nr].h = hs(w); R[nr].idx = (unsigned)idx; nr++; nl++;
            }
        }
    }
    qsort(R, nr, sizeof(Rec), cmpr);
    long coll = 0;
    for (size_t i = 1; i < nr; i++) if (R[i].h == R[i - 1].h) {
        Dg a[16], b[16]; int na, nb, ea, eb; char wa[512], wb[512];
        decode_idx(R[i - 1].idx, a, &na, &ea); decode_idx(R[i].idx, b, &nb, &eb);
        encode(a, na, ea, wa); encode(b, nb, eb, wb);
        if (strcmp(wa, wb)) continue;   /* hash collision only */
        coll++;
        if (coll <= 20) {
            printf("SAME WORD %s :", wa);
            for (int j = 0; j < na; j++) printf(" %d.%d", a[j].k, a[j].p);
            printf(" end%d  vs", ea);
            for (int j = 0; j < nb; j++) printf(" %d.%d", b[j].k, b[j].p);
            printf(" end%d\n", eb);
        }
    }
    printf("maxlen %d mode %d: %llu valid lists, %ld pairs with the same word\n", maxlen, mode, nl, coll);
    return 0;
}
