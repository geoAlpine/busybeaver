/* agBC_r010.c -- agent BC. Machine #1 from blank. Counts internal 010 factors in the right tape T[h+1..] (an occurrence
 * starting at i >= h+1; the end marker = the occurrence whose middle 1 is the rightmost nonzero cell is not counted).
 * Reports, per (state, read), how many steps have an internal 010 to the right, and the same at births (A0 with
 * T[h-1] = 1).  Env T. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT], f[NT];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000");
  long h=NT/2, z=h; int q=0; long long R=0; long long cnt[6][2]={{0}}, tot[6][2]={{0}}, births=0, bbad=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT\n"); break; }
    while(z>h && !tp[z]) z--; /* rightmost nonzero >= h (approx: may stay left of h) */
    long zz=z; if(zz<h){ zz=h; }
    /* recompute zz properly if needed */
    { long y=zz; while(tp[y+1]||tp[y+2]) y++; zz=y; z=y; }
    long long internal = R - ((zz>=h+2 && tp[zz] && !tp[zz-1] && f[zz-1]) ? 1 : 0);
    tot[q][r]++; if(internal>0) cnt[q][r]++;
    if(q==0&&r==0&&tp[h-1]==1){ births++; if(internal>0) bbad++; }
    int mv=M[q][r]; tp[h]=W[q][r];
    for(long i=h-2;i<=h;i++) f[i]=(!tp[i]&&tp[i+1]&&!tp[i+2]);
    if(mv>0){ R-=f[h+1]; } else { R+=f[h]; }
    h+=mv; q=Nx[q][r];
    if(h<16||h>NT-16){ printf("EDGE\n"); return 1; }
  }
  printf("births=%lld births with internal 010 to the right=%lld\n",births,bbad);
  for(int a=0;a<6;a++) for(int b=0;b<2;b++) if(tot[a][b]) printf("%c%d steps=%lld with internal 010 right=%lld\n","ABCDEF"[a],b,tot[a][b],cnt[a][b]);
  return 0; }
