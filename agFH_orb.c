/* agFH_orb.c (agent FH): INIT-orbit census for the R-event conditions (M06 rules as in agEL_m06.c, no TM table).
   - every k=2 END (END-B/C/D) at xp: right side c(xp+1..xp+10), left run length r (cells xp-1.. down), and the first later
     E-event e in [xp-2, xp+2] while the pair (xp+2,xp+3) is intact: offset l=e-xp and the rule there;
   - every CH0/CH1: origin of the pair (x,x+1): blank (x+1 > hi before) or a pending k=2 END pair, else OTHER;
   - every TURN with a zero-run of exactly 3 ending at y0 (c(y0-3)=1, y0-2..y0 = 0): n_T and c(y0-7..y0-3) (R1 needs c(y0-5..y0-3)=011, c(y0-6)... );
   usage: orb MAXT [VERB] */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ]; static int H, ST, lo, hi; static uint64_t T;
static void wr(int y,int v){ tp[y]=v; if(y<lo)lo=y; if(y>hi)hi=y; }
#define MP 4096
static int px[MP], pty[MP], pr[MP], pact[MP]; static uint64_t pt[MP]; static char prs[MP][12]; static int np;
static long lhist[3][8][8]; static long r4h[16]; static long endA4;   /* [type B,C,D][l+2][rule] */
static const char *RNM[8]={"CAS0","CASn","BNC","END","CH0","CH1","?","?"};
int main(int argc,char**argv){ setvbuf(stdout,0,_IOLBF,0);
  uint64_t MAXT=strtoull(argv[1],0,10); int VERB=argc>2?atoi(argv[2]):0;
  lo=hi=ORG; wr(ORG-1,1); wr(ORG,1); H=ORG+1; ST='E'; T=7; long ev=0;
  long ch0b=0,ch0p=0,ch0o=0,ch1b=0,ch1p=0,ch1o=0, z3[2]={0,0}, z3r1[2]={0,0}, endk2=0, rhist[3][2][2]={{{0}}};
  while(T<=MAXT){ int r=-1; uint64_t s; ev++;
    if(H<64||H>TSZ-64){ printf("ABORT tape\n"); break; }
    if(ST=='E'){ int x=H;
      /* resolve pending k=2 ENDs whose window this E-event enters */
      for(int i=0;i<np;i++) if(pact[i] && x>=px[i]-2 && x<=px[i]+2){ int ru;
          if(tp[x+1]==1){ if(tp[x+2]==0){ if(tp[x+3]==1){ ru = tp[x+4]?1:0; } else ru=2; } else ru=3; }
          else ru = tp[x-1]?4:5;
          lhist[pty[i]][x-px[i]+2][ru]++; pact[i]=0;
          if(VERB) printf("K2 t=%llu xp=%d type=%c right=%s r=%d l=%d rule=%s\n",(unsigned long long)pt[i],px[i]-ORG,'B'+pty[i],prs[i],pr[i],x-px[i],RNM[ru]); }
      if(tp[x+1]==1){
        if(tp[x+2]==0){
          if(tp[x+3]==1){ int n=0; while(tp[x+4+n]) n++; wr(x,1);wr(x+1,0);wr(x+2,1);wr(x+3,1); for(int i=0;i<n;i++) wr(x+4+i,0); H=x+4+n; s=4+n; }
          else { wr(x,1);wr(x+1,1);wr(x+2,1); H=x+3; s=9; }
        } else {
          int ok = tp[x+3]==1 || tp[x+4]==0 || tp[x+6]==1;
          if(!ok){ printf("XH t=%llu\n",(unsigned long long)T); break; }
          if(tp[x+3]==1){ for(int i=0;i<np;i++) if(pact[i] && px[i]==x+4){ endA4++; printf("ENDA4 t=%llu xp=%d\n",(unsigned long long)T,px[i]-ORG); } int rr=0; while(tp[x+1+rr]) rr++; r4h[rr<15?rr:15]++;
            if(rr==4){ printf("R4near t=%llu x=%d right=",(unsigned long long)T,x-ORG); for(int j=1;j<=12;j++) putchar('0'+tp[x+j]); printf(" hi-x=%d\n",hi-x); } }
          if(tp[x+3]==0){ int ty = tp[x+4]==0?0:(tp[x+5]?2:1); endk2++;
            int rr=0; while(tp[x-1-rr]) rr++;
            if(VERB) { printf("K2L t=%llu left=",(unsigned long long)T); for(int j=x-8;j<x;j++) putchar(48+tp[j]); printf(" a=%d c(xp-2)=%d\n",tp[x-1],tp[x-2]); } if(np<MP){ px[np]=x; pty[np]=ty; pr[np]=rr; pact[np]=1; pt[np]=T; for(int j=0;j<10;j++) prs[np][j]='0'+tp[x+1+j]; prs[np][10]=0; np++; }
            rhist[ty][tp[x+7]][tp[x+8]]++; }
          wr(x,0);wr(x+1,1);wr(x+2,0); H=x-1; ST='D'; s=5; }
      } else {
        int origin = (x+1>hi)?0:-1;
        if(origin<0) for(int i=0;i<np;i++) if(pact[i] && px[i]+2==x) origin=1;
        if(tp[x-1]==1){ if(origin==0) ch0b++; else if(origin==1) ch0p++; else ch0o++;
          if(VERB) printf("CH0 t=%llu x=%d hi-x=%d origin=%d\n",(unsigned long long)T,x-ORG,hi-x,origin);
          wr(x-1,0);wr(x,0);wr(x+1,1); H=x-1; ST='D'; s=5; }
        else { int n=0; while(tp[x-2-2*n]==1&&tp[x-1-2*n]==0) n++;
          if(n>=1&&tp[x-1-2*n]==1){ int m=n-1,b=x-2*m-3; if(origin==0) ch1b++; else if(origin==1) ch1p++; else ch1o++;
            printf("CH1 t=%llu x=%d m=%d\n",(unsigned long long)T,x-ORG,m);
            wr(b,0);wr(b+1,0); for(int y=b+2;y<=x+1;y++) wr(y,1); H=b; ST='D'; s=7+2*m; }
          else { printf("XF t=%llu\n",(unsigned long long)T); break; } }
      }
      /* invalidate pending pairs destroyed by this rule (pair cells no longer 00) */
      for(int i=0;i<np;i++) if(pact[i] && (tp[px[i]+2]||tp[px[i]+3])) { pact[i]=0; if(VERB) printf("K2 xp=%d destroyed without entry\n",px[i]-ORG); }
    } else { int y=H;
      if(tp[y]){ int k=0; while(tp[y-k]) k++; H=y-k; s=k; }
      else if(tp[y-1]){ wr(y-1,0); wr(y,1); H=y-2; s=2; }
      else { int n=0; while(tp[y+1+n]) n++;
        if(tp[y-2]==0 && tp[y-3]==1){ z3[n&1]++; if(tp[y-4]==1&&tp[y-5]==0 && n>=1){ z3r1[n&1]++;
            printf("R1near t=%llu y0=%d nT=%d left=",(unsigned long long)T,y-ORG,n); for(int j=y-14;j<=y;j++) putchar('0'+tp[j]); printf(" hi-y0=%d\n",hi-y); } }
        wr(y-1,1); wr(y,1); for(int i=0;i<n;i++) wr(y+1+i,0); H=y+1+n; ST='E'; s=3+n; }
      for(int i=0;i<np;i++) if(pact[i] && (tp[px[i]+2]||tp[px[i]+3])) { pact[i]=0; if(VERB) printf("K2 xp=%d destroyed by D\n",px[i]-ORG); }
    }
    T+=s;
    if(np>0){ int j=0; for(int i=0;i<np;i++) if(pact[i]){ px[j]=px[i];pty[j]=pty[i];pr[j]=pr[i];pact[j]=1;pt[j]=pt[i];memcpy(prs[j],prs[i],12);j++;} np=j; }
  }
  printf("END-A first-run histogram:"); for(int i=0;i<16;i++) if(r4h[i]) printf(" %d:%ld",i,r4h[i]); printf("\n");
  printf("END-A at xp-4 while a k2 window is pending: %ld\n",endA4);
  printf("DONE t=%llu events=%ld k2ENDs=%ld\n",(unsigned long long)T,ev,endk2);
  printf("CH0: blank=%ld k2pair=%ld other=%ld   CH1: blank=%ld k2pair=%ld other=%ld\n",ch0b,ch0p,ch0o,ch1b,ch1p,ch1o);
  printf("TURN with zero-run exactly 3: nT even=%ld odd=%ld; of these with frozen 0110 and nT>=1 (R1): even=%ld odd=%ld\n",z3[0],z3[1],z3r1[0],z3r1[1]);
  for(int t=0;t<3;t++) printf("k2 END type %c: c(x+7)c(x+8) = 00:%ld 01:%ld 10:%ld 11:%ld\n",'B'+t,rhist[t][0][0],rhist[t][0][1],rhist[t][1][0],rhist[t][1][1]);
  for(int t=0;t<3;t++) for(int l=0;l<5;l++) for(int u=0;u<6;u++) if(lhist[t][l][u]) printf("k2 type %c first entry l=%d rule %s : %ld\n",'B'+t,l-2,RNM[u],lhist[t][l][u]);
  return 0; }
