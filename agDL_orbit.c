/* agDL_orbit.c (agent DL, 2026-12-31): orbit check of AGCZ Lemma H / Lemma Z branch structure for F06.
 * Usage: agDL_orbit STEPS. For every step that makes a Z- or H-window (length 5) newly strictly right of the head,
 * classify by the predecessor steps exactly as in the hand proofs; count H' events (E0 with right side 1101). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TAPE (1u<<20)
static const char *M="1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
static int wr[6][2],mv[6][2],nx[6][2]; static uint8_t tp[TAPE];
#define HL 64
typedef struct {int q,r; int64_t h;} St; static St hist[HL]; /* hist[t%HL] = state/read/pos at time t (before step t) */
static int win(int64_t s,const char*w){for(int i=0;w[i];i++) if(tp[s+i]!=w[i]-'0') return 0; return 1;}
int main(int argc,char**argv){
  for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=M+q*7+r*3; if(p[0]=='-'){nx[q][r]=-1;continue;} wr[q][r]=p[0]-'0';mv[q][r]=p[1]=='R'?1:-1;nx[q][r]=p[2]-'A';}
  uint64_t N=strtoull(argv[1],0,10); int64_t h=TAPE/2; int q=0;
  const char *Z[2]={"01100","11100"}, *H[2]={"00100","00110"};
  long nZ=0,nH=0,nHe0=0,nHb0=0,bad=0,hp=0,hpbad=0; long firstZ=-1,firstH=-1; long nH2=0;
  for(uint64_t t=0;t<N;t++){
    int r=tp[h];
    if(q==4&&r==0&&win(h+1,"1101")){hp++; if(tp[h+6]==0)hpbad++;}
    hist[t%HL]=(St){q,r,h};
    if(nx[q][r]<0){printf("HALT t=%llu\n",(unsigned long long)t);return 0;}
    int qq=q; tp[h]=wr[qq][r]; h+=mv[qq][r]; q=nx[qq][r];
    if(mv[qq][r]<0 && t>=1){ /* now time t+1, head h, window at h+1 contains written cell */
      for(int i=0;i<2;i++) if(win(h+1,H[i])){ nH++; if(firstH<0)firstH=t+1;
        St s1=hist[t%HL], s2=hist[(t-1)%HL], s3=hist[(t-2)%HL];
        if(!(s1.q==0&&s1.r==1&&s1.h==h+1)) {bad++;printf("H: step not A1 t=%llu\n",(unsigned long long)t);}
        else if(!(s2.q==2&&s2.r==1&&s2.h==h)) {bad++;printf("H: A not from C1 t=%llu\n",(unsigned long long)t);}
        else if(s3.q==1&&s3.r==0&&s3.h==h+1) nHb0++;
        else if(s3.q==4&&s3.r==0&&s3.h==h-1) nHe0++;
        else {bad++;printf("H: C not from B0/E0 t=%llu\n",(unsigned long long)t);} }
      for(int i=0;i<2;i++) if(win(h+1,Z[i])){ nZ++; if(firstZ<0)firstZ=t+1; }
      if(win(h+1,"0110100")||win(h+1,"0110110")) nH2++;
    }
  }
  printf("steps=%llu Hcreations=%ld (viaE0 %ld, viaB0 %ld) Zcreations=%ld firstH=%ld firstZ=%ld bad=%ld Hprime(E0,1101)=%ld with ?0=%ld H2creations=%ld\n",
    (unsigned long long)N,nH,nHe0,nHb0,nZ,firstH,firstZ,bad,hp,hpbad,nH2);
  return 0;}
