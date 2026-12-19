/* agBA_lives.c -- machine #1 from blank: life strings of 11 pairs (tokens state read @d for d = h-c in 1..5, '^' for an
 * excursion above c+5) for lives whose string contains PAT (env, default "E0@5"); prints the life and the tape right of
 * c+5 at each excursion start. env T, PAT, MAXP. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT];
#define MAXL 4000

static char buf[256][MAXL]; static long cof[256]; static int nb;
int main(void){
  long long T=atoll(getenv("T")); const char*pat=getenv("PAT")?getenv("PAT"):"E0@5"; long MAXP=atol(getenv("MAXP")?getenv("MAXP"):"20");
  long h=NT/2; int q=0; long printed=0;
  for(long long t=0;t<T;t++){
    int r=tp[h];
    for(int i=0;i<nb;i++){ long d=h-cof[i]; if(d>=1&&d<=5){ size_t L=strlen(buf[i]); if(L<MAXL-80) sprintf(buf[i]+L,"%c%d@%ld ","ABCDEF"[q],r,d); } }
    if(Nx[q][r]<0){ printf("HALT\n"); break; }
    int mv=M[q][r];
    if(q==0&&r==0&&tp[h-1]){ /* creation of pair at h-1,h */ if(nb<256){ cof[nb]=h; buf[nb][0]=0; nb++; } }
    tp[h]=W[q][r]; long oh=h; h+=mv; q=Nx[q][r];
    for(int i=0;i<nb;i++){ if(oh==cof[i]+5&&mv>0){ size_t L=strlen(buf[i]); if(L<MAXL-200){ char *s=buf[i]+L; s+=sprintf(s,"^["); for(int j=6;j<=40;j++) *s++='0'+tp[cof[i]+j]; sprintf(s,"] "); } } }
    /* deaths: head at c */
    for(int i=nb-1;i>=0;i--) if(h<=cof[i]){ if(strstr(buf[i],pat)&&printed<MAXP){ printf("t=%lld c=%ld: %s\n",t,cof[i],buf[i]); printed++; } for(int j=i;j<nb-1;j++){ cof[j]=cof[j+1]; memcpy(buf[j],buf[j+1],MAXL);} nb--; }
    if(h<16||h>NT-64) return 1;
  }
  return 0;
}
