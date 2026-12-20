/* agCU_p2c.c (agent CU, 2026-12-20).  Machine c from AGCI's synthetic overflow record (as agCS_p2sweep) or from the blank tape (W < 0).
   Prints the first time the configuration is a member of CN's phase-2 entry form P2C = C @14 011 | (100010|101010)^p @2
   (checked exactly: left = 111 (011|111)* 011 then blank; right = (100010|101010)* 101010 (100010)+ then blank).
   ./_build/agCU_p2c W TAU T LEAD MAXSTEPS [ALL]   (ALL=1: print every entry, else stop at the first) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*sp="1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---";
#define SZ (1<<25)
static unsigned char t[SZ];
static int isw(long q,const char*w){for(int k=0;k<6;k++)if(t[q+k]!=w[k]-'0')return 0;return 1;}
int main(int argc,char**argv){int W=atoi(argv[1]);long tm=strtol(argv[2],0,2);int T=atoi(argv[3]);const char*lead=argv[4];long long cap=atoll(argv[5]);int all=argc>6&&atoi(argv[6]);
 static char D[400000];int n=0;for(int i=0;lead[i];i++)D[n++]=lead[i];
 for(int i=0;i<W;i++){D[n++]='1';D[n++]=((tm>>(W-1-i))&1)?'0':'1';}
 D[n++]='1';D[n++]='1';int ag=getenv("CSTAIL")==0;for(int i=0;i<T;i++)D[n++]=ag?((i%2)?'0':'1'):((T-i)%2?'1':'0');   /* AGCI's tail (alternating, starts 1, ends in 0 for even T); env CSTAIL=1: agCS_p2sweep's tail (ends in 1) */
 long p=SZ/2-3*n-10;long lo=p,hi;for(int i=0;i<n;i++){t[p++]=D[i]-'0';t[p++]=1;t[p++]=1;}t[p++]=1;hi=p;int st=3;
 if(W<0){memset(t,0,SZ);p=SZ/2;lo=hi=p;st=0;}
 long nf=0;
 for(long long i=0;i<cap;i++){
  if(st==2&&t[p-3]==0&&t[p-2]==1&&t[p-1]==1&&t[p]==1&&t[p+1]==0){
   long q=p-3;int ok=1,nd=0,lastone=0;            /* left, triples read leftward */
   while(1){if(t[q]==0&&t[q+1]==0&&t[q+2]==0){long r=q;while(r>=lo&&!t[r])r--;if(r>=lo)ok=0;break;}
    if(t[q+1]==1&&t[q+2]==1){lastone=t[q];nd++;q-=3;}else{ok=0;break;}}
   if(ok&&nd>=2&&lastone){long r=p;int nz=0;while(isw(r,"100010")||isw(r,"101010")){r+=6;nz++;}
    /* the old tail 101010 (100010)+ must be the last words: back off so that it fits */
    int done=0;for(int back=0;back<=nz&&back<=nz&&!done;back++){long s=r-6*back;if(!isw(s,"101010"))continue;long u=s+6;int k=0;while(isw(u,"100010")){u+=6;k++;}
     if(k<1)continue;long v=u;while(v<=hi&&!t[v])v++;if(v>hi){done=1;printf("P2C step %lld digits %d p %d tail %d\n",i,nd,nz-back,k+1);fflush(stdout);nf++;}}
    if(done&&!all)return 0;}}
  int bb=t[p];const char*e=sp+7*st+3*bb;if(e[0]=='-'){printf("HALT %lld\n",i);return 0;}t[p]=e[0]-'0';p+=e[1]=='R'?1:-1;st=e[2]-'A';if(p<lo)lo=p;if(p>hi)hi=p;if(p<8||p>SZ-8){printf("tape end\n");return 0;}}
 printf("no P2C entry in %lld steps (%ld)\n",cap,nf);}
