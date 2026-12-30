/* agent DO: independent checks for #13 = 1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC
   modes:
     orbit N          : run from blank N steps, count creation-times of words strictly right/left
     win S W T        : exhaustive window check, start state S (0..5), window W cells, T steps
     macro            : brute-force the E macro table
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* table parsed from the string at runtime */
static const char *M = "1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC";
static int WR[6][2], MV[6][2], NX[6][2]; /* NX=-1 halt */
static void parse(void){
  for(int s=0;s<6;s++)for(int r=0;r<2;r++){
    const char *p=M+s*7+r*3;
    if(p[0]=='-'){NX[s][r]=-1;WR[s][r]=0;MV[s][r]=0;continue;}
    WR[s][r]=p[0]-'0'; MV[s][r]=(p[1]=='R')?1:-1; NX[s][r]=p[2]-'A';
  }
}
static int match(const unsigned char *t,int a,const char *w){
  for(int i=0;w[i];i++) if(t[a+i]!=w[i]-'0') return 0; return 1;
}
/* any window strictly right of head h fully inside [0,n) */
static int anyR(const unsigned char *t,int n,int h,const char *w){
  int L=strlen(w); for(int a=h+1;a+L<=n;a++) if(match(t,a,w)) return 1; return 0;
}
static int anyL(const unsigned char *t,int n,int h,const char *w){
  int L=strlen(w); for(int a=0;a+L-1<=h-1;a++) if(match(t,a,w)) return 1; return 0;
}
enum {F_00001=1,F_0110001=2,F_00011=4,F_001011001=8,F_111=16,F_100L=32,F_K13=64,F_HALT=128};
static int flags(const unsigned char *t,int n,int h,int s){
  int f=0;
  if(anyR(t,n,h,"00001"))f|=F_00001;
  if(anyR(t,n,h,"0110001"))f|=F_0110001;
  if(anyR(t,n,h,"00011"))f|=F_00011;
  if(anyR(t,n,h,"001011001"))f|=F_001011001;
  if(anyR(t,n,h,"111"))f|=F_111;
  if(anyL(t,n,h,"100"))f|=F_100L;
  if(s==4 && t[h]==0 && h+6<n && match(t,h+1,"110001")) f|=F_K13;
  if(s==3 && t[h]==1) f|=F_HALT;
  return f;
}
static long viol[16];
static void report(int k,const char *msg,int s0,const unsigned char *t0,int n,int h0,int tau){
  viol[k]++;
  if(viol[k]<=100000){ printf("VIOL %s: start %c h=%d tau=%d tape=",msg,'A'+s0,h0,tau);
    for(int i=0;i<n;i++)putchar('0'+t0[i]); putchar('\n'); }
}
int main(int argc,char**argv){
  parse();
  if(argc<2)return 1;
  if(!strcmp(argv[1],"orbit")){
    long N=atol(argv[2]); int n=400000; unsigned char *t=calloc(n,1); int h=n/2,s=0;
    const char *wd[7]={"00001","0110001","00011","001011001","111","100","110001"};
    int isL[7]={0,0,0,0,0,1,0};
    static unsigned char *mt[7]; long cntR[7]={0},inc[7]={0},maxc[7]={0};
    for(int k=0;k<7;k++)mt[k]=calloc(n,1);
    long stp;
    for(stp=0;stp<N;stp++){
      int r=t[h]; if(NX[s][r]<0){printf("HALT at %ld\n",stp);break;}
      t[h]=WR[s][r];
      for(int k=0;k<7;k++){ int L=strlen(wd[k]);
        for(int a=h-L+1;a<=h;a++){ int m=match(t,a,wd[k]); if(m!=mt[k][a]){
            /* position a changes; is it currently counted? right: a>=h+1 never; left: a+L-1<=h-1 never */
            mt[k][a]=m; } } }
      int nh=h+MV[s][r];
      for(int k=0;k<7;k++){ int L=strlen(wd[k]); long before=cntR[k];
        if(!isL[k]){ if(nh>h) cntR[k]-=mt[k][nh]; else cntR[k]+=mt[k][h]; }
        else { if(nh>h) cntR[k]+=mt[k][h-L+1]; else cntR[k]-=mt[k][h-L]; }
        if(cntR[k]>before)inc[k]++; if(cntR[k]>maxc[k])maxc[k]=cntR[k]; }
      h=nh; s=NX[s][r];
      if(h<20||h>n-20){printf("tape overflow\n");break;}
    }
    /* recompute from scratch at the end as a cross-check of the incremental counts */
    for(int k=0;k<7;k++){ int L=strlen(wd[k]); long c=0;
      for(int a=10;a+L<n-10;a++){ int m=match(t,a,wd[k]); if(isL[k]? (a+L-1<=h-1):(a>=h+1)) c+=m; }
      printf("%-10s %s: creation steps %ld, max count %ld, final %ld (recomputed %ld)\n",wd[k],isL[k]?"strictly-left":"strictly-right",inc[k],maxc[k],cntR[k],c); }
    printf("steps %ld\n",stp);
    return 0;
  }
  if(!strcmp(argv[1],"macro")){
    /* for E at p=4 in a 10-cell tape, run until E again (or halt), at most 8 steps; print table by context */
    for(int code=0;code<(1<<9);code++){
      unsigned char t[9]; for(int i=0;i<9;i++)t[i]=(code>>i)&1;
      int h=4,s=4,k; char out[64]; int halted=0;
      for(k=0;k<8;k++){ int r=t[h]; if(NX[s][r]<0){halted=1;break;} t[h]=WR[s][r]; h+=MV[s][r]; s=NX[s][r]; if(h<0||h>8)break; if(s==4)break; }
      if(!halted && (s!=4||h<0||h>8)) continue;
      /* print: original c(2..8), result */
      printf("orig ");for(int i=0;i<9;i++)putchar('0'+((code>>i)&1));
      if(halted) printf("  HALT after %d\n",k+1);
      else { printf("  -> ");for(int i=0;i<9;i++)putchar('0'+t[i]); printf(" E at %+d, %d steps\n",h-4,k+1);}
    }
    return 0;
  }
  if(!strcmp(argv[1],"win")){
    int S=atoi(argv[2]), n=atoi(argv[3]), T=atoi(argv[4]);
    static unsigned char t0[64],t[64]; static int fl[200]; static int st[200],hd[200];
    long configs=0,steps=0;
    for(int h0=0;h0<n;h0++) for(long code=0;code<(1L<<n);code++){
      for(int i=0;i<n;i++)t0[i]=(code>>i)&1;
      memcpy(t,t0,n); int h=h0,s=S; int tau;
      configs++;
      for(tau=0;tau<=T;tau++){
        st[tau]=s;hd[tau]=h; fl[tau]=flags(t,n,h,s);
        if(fl[tau]&F_HALT) break;
        if(tau==T)break;
        int r=t[h]; t[h]=WR[s][r]; h+=MV[s][r]; s=NX[s][r]; steps++;
        if(h<0||h>=n){ tau++; st[tau]=-1; break; }
      }
      int last=tau; if(last>T)last=T; if(st[last]==-1) last--; /* last valid config index */
      /* (a) halt at tau>=5 => 00001 right at tau-5 */
      for(int k=0;k<=last;k++){
        if((fl[k]&F_HALT)&&k>=6&&!(fl[k-5]&F_00001)) report(0,"halt-without-00001",S,t0,n,h0,k);
      }
      /* (b) first 00001 at k>=6 => K13 at k-5 */
      { int seen=0; for(int k=0;k<=last;k++){ if(fl[k]&F_00001){ if(!seen&&k>=6&&!(fl[k-5]&F_K13)) report(1,"first00001-not-K13",S,t0,n,h0,k); seen=1; } } }
      /* (c) K13 at k>=3 => 0110001 at k-1 or k-3 */
      for(int k=3;k<=last;k++) if((fl[k]&F_K13)&&!(fl[k-1]&F_0110001)&&!(fl[k-3]&F_0110001)) report(2,"K13-without-0110001",S,t0,n,h0,k);
      /* (d) 111 strictly right first at k>=2 */
      { int seen=fl[0]&F_111; for(int k=1;k<=last;k++){ if(fl[k]&F_111){ if(!seen&&k>=3) report(3,"111R-created",S,t0,n,h0,k); seen=1; } } }
      /* (e) 100 strictly left first at k>=2 */
      { int seen=fl[0]&F_100L; for(int k=1;k<=last;k++){ if(fl[k]&F_100L){ if(!seen&&k>=2) report(4,"100L-created",S,t0,n,h0,k); seen=1; } } }
      /* (f) DN: first W at k>=13 with no H/111 at any time <=k */
      { int bad=0; for(int k=0;k<=last;k++){ if(fl[k]&(F_00011|F_001011001|F_111)) {bad=1;}
          if(fl[k]&(F_00001|F_0110001)){ if(!bad&&k>=14) report(5,"DN-W-without-H",S,t0,n,h0,k); break; } } }
      /* (g) same but 0110001 alone, lookback 13, W-minimality only for 0110001 & 00001 */
    }
    printf("start %c n=%d T=%d configs %ld steps %ld | viol halt %ld first00001 %ld K13 %ld 111R %ld 100L %ld DN %ld\n",
      'A'+S,n,T,configs,steps,viol[0],viol[1],viol[2],viol[3],viol[4],viol[5]);
    return 0;
  }
  return 1;
}
