/* agCM_bg.c (agent CM): head behaviour inside a long periodic background.
 * ./_build/agCM_bg SPEC WORD : tape = WORD^400; for each state q and offset p (head at cell 200*|w|+p)
 * run until the head leaves the middle 300 copies or 10^6 steps; print exit side/time and the
 * tape (as 'word index' summary) of copies 150..250 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int nw[6][2],mv[6][2],ns[6][2];
int main(int c,char**v){
  const char*s=v[1]; const char*w=v[2]; int L=strlen(w);
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*p=s+q*7+b*3;
    if(p[0]=='-'){ns[q][b]=-1;}else{nw[q][b]=p[0]-'0';mv[q][b]=p[1]=='R'?1:-1;ns[q][b]=p[2]-'A';}}
  int M=400*L; unsigned char*tp=malloc(M);
  for(int q=0;q<6;q++)for(int p=0;p<L;p++){
    for(int i=0;i<M;i++)tp[i]=w[i%L]-'0';
    int pos=200*L+p,st=q; long t; int ex=0;
    for(t=0;t<1000000;t++){ if(pos<50*L){ex=-1;break;} if(pos>=350*L){ex=1;break;}
      int b=tp[pos]; int nq=ns[st][b]; if(nq<0){ex=9;break;} tp[pos]=nw[st][b]; pos+=mv[st][b]; st=nq;}
    printf("%c p=%d exit=%d t=%ld state=%c  tape:",'A'+q,p,ex,t,'A'+st);
    int lo=(ex==1)?180*L:180*L; for(int i=190*L;i<210*L;i++)putchar('0'+tp[i]); 
    printf("  far:"); int f=(ex==1)?300*L:100*L; for(int i=f;i<f+3*L;i++)putchar('0'+tp[i]); putchar('\n');}
  return 0;}
