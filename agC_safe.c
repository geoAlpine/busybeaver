/* agC_safe.c (agent C, 2026-12-18): list the head windows (d cells left | letter | d cells right) from which the
 * machine does NOT halt within d steps (cells beyond the window cannot be reached in d steps).
 * Output in agC_ctx format ("Xb llll|rrrr 1") for agC_kwin.     ./agC_safe SPEC d > FILE */
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){const char*s=v[1];int d=atoi(v[2]);
 int W[6][2],M[6][2],X[6][2],H[6][2];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;H[f][b]=t[0]=='-';if(!H[f][b]){W[f][b]=t[0]-'0';M[f][b]=t[1]=='R'?1:-1;X[f][b]=t[2]-'A';}}
 int D=1<<d; unsigned char t[64]; long nbad=0,ngood=0;
 for(int h=0;h<12;h++)for(int l=0;l<D;l++)for(int r=0;r<D;r++){
  for(int j=0;j<d;j++)t[j]=(l>>(d-1-j))&1; t[d]=h&1; for(int j=0;j<d;j++)t[d+1+j]=(r>>(d-1-j))&1;
  int p=d,st=h/2,halt=0;
  for(int i=0;i<=d;i++){int x=t[p];if(H[st][x]){halt=1;break;} if(i==d)break; t[p]=W[st][x];p+=M[st][x];st=X[st][x]; if(p<0||p>2*d)break;}
  if(halt){nbad++;continue;} ngood++;
  printf("%c%d ",'A'+h/2,h&1);for(int j=d-1;j>=0;j--)putchar('0'+((l>>j)&1));putchar('|');for(int j=d-1;j>=0;j--)putchar('0'+((r>>j)&1));printf(" 1\n");}
 fprintf(stderr,"d=%d safe %ld halting %ld\n",d,ngood,nbad);
}
