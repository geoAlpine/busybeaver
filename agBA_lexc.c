/* agBA_lexc.c -- excursion outcomes over right words restricted to a factor language.
 * The head enters cell 1 in state S; cells are fixed lazily the first time the head reads them (branch 0/1); a branch is
 * kept only if every window of the word fixed so far lies in the factor set (file FAC = 2^K bitmap of allowed K-factors;
 * windows shorter than K at the start are checked as substrings of allowed factors).  The run ends at the first move to
 * cell 0 (return state), at a halt, when more than NMAX cells would be fixed (undetermined), or after MAXST steps.
 * env S, K, FAC, NMAX, MAXST, LIST (print witnesses returning in B or D).  Not a proof for unbounded words. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static int K, NMAX; static long MAXST; static unsigned char *fac; static unsigned char *sub[32]; /* sub[l][w]: w (length l) is a substring of an allowed factor */
static unsigned char orig[512]; static long cnt[8], undet; static int S, list;
static int okword(int n){ /* check windows ending at cell n */
  if(n>=K){ int f=0; for(int i=n-K+1;i<=n;i++) f=f*2+orig[i]; return fac[f]; }
  int f=0; for(int i=1;i<=n;i++) f=f*2+orig[i]; return sub[n][f]; }
static void run(int n){ /* orig[1..n] fixed */
  unsigned char t[512]; memcpy(t,orig,sizeof t); int h=1,q=S; long st=0;
  while(st<MAXST){ if(h==0){ cnt[q]++; if(list&&(q==1||q==3)){ printf("S=%c Y=%c R=",'A'+S,'A'+q); for(int i=1;i<=n;i++) putchar('0'+orig[i]); printf(" steps=%ld\n",st);} return; }
    if(h>n){ if(n>=NMAX){ undet++; return; } for(int v=0;v<2;v++){ orig[n+1]=v; if(okword(n+1)) run(n+1); } return; }
    int r=t[h]; if(Nx[q][r]<0){ cnt[7]++; return; } int mv=M[q][r]; t[h]=W[q][r]; h+=mv; q=Nx[q][r]; st++; }
  undet++;
}
int main(void){
  K=atoi(getenv("K")); NMAX=atoi(getenv("NMAX")); MAXST=atol(getenv("MAXST")?getenv("MAXST"):"1000000"); S=getenv("S")[0]-'A'; list=getenv("LIST")!=NULL;
  fac=malloc(1<<K); FILE*f=fopen(getenv("FAC"),"rb"); if(fread(fac,1,1<<K,f)!=(size_t)(1<<K)) return 1; fclose(f);
  for(int l=1;l<K;l++){ sub[l]=calloc(1<<l,1); for(int w=0;w<(1<<K);w++) if(fac[w]) for(int s=0;s+l<=K;s++) sub[l][(w>>s)&((1<<l)-1)]=1; }
  run(0);
  printf("S=%c K=%d NMAX=%d: returns A=%ld B=%ld C=%ld D=%ld F=%ld halt=%ld undetermined=%ld\n",'A'+S,K,NMAX,cnt[0],cnt[1],cnt[2],cnt[3],cnt[5],cnt[7],undet);
  return 0;
}
