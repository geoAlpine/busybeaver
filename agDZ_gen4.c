/* gen3.c (agent DZ): families whose head, after the back-pass PAB_T, touches the first block unit again (phase 3 re-enters).
   Input lines as gen.c. For block length n+1 (n>=0) it simulates m=1 to get the step counts and emits
   P <state> prefix | ... 0101 0101^n T ;  proof STEP s1; APPLY PAB_T n:=n+1; STEP s3 (phase 3 may read only the first unit). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
const char*S="ABCDEF";
void cells(FILE*o,const char*c,int a,int b){ for(int i=a;i<b;i++) fprintf(o," %c",c[i]); }
int main(){ char st0[4],pre[256],T[64],ex[4]; int h0,fid=0;
  while(scanf("%3s %d %255s %63s %3s",st0,&h0,pre,T,ex)==5){ fid++;
    char c[512]; int K=getenv("K")?atoi(getenv("K")):1; strcpy(c,pre); for(int i=0;i<K;i++) strcat(c,"0101"); strcat(c,T); int n=strlen(c), b=strlen(pre), h=h0, st=strchr(S,st0[0])-S; long t=0;
    while(h!=b){ int r=c[h]-'0'; c[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; t++; if(h>b||h<0){fprintf(stderr,"bad1\n");return 1;} }
    if(st!=0){fprintf(stderr,"not A\n");return 1;} long s1=t;
    for(;;){ int r=c[h]-'0'; int nh=h+Mv[st][r]; if(nh<b) break; c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; if(h>=n){fprintf(stderr,"exitR p2\n");return 1;} }
    char T2[64]; memcpy(T2,c+b+4*K,strlen(T)); T2[strlen(T)]=0;
    long t3=0; int ph,ps,dir;
    for(;;){ int r=c[h]-'0'; if(st==5&&r==0){fprintf(stderr,"halt\n");return 1;} int nh=h+Mv[st][r];
      if(nh<0||nh>=n){ ph=h; ps=st; dir=nh<0?'L':'R'; break; } if(nh>=b+4*K){ fprintf(stderr,"fam %d: phase 3 goes past the first unit\n",fid); goto skip; }
      c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; t3++; }
    if(dir!=ex[0]){ fprintf(stderr,"fam %d exit mismatch\n",fid); goto skip; }
    printf("# family (re-entry) %d: %s %d %s 0101 (0101)^n %s, exit %s\nRULE FAMR%d_%d DIRECT\nP %s",fid,st0,h0,pre,T,ex,fid,K,st0); cells(stdout,pre,0,h0); printf(" |"); cells(stdout,pre,h0,b); for(int i=0;i<K;i++) printf(" 0 1 0 1"); printf(" 0101^n"); cells(stdout,T,0,strlen(T));
    printf("\nQ %c",S[ps]); if(ph<b+4*K){ cells(stdout,c,0,ph); printf(" |"); cells(stdout,c,ph,b+4*K); printf(" 1101^n"); cells(stdout,T2,0,strlen(T2)); }
    printf("\nSTEP %ld\nAPPLY PAB%s n:=n+%d\n",s1,T,K); if(t3) printf("STEP %ld\n",t3); printf("END\n"); continue; skip: ; }
  return 0; }
