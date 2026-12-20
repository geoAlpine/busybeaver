/* agCM_view.c (agent CM): ./_build/agCM_view SPEC T0 T1 K [MODE]
 * run from blank to T0, then every K steps up to T1 print "t state head width COMPRESSED".
 * COMPRESSED: tape over its nonzero span; blocks 11100 -> '.', 11110 -> '+', other cells literally;
 * the head cell is shown in [] (head cell written raw, compression restarts after it).
 * MODE e: print only at steps where the head is at a new extreme (left or right record). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (1<<26)
static unsigned char tp[N];
static int nw[6][2],mv[6][2],ns[6][2];
static void show(long long t,int st,long long pos,long long lo,long long hi){
  long long a=lo,b=hi; while(a<b&&!tp[a]&&a!=pos)a++; while(b>a&&!tp[b]&&b!=pos)b--;
  printf("%lld %c %lld %lld ",t,'A'+st,pos-a,b-a+1);
  for(long long i=a;i<=b;){
    if(i==pos){printf("[%d]",tp[i]);i++;continue;}
    if(i+4<=b && !(pos>=i&&pos<=i+4)){
      if(tp[i]&&tp[i+1]&&tp[i+2]&&!tp[i+3]&&!tp[i+4]){putchar('.');i+=5;continue;}
      if(tp[i]&&tp[i+1]&&tp[i+2]&&tp[i+3]&&!tp[i+4]){putchar('+');i+=5;continue;}}
    putchar('0'+tp[i]); i++;}
  putchar('\n');}
int main(int c,char**v){
  const char*s=v[1];
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*p=s+q*7+b*3;
    if(p[0]=='-'){ns[q][b]=-1;}else{nw[q][b]=p[0]-'0';mv[q][b]=p[1]=='R'?1:-1;ns[q][b]=p[2]-'A';}}
  long long T0=atoll(v[2]),T1=atoll(v[3]),K=atoll(v[4]); int ext=(c>5&&v[5][0]=='e');
  long long pos=N/2,lo=pos,hi=pos; int st=0;
  for(long long t=0;t<=T1;t++){
    if(t>=T0 && !ext && (t-T0)%K==0) show(t,st,pos,lo,hi);
    int b=tp[pos]; int q=ns[st][b]; if(q<0){printf("HALT %lld\n",t);return 0;}
    tp[pos]=nw[st][b]; pos+=mv[st][b]; st=q;
    int rec=0; if(pos<lo){lo=pos;rec=1;} if(pos>hi){hi=pos;rec=1;}
    if(ext&&rec&&t+1>=T0) show(t+1,st,pos,lo,hi);
    if(pos<2||pos>N-3){printf("OVF\n");return 1;}
  }
  return 0;}
