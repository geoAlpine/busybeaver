/* agBC_long.c -- agent BC. Machine #1 from blank. Finds the excursions from 5 cells above a 11 (right move from p with
 * T[p-6]T[p-5]=11) whose window T[p-6..p] after the write is 1100100 and whose start transition is E1 (point 1), and which
 * return to p in state A.  Pass 1 (default): prints their start times.  Pass 2 (env TIMES=file): reruns and, at each listed
 * start time, prints the whole tape from the leftmost to the rightmost nonzero cell, with the head marked, plus p - leftmost
 * and rightmost - p.  Env T = steps. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT];
static long op[1<<16]; static long long ot[1<<16]; static int ox[1<<16]; static int no;
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000");
  long long *tim=NULL; int nt=0,it=0;
  if(getenv("TIMES")){ FILE*f=fopen(getenv("TIMES"),"r"); tim=malloc(sizeof(long long)*100000); while(fscanf(f,"%lld",&tim[nt])==1) nt++; fclose(f); }
  long h=NT/2, lo=h, hi=h; int q=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    int mv=M[q][r]; tp[h]=W[q][r];
    if(mv>0 && tp[h-6]&&tp[h-5]){
      int pt = (q==4&&r==1&&tp[h-4]==0&&tp[h-3]==0&&tp[h-2]==1&&tp[h-1]==0&&tp[h]==0);
      op[no]=h; ot[no]=t; ox[no]=pt; no++;
      if(tim && it<nt && tim[it]==t){ it++;
        while(lo<h && !tp[lo]) lo++; while(hi>h && !tp[hi]) hi--;
        printf("t=%lld p-lo=%ld hi-p=%ld\n  ",t,h-lo,hi-h); for(long i=lo;i<=hi;i++){ putchar('0'+tp[i]); if(i==h) putchar('|'); } putchar('\n'); }
    }
    if(tp[h]){ if(h<lo) lo=h; if(h>hi) hi=h; }
    h+=mv; q=Nx[q][r];
    if(mv<0){ if(no>0 && op[no-1]==h){ no--; if(!tim && ox[no] && q==0) printf("%lld\n",ot[no]); } }
    if(h<16||h>NT-16){ printf("EDGE\n"); return 1; }
  }
  return 0; }
