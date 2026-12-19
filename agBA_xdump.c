/* agBA_xdump.c -- machine #1 from blank: at each excursion start from 5 cells above a live pair (right move from p with
 * T[p-6]T[p-5]=11), print the start transition, the return state (found later) and the tape T[p-6 .. p+L] (after the write).
 * env T (steps), L (right length), MAXP (max lines printed). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT];
static char line[1<<20][128]; static long open_p[1<<20]; static int nopen;
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000"); int L=atoi(getenv("L")?getenv("L"):"60"); long MAXP=atol(getenv("MAXP")?getenv("MAXP"):"100000000");
  long h=NT/2; int q=0; long printed=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT\n"); break; }
    int mv=M[q][r]; tp[h]=W[q][r];
    if(mv>0 && tp[h-6]&&tp[h-5]){ /* excursion start from p=h */
      char *s=line[nopen]; int k=sprintf(s,"%c%d ","ABCDEF"[q],r);
      for(long i=h-6;i<=h+L&&k<120;i++){ s[k++]='0'+tp[i]; if(i==h) s[k++]='|'; } s[k]=0; open_p[nopen++]=h; }
    h+=mv; q=Nx[q][r];
    if(mv<0){ while(nopen>0 && open_p[nopen-1]>h){ nopen--; } /* popped without... (cannot happen: left move by one) */
      if(nopen>0 && open_p[nopen-1]==h){ nopen--; if(printed<MAXP){ printf("%c %s\n","ABCDEF"[q],line[nopen]); printed++; } } }
    if(h<16||h>NT-16) return 1;
  }
  return 0;
}
