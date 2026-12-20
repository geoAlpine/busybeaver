/* agCL_rand.c (agent CL, 2026-12-20): run F09 from C-configurations built from (L, Z, W) read from stdin, one per line:
 *   "<L cells> <Z> <W>"   L = cells left of the head (from the first 1; '-' for empty), Z = 0 or -, W = bits ('.'/'1', '-' empty)
 * tape: L, head on 0 (state C), [0 if Z=0], (1 b)* 1 1, blank.  Runs until the next canonical configuration
 * (state C, nothing left of head, 0 0 (1b)* 11) and prints "OK steps W'" or HALT or LIMIT.
 *   ./_build/agCL_rand SPEC N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP 2000000
static unsigned char t[2*SP];
static char Ls[1<<20], Zs[8], Ws[1<<20], out[1<<21];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  while(scanf("%s %s %s",Ls,Zs,Ws)==3){
    memset(t,0,sizeof t); long x=SP/2; if(strcmp(Ls,"-")) for(char*q=Ls;*q;q++) t[x++]=*q-'0';
    long p=x; t[x++]=0; if(Zs[0]=='0') t[x++]=0; if(strcmp(Ws,"-")) for(char*q=Ws;*q;q++){t[x++]=1;t[x++]=*q=='1';} t[x++]=1;t[x++]=1;
    long lo=SP/2, hi=x; int q=2; long nleft=0; for(long y=lo;y<p;y++) nleft+=t[y];
    long long i; int done=0;
    for(i=1;i<=N;i++){
      int b=t[p]; if(H[q][b]){ printf("HALT %lld\n",i); done=1; break; }
      int w=Wr[q][b]; t[p]=w; if(D[q][b]>0) nleft+=w; else nleft-=t[p-1];
      p+=D[q][b]; q=S[q][b]; if(p>hi)hi=p; if(p<10||p>2*SP-10){printf("OVF\n");done=1;break;}
      if(q==2&&nleft==0&&t[p]==0&&t[p+1]==0){ long r=hi; while(r>p&&!t[r]) r--; long len=r-p-1; if(len>=2&&len%2==0){ int ok=1; long m=0; for(long y=p+2;y<=r;y+=2){ if(t[y]!=1){ok=0;break;} out[m++]=t[y+1]?'1':'.'; } if(ok&&t[r]==1){ out[m-1]=0; printf("OK %lld %s\n",i,m>1?out:"-"); done=1; break; } } }
    }
    if(!done) printf("LIMIT\n");
  }
  return 0;
}
