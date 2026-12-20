/* agCL_lcheck.c (agent CL, 2026-12-20): run from the blank tape and test, at every step from T0 on, whether the left part u
 * (cells left of the head, read from the far end) stays in a tape_regex DFA (state must be able to reach acceptance).
 *   ./_build/agCL_lcheck SPEC N T0 DFAFILE   -> first steps where it fails (state, u tail) and a count. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wr[6][2], D[6][2], S[6][2], H[6][2];
#define SP (1L<<22)
static unsigned char t[2*SP]; static int st[2*SP];
int main(int c, char **v){
  const char *s=v[1]; long long N=atoll(v[2]), T0=atoll(v[3]);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*f=s+q*7+3*b; H[q][b]=f[0]=='-'; Wr[q][b]=H[q][b]?0:f[0]-'0'; D[q][b]=f[1]=='R'?1:-1; S[q][b]=H[q][b]?0:f[2]-'A';}
  FILE*F=fopen(v[4],"r"); int n; fscanf(F,"%d",&n); char line[1<<16]; fgets(line,sizeof line,F); fgets(line,sizeof line,F);
  char*acc=calloc(n,1); {char*p=line; for(;;){char*e; long x=strtol(p,&e,10); if(e==p)break; acc[x]=1; p=e;}}
  int (*d)[2]=malloc(sizeof(int[2])*n); for(int i=0;i<n;i++) fscanf(F,"%d %d",&d[i][0],&d[i][1]);
  char*live=calloc(n,1); memcpy(live,acc,n); for(int ch=1;ch;){ch=0; for(int i=0;i<n;i++) if(!live[i]&&(live[d[i][0]]||live[d[i][1]])) live[i]=ch=1;}
  long p=SP; int q=0; st[p]=0; long long bad=0;
  for(long long i=0;i<N;i++){
    int b=t[p]; if(H[q][b]){printf("HALT %lld\n",i);break;}
    t[p]=Wr[q][b];
    if(D[q][b]>0){ st[p+1]=d[st[p]][t[p]]; p++; } else { p--; if(p<1){printf("OVF\n");return 1;} if(st[p]<0) {printf("bug\n");return 1;} }
    q=S[q][b];
    if(i+1>=T0 && !live[st[p]]){ bad++; if(bad<=100000){ printf("dead %lld %c ",i+1,65+q); long l0=p; for(long y=p-1;y>0&&y>p-100000;y--) if(t[y]) l0=y; for(long y=l0;y<p;y++) putchar(48+t[y]); putchar(10); } }
  }
  printf("bad %lld\n",bad); return 0;
}
