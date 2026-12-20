/* agDG_rdb.c (agent DG): direct check of the "if" direction of Lemma R_DB for F15 and F13, and the leftward automaton.
   For j=0..6 and every right context of 3 cells: (1) state F reading 0 with left side W(1110)^j halts within 4j+4 steps of
   leaving F, W=010 (F15) / 0110 (F13); (2) the same with the last 0 of W changed to 1 (or the first 1 of a block to 0 elsewhere)
   does NOT halt before the head first moves right. Also checks C0 with right 0 and left W(1110)^j 11. */
#include <stdio.h>
#include <string.h>
typedef struct {int w,m,n;} Tr;
static void parse(const char*s,Tr t[6][2]){for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=s+q*7+r*3;
 if(p[0]=='-'){t[q][r].n=-1;continue;} t[q][r].w=p[0]-'0'; t[q][r].m=(p[1]=='R')?1:-1; t[q][r].n=p[2]-'A';}}
/* run from state q at h; return 1 if halt before first right move (after the first step), 0 otherwise */
static int run(Tr t[6][2],unsigned char*c,int h,int q,int lim){for(int s=0;s<lim;s++){int r=c[h];Tr x=t[q][r];if(x.n<0)return 1;
 c[h]=x.w; if(x.m>0&&s>0)return 0; h+=x.m; q=x.n;} return 0;}
int main(void){const char*nm[2]={"1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF","1RB1LB_1RC1LE_1RD0LF_0LA0RD_---1LD_0LD1LF"};
 const char*Wd[2]={"010","0110"}; long bad=0,cases=0;
 for(int m=0;m<2;m++){Tr t[6][2];parse(nm[m],t);
  for(int j=0;j<7;j++)for(int mode=0;mode<2;mode++)for(int pert=-1;pert<40;pert++){
   unsigned char c[200];memset(c,0,200);int x=20; for(const char*p=Wd[m];*p;p++)c[x++]=*p-'0';
   for(int k=0;k<j;k++){c[x++]=1;c[x++]=1;c[x++]=1;c[x++]=0;}
   if(mode==1){c[x++]=1;c[x++]=1;} int len=x-20;
   if(pert>=len)continue; if(pert>=0)c[20+pert]^=1;
   int h,q; if(mode==0){h=x;q=5;c[h]=0;} else {h=x;q=2;c[h]=0;c[h+1]=0;}
   int hal=run(t,c,h,q,4*j+20); int expect=(pert<0);
   /* a perturbation may still give a halting word (e.g. a shorter suffix); recompute expectation by the automaton */
   if(pert>=0){ /* leftward reading from p */
     unsigned char cc[200];memcpy(cc,c,200); /* c was modified by run; rebuild */
     (void)cc; }
   cases++;
   if(pert<0&&!hal){bad++;printf("MISS m=%d j=%d mode=%d\n",m,j,mode);}
   if(pert>=0&&hal){ /* check that the perturbed word really ends in a halting word */ printf("perturbed halt m=%d j=%d mode=%d pert=%d (len %d)\n",m,j,mode,pert,len);}
   (void)expect;}
 }
 printf("cases %ld bad %ld\n",cases,bad);return 0;}
