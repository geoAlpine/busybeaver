/* agDG_gen.c (agent DG): falsification test of AGDD Theorem DD in a generalized setting.
   The proof of Theorem DD uses only: (i) no closed run at t=0, (ii) Fact 1 at t=0 (A reads 0 with a 0 on its right),
   (iii) the transition table. So it should hold for F15 started in A at x0 with all cells <= x0+1 equal to 0 and an
   ARBITRARY right side. Claim tested: the first non-exempt N1 failure, any halt, and any F13/F15 divergence
   (lockstep, Lemma EQ) are each preceded by a (G1) or (G2) event. Also: every A1 at time>=4 before the first G event has
   left run == 2 (mod 3).
   usage: agDG_gen seed trials steps density_percent [nobreak] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef W
#define W 1200
#endif
static const char *M15="1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static const char *M13="1RB1LB_1RC1LE_1RD0LF_0LA0RD_---1LD_0LD1LF";
typedef struct {int w,m,n;} Tr; /* n=-1 halt */
static void parse(const char*s,Tr t[6][2]){for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=s+q*7+r*3;
 if(p[0]=='-'){t[q][r].n=-1;continue;} t[q][r].w=p[0]-'0'; t[q][r].m=(p[1]=='R')?1:-1; t[q][r].n=p[2]-'A';}}
static unsigned long long rs=88172645463325252ULL; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)rs;}
static int runlen(const unsigned char*c,int e){int L=0;while(e>=0&&c[e]){L++;e--;}return L;}
static int fullM(const unsigned char*c,int h){int M=0;for(int b=1;b<h;b++) if(c[b]==0&&c[b-1]==1){if(runlen(c,b-1)%3==1)M++;}return M;}
int main(int argc,char**argv){
 unsigned long long seed=atoll(argv[1]); long trials=atol(argv[2]); long steps=atol(argv[3]); int dens=atoi(argv[4]); int nobreak=argc>5;
 rs^=seed*0x9E3779B97F4A7C15ULL; Tr t15[6][2],t13[6][2]; parse(M15,t15); parse(M13,t13);
 static unsigned char c[W],d[W];
 long viol=0, nfail=0, nhalt=0, ndiv=0, nG=0, a1bad=0, recmis=0, trialsG=0;
 for(long tr=0;tr<trials;tr++){
  int x0=W/2; memset(c,0,W); for(int x=x0+2;x<W;x++) c[x]=(rnd()%100)<(unsigned)dens; memcpy(d,c,W);
  int h=x0,q=0,h3=x0,q3=0; int M=0; long firstG=-1; int diverged=0; int prevq=-1,prevr=-1; int failed=0;
  for(long t=0;t<steps;t++){
   if(h<5||h>W-5) break;
   int r=c[h];
   int exempt=(q==3&&r==0&&prevq==3&&prevr==1);
   if(t%97==0){int fm=fullM(c,h); if(fm!=M){recmis++; M=fm;}}
   /* G events */
   if(q==5&&r==0&&c[h-1]==0&&c[h-2]==1){int L=runlen(c,h-2); if(L%3==2){nG++; if(firstG<0)firstG=t;}}
   if(q==0&&r==1&&c[h-1]==1&&c[h-2]==1&&c[h-3]==0&&c[h-4]==1){int L=runlen(c,h-4); if(L%3==2){nG++; if(firstG<0)firstG=t;}}
   if(q==0&&r==1&&t>=4&&firstG<0){int L=runlen(c,h-1); if(L%3!=2){a1bad++; if(a1bad<5)printf("A1 run %d at t=%ld trial %ld\n",L,t,tr);}}
   if(!exempt&&M>0){ if(!nobreak || !failed){nfail++; if(firstG<0||firstG>t){viol++; if(viol<10)printf("VIOL N1 trial %ld t=%ld\n",tr,t);}} failed=1; if(!nobreak) break;}
   Tr x=t15[q][r];
   if(x.n<0){nhalt++; if(firstG<0){viol++; if(viol<10)printf("VIOL halt trial %ld t=%ld\n",tr,t);} break;}
   /* F13 lockstep */
   if(!diverged){Tr y=t13[q3][d[h3]]; if(y.n<0||y.w!=x.w||y.m!=x.m||h3!=h){diverged=1; ndiv++; if(firstG<0){viol++; if(viol<10)printf("VIOL div trial %ld t=%ld\n",tr,t);}}
     else {d[h3]=y.w; h3+=y.m; q3=y.n;}}
   /* step F15 with incremental M */
   c[h]=x.w;
   if(x.m<0){ if(c[h-1]==0&&c[h-2]==1&&runlen(c,h-2)%3==1) M--; }
   else { if(c[h]==0&&c[h-1]==1&&runlen(c,h-1)%3==1) M++; }
   prevq=q; prevr=r; h+=x.m; q=x.n;
  }
  if(firstG>=0) trialsG++;
 }
 printf("trials %ld  trials_with_G %ld  G_events %ld  N1_fail %ld  halts %ld  F13_div %ld  A1_bad_before_G %ld  recount_mismatch %ld  VIOLATIONS %ld\n",
   trials,trialsG,nG,nfail,nhalt,ndiv,a1bad,recmis,viol);
 return 0;}
