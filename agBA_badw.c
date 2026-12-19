/* agBA_badw.c -- for machine #1: which right words R make an excursion return in a given state.
 * An excursion: the head enters cell 1 in state S (S = B after A0, D after B1/E0, E after D1, A after E1) with the
 * right tape T[1..n] = R; it ends when the head first moves to cell 0 (return state Y), or reads a cell > n (undetermined),
 * or halts, or exceeds a step cap.  All 2^n words R are tried (n = env N); a word is reported only if the run is
 * determined and its read set is exactly a prefix of length n (so minimal words are listed once, at their own length).
 * Output: per start state, counts of returns by state for each length, and (LIST=1) the words returning in B or D. */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
int main(void){
  int NMAX=atoi(getenv("N")?getenv("N"):"16"); int list=getenv("LIST")!=NULL; const char*ss=getenv("S")?getenv("S"):"A";
  int S=ss[0]-'A';
  for(int n=1;n<=NMAX;n++){
    long cnt[8]={0};
    for(long w=0;w<(1L<<n);w++){
      unsigned char t[64]; for(int i=1;i<=n;i++) t[i]=(w>>(n-i))&1;
      int h=1,q=S,maxr=1; long st=0; int res=-1;
      while(st<100000){ if(h==0){res=q;break;} if(h>n){res=6;break;} if(h>maxr)maxr=h;
        int r=t[h]; if(Nx[q][r]<0){res=7;break;} int mv=M[q][r]; t[h]=W[q][r]; h+=mv; q=Nx[q][r]; st++; }
      if(res<0||res==6) continue; if(maxr!=n) continue;
      cnt[res]++;
      if(list&&(res==1||res==3)){ printf("S=%c Y=%c R=",ss[0],"ABCDEF"[res]); for(int i=1;i<=n;i++) putchar('0'+((w>>(n-i))&1)); printf("  steps=%ld\n",st); }
    }
    printf("S=%c n=%d minimal-determined: A=%ld B=%ld C=%ld D=%ld F=%ld halt=%ld\n",ss[0],n,cnt[0],cnt[1],cnt[2],cnt[3],cnt[5],cnt[7]);
  }
  return 0;
}
