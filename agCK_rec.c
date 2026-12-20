/* agCK_rec SPEC NTR MAXSTEPS SEED WMAX TMAX [OVF] : record configurations  lead . W random digits . tail (alternating, length T, phase ph) . 1 [D]0
 * With OVF=1 the W digits are W units (1, random) followed by 11 (all counter bits 1: the next record overflows).
 * (digit d -> cells d 1 1), lead in {1,10,11}.  Runs each MAXSTEPS steps; prints halting trials with their parameters and a
 * summary per (lead, T parity, last digit before tail, tail phase). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int W[6][2],M[6][2],N[6][2],H[6][2];
int main(int c,char**v){const char*s=v[1];int ntr=atoi(v[2]);long long ms=atoll(v[3]);srand(atoi(v[4]));int wmax=atoi(v[5]),tmax=atoi(v[6]); int ovf=c>7?atoi(v[7]):0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;N[f][b]=t[2]-'A';}
 long S=1L<<23; unsigned char*tp=calloc(2*S,1); int cnt[3][2][2][2][2]; memset(cnt,0,sizeof cnt); int hal[3][2][2][2][2]; memset(hal,0,sizeof hal);
 char dg[100000];
 for(int tr=0;tr<ntr;tr++){ int lead=rand()%3; int Wd=1+rand()%wmax; int T=rand()%(tmax+1); int ph=rand()&1; int n=0;
  const char*ld[3]={"1","10","11"}; for(const char*q=ld[lead];*q;q++) dg[n++]=*q-'0';
  int last; if(ovf){ for(int k=0;k<Wd;k++){ dg[n++]=1; dg[n++]=rand()&1; } dg[n++]=1; dg[n++]=1; last=dg[n-3]; } else { for(int k=0;k<Wd;k++) dg[n++]=rand()&1; last=dg[n-1]; }
  for(int k=0;k<T;k++) dg[n++]=(k+ph)&1;
  memset(tp+S-(1<<21),0,1<<22); long r=S; for(int k=0;k<n;k++){tp[r++]=dg[k];tp[r++]=1;tp[r++]=1;} tp[r++]=1; long p=r; int st=3; int h=0; long long i;
  for(i=0;i<ms;i++){int b=tp[p]; if(H[st][b]){h=1;break;} tp[p]=W[st][b]; p+=M[st][b]; st=N[st][b]; if(p<S-(1<<21)+10||p>S+(1<<21)-10)break;}
  cnt[lead][T&1][last][ph][T>0]++; if(h){hal[lead][T&1][last][ph][T>0]++; if(hal[lead][T&1][last][ph][T>0]<=2) {printf("HALT lead %s W %d T %d ph %d step %lld digits ",ld[lead],Wd,T,ph,i); for(int k=0;k<n&&k<80;k++)putchar('0'+dg[k]); printf("\n");}}
 }
 for(int a=0;a<3;a++)for(int b=0;b<2;b++)for(int d=0;d<2;d++)for(int e=0;e<2;e++)for(int z=0;z<2;z++) if(cnt[a][b][d][e][z]) printf("lead %d Tpar %d last %d ph %d T>0 %d : %d / %d halt\n",a,b,d,e,z,hal[a][b][d][e][z],cnt[a][b][d][e][z]);
}
