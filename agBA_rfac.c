/* agBA_rfac.c -- machine #1 from blank: all K-factors of the right tape (cells >= head).  Every such factor at any time
 * is either the factor starting at the head, or starts at a cell x the head last left by a left move (unchanged since),
 * or lies in never-visited zeros; so recording, at every step, the factor at the head and, at every left move from x, the
 * factor at x (after the write) gives all of them.  Writes the set as a 2^K bitmap file.  env T, K, OUT. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT];
int main(void){
  long long T=atoll(getenv("T")); int K=atoi(getenv("K")); unsigned char *bm=calloc(1<<K,1);
  long h=NT/2; int q=0; bm[0]=1;
  for(long long t=0;t<T;t++){
    int f=0; for(int i=0;i<K;i++) f=f*2+tp[h+i]; bm[f]=1;
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT\n"); break; }
    int mv=M[q][r]; tp[h]=W[q][r];
    if(mv<0){ f=0; for(int i=0;i<K;i++) f=f*2+tp[h+i]; bm[f]=1; }
    h+=mv; q=Nx[q][r]; if(h<16||h>NT-64) return 1;
    if((t&(t-1))==0 && t>1000000){ long c=0; for(int i=0;i<(1<<K);i++) c+=bm[i]; fprintf(stderr,"t=%lld factors=%ld\n",t,c); }
  }
  long c=0; for(int i=0;i<(1<<K);i++) c+=bm[i]; printf("K=%d T=%lld factors=%ld\n",K,T,c);
  FILE*o=fopen(getenv("OUT"),"wb"); fwrite(bm,1,1<<K,o); fclose(o); return 0;
}
