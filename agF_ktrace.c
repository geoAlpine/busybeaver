/* print K's configurations from X(a,b) = D,[0] 0 (10)^a 1^b (head on the first cell), until state D at the left end again */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s="1RB0LD_1LC0RA_1RA1LB_1LA1LE_1RF0LC_---0RE";int a=atoi(v[1]),b=atoi(v[2]);int W[6][2],M[6][2],X[6][2],H[6][2];
for(int f=0;f<6;f++)for(int bb=0;bb<2;bb++){const char*t=s+7*f+3*bb;H[f][bb]=t[0]=='-';if(!H[f][bb]){W[f][bb]=t[0]-'0';M[f][bb]=t[1]=='R'?1:-1;X[f][bb]=t[2]-'A';}}
static unsigned char T[4096];int o=100,p=o;int q=o+2;for(int i=0;i<a;i++){T[q++]=1;T[q++]=0;}for(int i=0;i<b;i++)T[q++]=1;int st=3;
for(long i=0;i<200000;i++){ if(i<atoi(v[3])||(st==3&&p<=o+1)){printf("%6ld %c %3d: ",i,'A'+st,p-o);for(int u=o-3;u<q+6;u++)putchar(u==p?"<>"[0]:' '),putchar('0'+T[u]);puts("");}
 if(i>0&&st==3&&p==o){printf("back at %ld\n",i);} int x=T[p];if(H[st][x]){printf("HALT %ld\n",i);return 0;}T[p]=W[st][x];p+=M[st][x];st=X[st][x];}
return 0;}
