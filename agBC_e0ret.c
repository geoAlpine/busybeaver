/* agBC_e0ret.c -- agent BC. Machine #1 from blank: every E0 right move from p with T[p-6..p] = 1100001 or 1101001 after the
 * write (the two (H_E0) points; the 11 at p-6, p-5 is in Lt), and the state in which the head first comes back to p from
 * p+1.  Also counts E1 excursions from the point 1100100 by return state.  Env T. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<25)
static unsigned char tp[NT];
static long op[1<<20]; static int ok_[1<<20]; static int no;
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000");
  long h=NT/2; int q=0; long long ret[3][6]={{0}}, lo=h, hi=h;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT at %lld\n",t); break; }
    int mv=M[q][r]; tp[h]=W[q][r];
    if(mv>0 && tp[h-6] && tp[h-5]){
      int k=-1;
      if(q==4&&r==0&&!tp[h-4]&&!tp[h-3]&&!tp[h-2]&&!tp[h-1]) k=0;   /* E0, T[p-4..p-1] = 0000 */
      if(q==4&&r==0&&!tp[h-4]&& tp[h-3]&&!tp[h-2]&&!tp[h-1]) k=1;   /* E0, 0100 */
      if(q==4&&r==1&&!tp[h-4]&&!tp[h-3]&& tp[h-2]&&!tp[h-1]) k=2;   /* E1, 0010: point 1 */
      if(k>=0){ op[no]=h; ok_[no]=k; no++; }
    }
    h+=mv; q=Nx[q][r]; if(h<lo) lo=h; if(h>hi) hi=h;
    if(mv<0 && no>0 && op[no-1]==h){ no--; ret[ok_[no]][q]++; }
    if(h<16||h>NT-16){ printf("EDGE at %lld\n",t); return 1; }
  }
  const char*nm[3]={"E0 0000","E0 0100","E1 0010 (point 1)"};
  for(int k=0;k<3;k++) printf("%s: A=%lld B=%lld C=%lld D=%lld F=%lld\n",nm[k],ret[k][0],ret[k][1],ret[k][2],ret[k][3],ret[k][5]);
  printf("open at end=%d, tape span=%lld\n",no,hi-lo);
  return 0; }
