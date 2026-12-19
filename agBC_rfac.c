/* agBC_rfac.c -- agent BC. Machine #1 from blank. Collects every window of K symbols of the right tape T[h..] right after
 * each left move (the only moment a new right-tape window appears: a left move pushes the written cell h onto the right
 * tape; right moves only remove cells; writes happen at the head).  Cells beyond the rightmost 1 are written '$'.
 * Also collects windows of the initial right tape ($^K).  Output: one window per line (chars 0,1,$).  Env T, K (<= 16). */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000"); int K=atoi(getenv("K")?getenv("K"):"12");
  long sz=1; for(int i=0;i<K;i++) sz*=3; unsigned char *seen=calloc(sz/8+1,1);
  long h=NT/2, z=h-1; int q=0; /* z = rightmost 1 (h-1 if none yet) */
  seen[(sz-1)/8] |= 1<<((sz-1)%8); /* $^K */
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ fprintf(stderr,"HALT\n"); break; }
    int mv=M[q][r]; tp[h]=W[q][r];
    if(tp[h] && h>z) z=h; while(z>0 && !tp[z]) z--;
    h+=mv; q=Nx[q][r];
    if(mv<0){ long code=0; for(int i=0;i<K;i++){ long p=h+1+i; int s = p>z ? 2 : tp[p]; code=code*3+s; }
      /* the window starting at h+1: the cell just written is h+1 after the move */
      seen[code/8] |= 1<<(code%8); }
    if(h<16||h>NT-16){ fprintf(stderr,"EDGE\n"); return 1; }
  }
  for(long c=0;c<sz;c++) if(seen[c/8]>>(c%8)&1){ char s[20]; long x=c; for(int i=K-1;i>=0;i--){ s[i]="01$"[x%3]; x/=3; } s[K]=0; puts(s); }
  return 0; }
