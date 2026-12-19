/* agAZ_retfix.c: local return-state fixpoint for machine #1 (finite enumeration).  For a right move X = (s,b) from
 * cell j (writes w, enters j+1 in state g), Ret(X) = possible states in which the head comes back to j.  At j+1 the
 * head reads b0 in {0,1} (unknown) or, after a sub-excursion X' from j+1 returning in Y', reads W(X').  A left move
 * from j+1 gives a return state.  F1 (halt) is dropped (env KEEPHALT=1 counts it).  Least fixpoint, printed per X.
 * Optional env FIXB0: only the given first-read b0 (0 or 1). */
#include <stdio.h>
#include <stdlib.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
int main(void){
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*q=SPEC+7*f+3*b; if(q[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=q[0]-'0';M[f][b]=q[1]=='R'?1:-1;X[f][b]=q[2]-'A';}
  int ret[12]={0};
  for(int ch=1;ch;){ ch=0;
    for(int x=0;x<12;x++){ int s=x/2,b=x%2; if(Hh[s][b]||M[s][b]<0) continue; int g=X[s][b];
      /* local states (state,read) at j+1 */
      int seen[12]={0}, st[12], n=0;
      for(int b0=0;b0<2;b0++){ int k=2*g+b0; if(!seen[k]){seen[k]=1;st[n++]=k;} }
      for(int i=0;i<n;i++){ int s2=st[i]/2,r2=st[i]%2; if(Hh[s2][r2]) continue;
        if(M[s2][r2]<0){ int y=X[s2][r2]; if(!(ret[x]>>y&1)){ret[x]|=1<<y;ch=1;} }
        else { int xx=2*s2+r2; for(int y=0;y<6;y++) if(ret[xx]>>y&1){ int k=2*y+W[s2][r2]; if(!seen[k]){seen[k]=1;st[n++]=k;} } } } } }
  for(int x=0;x<12;x++){ int s=x/2,b=x%2; if(Hh[s][b]||M[s][b]<0) continue; printf("Ret(%c%d) = {",'A'+s,b); for(int y=0;y<6;y++) if(ret[x]>>y&1) printf(" %c",'A'+y); printf(" }\n"); }
  return 0;
}
