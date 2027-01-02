/* agIC_traj.c: like agIC_visit but prints every arrival of the head at offsets that are multiples of 14 after offset o (entry direction, state, step) */
#include <stdio.h>
#include <string.h>
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MVv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NXt[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(void){ static char id[64],st[8],c[8],in[1<<16]; int o;
  while(scanf("%63s %7s %7s %65535s %d",id,st,c,in,&o)==5){
    int n=strlen(in); static unsigned char t[1<<16]; for(int i=0;i<n;i++) t[i]=in[i]-'0'; t[n]=0;
    int h=0,S=st[0]-'A'; long k; printf("%s:",id);
    for(k=0;k<1000000&&h>=0&&h<n;k++){ int r=t[h]; if(NXt[S][r]<0) break; int hp=h; t[h]=WR[S][r]; h+=MVv[S][r]; S=NXt[S][r];
      if(h>=o && (h-o)%14==0 && h>hp) printf(" >%d%c@%ld",h,'A'+S,k+1);
      if(h>=o-1 && (h-o+1)%14==0 && h<hp) printf(" <%d%c@%ld",h,'A'+S,k+1); }
    printf(" end h=%d S=%c k=%ld\n",h,'A'+S,k); }
  return 0; }
