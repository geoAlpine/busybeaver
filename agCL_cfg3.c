/* agCL_cfg3.c (agent CL, 2026-12-20): from the blank tape (or "L Z W"), print every C-configuration (state C, head on 0,
 * right of the head [0](1b)*11 then blank) as  "step headpos tape"  with absolute positions (tape from cell ORIGIN). Used to list
 * the macro transitions between consecutive C-configurations.   ./_build/agCL_cfg3 SPEC N MAXOUT [L Z W] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 4000000
static unsigned char t[2*SP];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]); long long MX=atoll(v[3]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  long p=SP, lo=SP, hi=SP; int q=0;
  if(c>6){ long x=SP; if(strcmp(v[4],"-")) for(char*z=v[4];*z;z++) t[x++]=*z-'0'; p=x; t[x++]=0; if(v[5][0]=='0') t[x++]=0; if(strcmp(v[6],"-")) for(char*z=v[6];*z;z++){t[x++]=1;t[x++]=*z=='1';} t[x++]=1;t[x++]=1; hi=x-1; q=2; }
  long long no=0; long nleft=0; for(long y=lo;y<p;y++) nleft+=t[y];
  long ORG=SP-200000;
  for(long long i=1;i<=N;i++){
    int b=t[p]; if(H[q][b]){ printf("HALT %lld\n",i); return 0; }
    t[p]=Wr[q][b]; p+=D[q][b]; q=S[q][b]; if(p<lo)lo=p; if(p>hi)hi=p;
    if(q==2 && t[p]==0){
      long r=hi; while(r>p&&!t[r]) r--;
      long st=p+1; if(t[st]==0) st++;
      long len=r-st+1; if(len<2||len%2) continue;
      int ok=1; for(long y=st;y<=r;y+=2) if(t[y]!=1){ok=0;break;}
      if(!ok||t[r]!=1) continue;
      long l0=lo; while(l0<p&&!t[l0]) l0++;
      printf("%lld %ld %ld ",i,p-ORG,l0-ORG); for(long y=l0;y<=r;y++) putchar('0'+t[y]); putchar('\n');
      if(++no>=MX) return 0;
    }
  }
  return 0;
}
