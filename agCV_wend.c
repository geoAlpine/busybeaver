/* agCV_wend.c (agent CV, 2026-12-20): ends of C/D walks on the F09 table.  At every C0 or D0 step whose previous step was
 * D1 or C1 (a walk ends) or B0 (C0 right after B0), record (previous state, this state, z, k) where z = length of the 0-run
 * that contains the head cell and extends to the left (capped at CAP; -1 if it reaches the blank end), and k = length of the
 * walk (number of consecutive C1/D1 steps just before; 0 after B0).  Prints the histogram of (prev, state, z, k parity).
 * usage: agCV_wend SPEC N CAP   env START_STATE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long long h[6][6][130][2]; static long long first[6][6][130][2];
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int CAP=atoi(v[3]); if(CAP>128)CAP=128;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S, lo=p; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0; int pr=-1, pb=-1; long k=0; long long i;
 for(i=0;i<N;i++){ int b=tp[p];
  if(b==0&&(st==2||st==3)&&(pr==2||pr==3||pr==1)){ int z=0; long x=p; while(tp[x]==0&&z<CAP&&x>=lo){z++;x--;} if(x<lo) z=129; else if(z==CAP) z=CAP;
    int kp = (pr==1)?0:1; if(pr!=1&&pb!=1) kp=1; h[pr][st][z][kp? (int)(k&1):0]++; if(!first[pr][st][z][kp?(int)(k&1):0]) first[pr][st][z][kp?(int)(k&1):0]=i; }
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  if((st==2||st==3)&&b==1) k++; else k=0;
  tp[p]=W[st][b]; pr=st; pb=b; p+=Mv[st][b]; st=Nx[st][b]; if(p<lo)lo=p; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
 for(int a=0;a<6;a++)for(int b=0;b<6;b++)for(int z=0;z<130;z++)for(int q=0;q<2;q++) if(h[a][b][z][q]) printf("%c->%c0 z=%d kpar=%d : %lld first %lld\n",'A'+a,'A'+b,z,q,h[a][b][z][q],first[a][b][z][q]);
 return 0; }
