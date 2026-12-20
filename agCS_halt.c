/* agCS_halt.c (agent CS, 2026-12-20).  ./_build/agCS_halt STATE LEFT HEAD X TAIL M : members  STATE LEFT | HEAD w_1..w_m X TAIL, w in {001010 (z), 101010 (o)}; prints the first halting ones */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*sp="1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---";
#define SZ (1<<20)
static unsigned char t[SZ];
long long run(int st,const char*L,const char*R,long long N){memset(t,0,SZ);long p=SZ/2;long ll=strlen(L);
 for(long i=0;i<ll;i++)t[p-ll+i]=L[i]-'0';for(long i=0;R[i];i++)t[p+i]=R[i]-'0';
 for(long long i=0;i<N;i++){int b=t[p];const char*e=sp+7*st+3*b;if(e[0]=='-')return i;t[p]=e[0]-'0';p+=e[1]=='R'?1:-1;st=e[2]-'A';if(p<5||p>SZ-5)return -2;}return -1;}
int main(int argc,char**argv){int st=argv[1][0]-'A';int M=atoi(argv[6]);char R[2000],w[64];int nh=0,n=0;
 for(int m=0;m<=M;m++)for(int mm=0;mm<(1<<m);mm++){strcpy(R,argv[3]);for(int q=0;q<m;q++){strcat(R,(mm>>q&1)?"101010":"001010");w[q]=(mm>>q&1)?'o':'z';}w[m]=0;
  strcat(R,argv[4]);strcat(R,argv[5]);long long r=run(st,argv[2],R,3000000);n++;if(r>=0){if(nh<3)printf("  HALT step %lld: %s %s | %s  (m=%d %s)\n",r,argv[1],argv[2],R,m,w);nh++;}}
 printf("%s '%s' | %s P^m %s %s: %d of %d halt\n",argv[1],argv[2],argv[3],argv[4],argv[5],nh,n);}
