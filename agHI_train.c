/* agHI_train.c (agent HI, 2027-01-02): local check of the "train" automaton of AGHI §4 (R1 reduction).
 * For every word u (|u| = N, all 2^N) that can follow an A-event at the end of an AFP of >= 2 pairs (left context
 * x-5..x-1 = 1 0 1 0 1, cells left of x-5 and right of u UNKNOWN), run the M08 event system of agHC_sev.c (no macros)
 * until the first classified event, and compare with the hand automaton.  Reading an unknown cell = ESC.
 * Classes: BCH2, BCHL (B chain of odd length >= 5), A0R(P), A0F, A1R, BASE2 (a new AFP end with >= 2 pairs), ESC, X08.
 * usage: agHI_train Nmin Nmax   */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {SA,SB,SC,SF};
static int c[400], kn[400]; static int esc;
static int R(int i){ if(i<0||i>=400||!kn[i]){ esc=1; return 0; } return c[i]; }
static void W(int i,int v){ if(i<0||i>=400||!kn[i]){ esc=1; return; } c[i]=v; }
enum {O_BCH2,O_BCHL,O_A0R,O_A0F,O_A1R,O_BASE2,O_ESC,O_X08,O_LONG};
static const char*ON[]={"BCH2","BCHL","A0R","A0F","A1R","BASE2","ESC","X08","LONG"};
static int sim(const int*u,int N,int*Pout){
  memset(c,0,sizeof c); memset(kn,0,sizeof kn); esc=0;
  int x=100; int v[5]={1,0,1,0,1}; for(int i=0;i<5;i++){ kn[x-5+i]=1; c[x-5+i]=v[i]; }
  for(int i=0;i<N;i++){ kn[x+i]=1; c[x+i]=u[i]; }
  int st=SA,h=x; char last='P'; int lastP=2;
  for(int ev=0;ev<400;ev++){
    switch(st){
    case SC: if(R(h)){ int k=h; while(R(k)&&!esc) k--; if(esc) return O_ESC; h=k; last='W'; break; }
      if(!R(h+1)){ if(esc) return O_ESC; return O_X08; }
      if(R(h+2)){ W(h,1); h+=3; st=SF; last='D'; } else if(R(h+3)){ W(h,1); h+=2; last='S'; } else { W(h,1); h+=3; last='K'; }
      if(esc) return O_ESC; break;
    case SF: if(!R(h)){ if(esc) return O_ESC; W(h,1); h++; st=SA; last='f'; break; }
      { int k=h; while(R(k)&&!esc) k--; if(esc) return O_ESC; int L=h-k; for(int i=h;i>k;i-=2) W(i,0); h=k; if(L&1){ st=SB; last='1'; } else { st=SF; last='2'; } } break;
    case SA: if(R(h)&&!R(h+1)){ if(esc) return O_ESC; int P=0; while(R(h)&&!R(h+1)&&!esc){ W(h,0); W(h+1,1); h+=2; P++; if(P>=2) return O_BASE2; } if(esc) return O_ESC; last='P'; lastP=P; if(P>=2) return O_BASE2; break; }
      if(esc) return O_ESC;
      if(R(h)){ if(esc) return O_ESC; if(last=='f') return O_A1R; W(h,0); h++; st=SF; last='a'; }
      else { if(!R(h+1)&&!esc){ if(last=='P'){ *Pout=lastP; return O_A0R; } return O_A0F; } if(esc) return O_ESC; W(h,1); h++; st=SB; last='o'; }
      break;
    case SB: if(!R(h)){ if(esc) return O_ESC; R(h-1); W(h,1); h--; st=SC; last='z'; if(esc) return O_ESC; break; }
      { int k=h; while(R(k)&&!esc) k--; if(esc) return O_ESC; int L=h-k; if(!(L&1)) return O_BCH2; if(L>=5) return O_BCHL;
        for(int i=h-1;i>k;i-=2) W(i,0); h=k; st=SF; last='b'; } break;
    }
    if(esc) return O_ESC;
  }
  return O_LONG;
}
/* the hand automaton of AGHI §4 */
static int aut(const int*u,int N,int*Pout){
  int i=0, rho=1, s11, P=2;
  if(N<1) return O_ESC;
  s11 = (u[0]==1);
  for(;;){
    if(s11){ /* u[i],u[i+1] = 1 1 */
      if(i+3>=N) return O_ESC;
      int a=u[i+2], b=u[i+3];
      if(a==0&&b==1) return (rho%2==0)? O_BCH2 : O_BCHL;
      if(a==0&&b==0) return O_A0F;
      if(a==1&&b==1) return O_A1R;
      /* a=1,b=0 */
      if(i+4>=N) return O_ESC;
      if(u[i+4]==0){ i+=4; rho+=4; s11=0; P=1; continue; }
      if(i+5>=N) return O_ESC;
      if(u[i+5]==1){ i+=4; rho+=4; s11=1; P=1; continue; }
      return O_BASE2;
    } else { /* u[i] = 0 */
      if(i+1>=N) return O_ESC;
      if(u[i+1]==0){ *Pout=P; return O_A0R; }
      if(i+2>=N) return O_ESC;
      if(u[i+2]==1){ i+=1; rho+=1; s11=1; continue; }
      return O_BASE2;
    }
  }
}
int main(int argc,char**argv){
  int N0=argc>1?atoi(argv[1]):4, N1=argc>2?atoi(argv[2]):16;
  for(int N=N0;N<=N1;N++){ long tot=0,agree=0,cnt[9]={0},bad=0; int u[32];
    for(long m=0;m<(1L<<N);m++){ for(int i=0;i<N;i++) u[i]=(m>>(N-1-i))&1;
      if(u[0]==1&&(N<2||u[1]==0)) continue;   /* not an AFP end */
      int P1=0,P2=0; int a=sim(u,N,&P1), b=aut(u,N,&P2); tot++; cnt[a]++;
      if(a==b && (a!=O_A0R||P1==P2)) agree++; else if(bad++<10){ printf("MISMATCH N=%d u=",N); for(int i=0;i<N;i++) putchar('0'+u[i]); printf(" sim=%s(P%d) aut=%s(P%d)\n",ON[a],P1,ON[b],P2); } }
    printf("N=%d words=%ld agree=%ld  sim classes:",N,tot,agree); for(int k=0;k<9;k++) if(cnt[k]) printf(" %s=%ld",ON[k],cnt[k]); printf("\n"); }
  return 0; }
