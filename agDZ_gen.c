/* gen.c (agent DZ): symbolic rules for the A-pass families. Input lines: STATE HEAD PREFIX T EXIT(L|R).
   Family member m: window = PREFIX (0101)^m T, head at HEAD in STATE. Simulates m = 0 to find the step counts and the
   final cells, then prints a DIRECT rule for all n that uses PA (right exits) or PAB_T (left exits). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
const char*S="ABCDEF";
void cells(FILE*o,const char*c,int a,int b){ for(int i=a;i<b;i++) fprintf(o," %c",c[i]); }
int main(){ char st0[4],pre[256],T[64],ex[4]; int h0; int fid=0; char pabdone[16][64]; int npab=0;
  FILE*lem=fopen("gen_lem.rule","w"); FILE*o=fopen("gen_fam.rule","w");
  char padone[16][64]; int npa=0;
  while(scanf("%3s %d %255s %63s %3s",st0,&h0,pre,T,ex)==5){
    char c[512]; sprintf(c,"%s%s",pre,T); int n=strlen(c), b=strlen(pre), h=h0, st=strchr(S,st0[0])-S; long t=0; fid++;
    /* phase 1: until head at b */
    while(h!=b){ if(h<0||h>=n){ fprintf(stderr,"fam %d: left window in phase 1\n",fid); return 1; } int r=c[h]-'0'; if(st==5&&r==0){fprintf(stderr,"halt\n");return 1;}
      c[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; t++; if(h>b){ fprintf(stderr,"fam %d: jumped\n",fid); return 1; } }
    if(st!=0){ fprintf(stderr,"fam %d: enters block in %c, not A\n",fid,S[st]); return 1; }
    long s1=t; char pre1[256]; memcpy(pre1,c,b); pre1[b]=0;
    if(ex[0]=='R'){ long t2=0; int hv=0; for(int i=0;i<npa;i++) if(!strcmp(padone[i],T)) hv=1;
      if(!hv){ strcpy(padone[npa++],T); fprintf(lem,"RULE PA%s INDUCTION n\nP A | 0101^n",T); cells(lem,T,0,strlen(T)); fprintf(lem,"\nQ A 1110^n |"); cells(lem,T,0,strlen(T)); fprintf(lem,"\nBASE\nINDSTEP\nSTEP 4\nAPPLY PA%s\nEND\n",T); } int ph=h,ps=st; char pc[512];
      for(;;){ int r=c[h]-'0'; if(st==5&&r==0){fprintf(stderr,"halt\n");return 1;} int nh=h+Mv[st][r];
        if(nh<b){ fprintf(stderr,"fam %d: goes back left into the block\n",fid); return 1; }
        if(nh>=n){ ph=h; ps=st; break; } c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; t2++; }
      fprintf(o,"# family %d: %s %d %s (0101)^n %s, exit right\nRULE FAM%d DIRECT\nP %s",fid,st0,h0,pre,T,fid,st0); cells(o,pre,0,h0); fprintf(o," |"); cells(o,pre,h0,b); fprintf(o," 0101^n"); cells(o,T,0,strlen(T));
      fprintf(o,"\nQ %c",S[ps]); cells(o,pre1,0,b); fprintf(o," 1110^n"); cells(o,c,b,ph); fprintf(o," |"); cells(o,c,ph,n); fprintf(o,"\n");
      if(s1) fprintf(o,"STEP %ld\n",s1); fprintf(o,"APPLY PA%s n:=n\n",T); if(t2) fprintf(o,"STEP %ld\n",t2); fprintf(o,"END\n");
    } else { long tm=0;
      for(;;){ int r=c[h]-'0'; int nh=h+Mv[st][r]; if(nh<b) break; if(nh>=n){ fprintf(stderr,"fam %d: exits right in phase 2\n",fid); return 1; } c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; tm++; }
      if(h!=b||st!=3||c[h]!='1'){ fprintf(stderr,"fam %d: phase-2 end not D on 1 at b\n",fid); return 1; }
      char T2[64]; memcpy(T2,c+b,strlen(T)); T2[strlen(T)]=0;
      int have=0; for(int i=0;i<npab;i++) if(!strcmp(pabdone[i],T)) have=1;
      if(!have){ strcpy(pabdone[npab++],T); fprintf(lem,"RULE PAB%s INDUCTION n\nP A | 0101^n",T); cells(lem,T,0,strlen(T)); fprintf(lem,"\nQ D | 1101^n"); cells(lem,T2,0,strlen(T2)); fprintf(lem,"\nBASE\nSTEP %ld\nINDSTEP\nSTEP 4\nAPPLY PAB%s\nSTEP 4\nEND\n",tm,T); }
      long t3=0; int ph,ps;
      for(;;){ int r=c[h]-'0'; if(st==5&&r==0){fprintf(stderr,"halt\n");return 1;} int nh=h+Mv[st][r];
        if(nh<0){ ph=h; ps=st; break; } if(nh>=b){ fprintf(stderr,"fam %d: phase 3 re-enters block\n",fid); return 1; } c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; t3++; }
      fprintf(o,"# family %d: %s %d %s (0101)^n %s, exit left\nRULE FAM%d DIRECT\nP %s",fid,st0,h0,pre,T,fid,st0); cells(o,pre,0,h0); fprintf(o," |"); cells(o,pre,h0,b); fprintf(o," 0101^n"); cells(o,T,0,strlen(T));
      fprintf(o,"\nQ %c",S[ps]); cells(o,c,0,ph); fprintf(o," |"); cells(o,c,ph,b); fprintf(o," 1101^n"); cells(o,T2,0,strlen(T2)); fprintf(o,"\n");
      if(s1) fprintf(o,"STEP %ld\n",s1); fprintf(o,"APPLY PAB%s n:=n\n",T); if(t3) fprintf(o,"STEP %ld\n",t3); fprintf(o,"END\n"); }
  }
  fclose(lem); fclose(o); return 0; }
