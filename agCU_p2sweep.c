/* agCU_p2sweep.c (agent CU, 2026-12-20): agCS_p2sweep.c with the tail fixed to AGCI's phase (agCI_ovf.py tail(T): starts 1, ends in 0 for even T; agCS_p2sweep wrote it shifted, ending in 1). Original note: machine c from a synthetic overflow record: digits lead.units(1,1^tau).11.tail(T) as x11 cells, then "1", head on blank
   right of it in state D.  Runs until a halt or a step cap (cap 0 = 6*T^2 + 10^6, about 1.5x the phase-2 length 4*T^2; nrec 0 = no record stop:
   counting right-end extensions in D is NOT a record count here, so use nrec 0).  argv: Wmin Wmax Tmin Tmax Tstep cap nrec lead */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*sp="1RB0LC_1RC1RE_1RD0RA_0LE0RF_1RA0LD_1LD---";
#define SZ (1<<23)
static unsigned char t[SZ];
int main(int argc,char**argv){int W0=atoi(argv[1]),W1=atoi(argv[2]),T0=atoi(argv[3]),T1=atoi(argv[4]),TS=atoi(argv[5]);long long cap=atoll(argv[6]);int nrec=atoi(argv[7]);const char*lead=argv[8];
 long runs=0,halts=0,caps=0;
 for(int W=W0;W<=W1;W++)for(int tm=0;tm<(1<<W);tm++)for(int T=T0;T<=T1;T+=TS){
  static char D[100000];int n=0;for(int i=0;lead[i];i++)D[n++]=lead[i];
  for(int i=0;i<W;i++){D[n++]='1';D[n++]=((tm>>(W-1-i))&1)?'0':'1';}
  D[n++]='1';D[n++]='1';for(int i=0;i<T;i++)D[n++]=(i%2)?'0':'1';  /* tail(T) of agCI_ovf.py: 1010...10 */
  memset(t,0,SZ);long p=SZ/2-3*n-10;long lo=p;for(int i=0;i<n;i++){t[p++]=D[i]-'0';t[p++]=1;t[p++]=1;}t[p++]=1;long hi=p-1;int st=3;
  int rec=0;long long i;int h=0;
  long long capT=cap?cap:6LL*T*T+1000000;for(i=0;i<capT;i++){int b=t[p];const char*e=sp+7*st+3*b;if(e[0]=='-'){h=1;break;}t[p]=e[0]-'0';p+=e[1]=='R'?1:-1;st=e[2]-'A';
   if(p<lo)lo=p;if(p>hi){hi=p;if(st==3&&++rec>=nrec&&nrec>0)break;} if(p<2||p>SZ-2)break;}
  runs++; if(h){halts++;printf("HALT W=%d tau=%d T=%d step %lld\n",W,tm,T,i);fflush(stdout);} else if(i>=capT)caps++;
 }
 printf("lead %s runs %ld halts %ld caps %ld\n",lead,runs,halts,caps);}
