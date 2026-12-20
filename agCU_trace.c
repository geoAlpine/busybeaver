/* agCU_trace.c (agent CU, 2026-12-20).  Machine c from AGCI's synthetic overflow record (as agCS_p2sweep: digits lead.units(1,1^tau).11.tail(T)
   as x11 cells, then 1, head right of it in state D).  Prints the whole tape (head marked by '|' before the head cell, state letter first)
   every time the machine is in state STATE (STATE '*': every LBIT steps, PREFIX ignored but must be given) with the cell left of the head = LBIT (-1: any) and the cells from the head on start with PREFIX.
   ./_build/agCU_trace W TAU T LEAD STATE LBIT PREFIX MAXSTEPS [MAXPRINT]   (W < 0: blank tape, state A; env FROM=step: start printing there) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*sp="1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---";
#define SZ (1<<24)
static unsigned char t[SZ];
int main(int argc,char**argv){int W=atoi(argv[1]);long tm=strtol(argv[2],0,2);int T=atoi(argv[3]);const char*lead=argv[4];int S=argv[5][0]-'A';int lb=atoi(argv[6]);
 const char*pre=argv[7];int pl=strlen(pre);long long cap=atoll(argv[8]);long maxp=argc>9?atol(argv[9]):1000000;
 static char D[200000];int n=0;for(int i=0;lead[i];i++)D[n++]=lead[i];
 for(int i=0;i<W;i++){D[n++]='1';D[n++]=((tm>>(W-1-i))&1)?'0':'1';}
 D[n++]='1';D[n++]='1';int ag=getenv("CSTAIL")==0;for(int i=0;i<T;i++)D[n++]=ag?((i%2)?'0':'1'):((T-i)%2?'1':'0');   /* AGCI's tail (alternating, starts 1, ends in 0 for even T); env CSTAIL=1: agCS_p2sweep's tail (ends in 1) */
 long p=SZ/2-3*n-10;long lo=p,hi;for(int i=0;i<n;i++){t[p++]=D[i]-'0';t[p++]=1;t[p++]=1;}t[p++]=1;hi=p;int st=3;long np=0;
 if(W<0){memset(t,0,SZ);p=SZ/2;lo=hi=p;st=0;}   /* W < 0: start from the blank tape in state A */
 long long from=getenv("FROM")?atoll(getenv("FROM")):0;   /* env FROM: print nothing before this step */
 for(long long i=0;i<cap;i++){
  if(i>=from&&(S==('*'-'A')?(i%lb==0):(st==S&&(lb<0||t[p-1]==lb)))){int ok=1;if(S!='*'-'A')for(int k=0;k<pl;k++)if(t[p+k]!=pre[k]-'0'){ok=0;break;}
   if(ok){long a=lo,b=hi;while(a<p&&!t[a])a++;while(b>p&&!t[b])b--;printf("%lld %c ",i,'A'+st);for(long q=a;q<p;q++)putchar('0'+t[q]);putchar('|');for(long q=p;q<=b;q++)putchar('0'+t[q]);putchar('\n');if(++np>=maxp)break;}}
  int bb=t[p];const char*e=sp+7*st+3*bb;if(e[0]=='-'){printf("HALT %lld\n",i);break;}t[p]=e[0]-'0';p+=e[1]=='R'?1:-1;st=e[2]-'A';if(p<lo)lo=p;if(p>hi)hi=p;if(p<2||p>SZ-2)break;}
}
