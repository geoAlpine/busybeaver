/* agEB_chk.c (agent EB): independent check of the AGDZ region semantics on the plain TM.
   Random tapes: C-sentinel | U (R-node tokens) | upper region | (token words / lower regions)... | tail-sentinel.
   Runs F06 exactly and maintains the decomposition by my own reading of AGDZ 2.2 (merges, collisions, M/S splits).
   Every recorded region node must lie in the node set (file argv[1], lines "content:side").
   Reports: node not in set, token contract breaks, entries not E/A/D as claimed, lower left exits not in D,
   E0 steps with the H' pattern on the real tape, F0, C0/F1 inside items.
   Usage: ebchk NODESET NCONF SEED [MAXSTEPS]                                                                     */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char*LWs[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
static const char*RNs[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define KM2 5
#define KMIN 7
#define HS (1<<16)
static char *hs[HS];
static unsigned hf(const char*s){unsigned x=2166136261u;while(*s){x^=(unsigned char)*s++;x*=16777619u;}return x&(HS-1);}
static int inset(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return 1;x=(x+1)&(HS-1);}return 0;}
static void add(const char*s){unsigned x=hf(s);while(hs[x]){if(!strcmp(hs[x],s))return;x=(x+1)&(HS-1);}hs[x]=strdup(s);}
static char *nodeL[20000],*nodeR[20000],*nodel[20000],*noder[20000]; static int nL,nR,nl,nr;
#define TW 6000
static char tp[TW];
typedef struct{int s,n,reg,low;}It;
static It it[400]; static int ni;
static unsigned long long rs=88172645463325252ULL;
static unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)(rs>>11);}
static long cnt_notin=0,cnt_tok=0,cnt_entry=0,cnt_lowL=0,cnt_viol=0,cnt_violtail=0,cnt_halt=0,cnt_chain=0,cnt_nodes=0,
  cnt_merL=0,cnt_merR=0,cnt_coll=0,cnt_epoch=0,cnt_tail=0,cnt_maxst=0,cnt_upA=0,cnt_regadj=0,maxreg=0; long reported=0;
static char ORIG[8192];
static int itemat(int p){for(int i=0;i<ni;i++) if(p>=it[i].s&&p<it[i].s+it[i].n) return i; return -1;}
static void dumptape(const char*why,int h,int st){ if(reported++>=40) return;
  printf("CEX %s head=%d st=%c\n  start: %s\n  now:",why,h,"ABCDEF"[st],ORIG);
  for(int i=0;i<ni;i++){ printf(" [%s",it[i].reg?(it[i].low?"low ":"UP "):"tok "); for(int k=0;k<it[i].n;k++) putchar(tp[it[i].s+k]); printf("]@%d",it[i].s); } printf("\n"); }
static int tokw(const char*c,int p,int n,int side){
  if(side=='R'){ for(int k=14;k>=0;k--){int l=strlen(RNs[k]); if(p+l<=n&&!strncmp(c+p,RNs[k],l)) return l;} }
  else { for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(p+l<=n&&!strncmp(c+p,LWs[k],l)) return l;} } return 0; }
static It outp[400]; static int no;
static void piece_region(int s,int n,int side,int low,int domid){
  char c[512]; memcpy(c,tp+s,n); c[n]=0;
  if(domid){ for(int p=KM2;p<n;p++){ int q=p,cnt=0,w; while(q<n&&(w=tokw(c,q,n,side))&&q+w<=n-KM2){q+=w;cnt++;}
      if(cnt>=1&&n-q>=KM2){ piece_region(s,p,side,low,1); int r=p; while(r<q){ int w2=tokw(c,r,n,side); outp[no++]=(It){s+r,w2,0,0}; r+=w2; }
        piece_region(s+q,n-q,side,1,0); return; } } }
  int m=n; int ntail=0; int tl[64];
  if(side=='L'){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){int l=strlen(LWs[k]); if(m-l>=KMIN&&!strncmp(c+m-l,LWs[k],l)){ m-=l; tl[ntail++]=l; again=1; break; } } } }
  outp[no++]=(It){s,m,1,low}; int r=s+m; for(int k=ntail-1;k>=0;k--){ outp[no++]=(It){r,tl[k],0,0}; r+=tl[k]; } }
static void record(int i,int side,int h,int st){
  no=0; piece_region(it[i].s,it[i].n,side,it[i].low,1);
  for(int k=0;k<no;k++) if(outp[k].reg){ char b[600]; memcpy(b,tp+outp[k].s,outp[k].n); int L=outp[k].n;
      b[L]=':'; b[L+1]=outp[k].low?side+32:side; b[L+2]=0; cnt_nodes++; if(!inset(b)){ cnt_notin++; char w[700]; sprintf(w,"NOTIN %s",b); dumptape(w,h,st); } }
  memmove(it+i+no,it+i+1,(ni-i-1)*sizeof(It)); memcpy(it+i,outp,no*sizeof(It)); ni+=no-1;
  int nreg=0; for(int k=0;k<ni;k++) nreg+=it[k].reg; if(nreg>maxreg) maxreg=nreg; }
static int isRN(const char*c,int n){ for(int k=0;k<15;k++) if((int)strlen(RNs[k])==n&&!strncmp(c,RNs[k],n)) return 1; return 0; }
static int isLW(const char*c,int n){ for(int k=0;k<8;k++) if((int)strlen(LWs[k])==n&&!strncmp(c,LWs[k],n)) return 1; return 0; }
static void put(int*p,const char*s,int reg,int low){ int n=strlen(s); memcpy(tp+*p,s,n); it[ni++]=(It){*p,n,reg,low}; *p+=n;
  int o=strlen(ORIG); if(o<8000) sprintf(ORIG+o," [%s%s]",reg?(low?"low ":"UP "):"",s); }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"r"); char line[600];
  while(fscanf(f,"%599s",line)==1){ add(line); int L=strlen(line); char sd=line[L-1]; char*c=strdup(line); c[L-2]=0;
    if(sd=='L') nodeL[nL++]=c; else if(sd=='R') nodeR[nR++]=c; else if(sd=='l') nodel[nl++]=c; else noder[nr++]=c; } fclose(f);
  long NC=atol(argv[2]); rs^=strtoull(argv[3],0,10)*0x9E3779B97F4A7C15ULL; long MAXST=argc>4?atol(argv[4]):200000;
  long totsteps=0;
  for(long cf=0;cf<NC;cf++){
    ni=0; ORIG[0]=0; for(int k=0;k<TW;k++) tp[k]=(rnd()&1)+'0';
    int p=200; int nu=rnd()%7; for(int k=0;k<nu;k++) put(&p,RNs[rnd()%15],0,0);
    int nitems=1+rnd()%(getenv("NIT")?atoi(getenv("NIT")):8); int hb=rnd()%nitems; int dirin=rnd()%2;
    int hstart=-1,st0=0;
    for(int k=0;k<nitems;k++){
      int rside = (k<hb)||(k==hb&&dirin==1);
      if(k==0||rnd()%3==0){
        if(k==0){ char*c= rside? nodeR[rnd()%nR] : nodeL[rnd()%nL]; if(k==hb){ if(dirin){ hstart=p+strlen(c)-1; st0=3;} else {hstart=p; st0=4;} } put(&p,c,1,0); }
        else { char*c= rside? noder[rnd()%nr] : nodel[rnd()%nl]; if(k==hb){ if(dirin){ hstart=p+strlen(c)-1; st0=3;} else {hstart=p; st0=(rnd()%2)?4:0;} } put(&p,c,1,1); }
      } else {
        int nt=1+rnd()%3; for(int j=0;j<nt;j++){ const char*c= rside? RNs[rnd()%15] : LWs[rnd()%8];
          if(k==hb&&j==0){ if(dirin){ hstart=p+strlen(c)-1; st0=3; nt=1; } else { hstart=p; st0=4; } }
          put(&p,c,0,0); if(k==hb&&dirin) break; } }
    }
    { int o=strlen(ORIG); sprintf(ORIG+o," | head %d state %c",hstart,"ABCDEF"[st0]); }
    int h=hstart, st=st0; int cur=itemat(h); long t=0; int stop=0;
    while(!stop&&t<MAXST){
      int r=tp[h]-'0';
      if(cur<0) break;
      if(st==5&&r==0){ cnt_halt++; dumptape("HALT",h,st); break; }
      if((st==2&&r==0)||(st==5&&r==1)){ cnt_chain++; dumptape("CHAIN",h,st); }
      if(st==4&&r==0){ char w[7]; for(int k=1;k<=6;k++) w[k-1]=tp[h+k]; int bad=w[0]=='1'&&w[1]=='1'&&w[2]=='0'&&w[3]=='1'&&w[5]=='0';
        if(bad){ int last=it[ni-1].s+it[ni-1].n; if(h+6>=last){ cnt_violtail++; if(cnt_violtail<=4){ printf("NEARTAIL item=%s E0@%d lastend=%d w=%.6s\n",it[cur].reg?(it[cur].low?"low":"UP"):"tok",h,last,w); dumptape("NEARTAIL",h,st);} } else { cnt_viol++; dumptape("HPRIME",h,st); } } }
      tp[h]='0'+Wr[st][r]; int nh=h+Mv[st][r]; st=Nx[st][r]; t++; totsteps++;
      It I=it[cur];
      if(nh>=I.s&&nh<I.s+I.n){ h=nh; continue; }
      int left = nh<I.s;
      if(!I.reg){
        if(left){ if(st!=3||!isLW(tp+I.s,I.n)){ cnt_tok++; dumptape("TOKEN-LEFT-EXIT",nh,st);} }
        else { if(st!=4||!isRN(tp+I.s,I.n)){ cnt_tok++; dumptape("TOKEN-RIGHT-EXIT",nh,st);} }
        h=nh; int j=itemat(h); if(j<0){ if(left) cnt_epoch++; else cnt_tail++; stop=1; break; }
        cur=j; continue; }
      if(left){
        if(st==3){ record(cur,'L',nh,st); h=nh; int j=itemat(h); if(j<0){ cnt_epoch++; stop=1; break; } cur=j; continue; }
        if(I.low){ cnt_lowL++; dumptape("LOWER-LEFT-EXIT-NOT-D",nh,st); }
        int j=itemat(nh); if(j<0){ cnt_epoch++; stop=1; break; }
        if(it[j].reg){ cnt_regadj++; dumptape("LEFT-MERGE-INTO-REGION",nh,st); break; }
        if(!isRN(tp+it[j].s,it[j].n)){ cnt_tok++; dumptape("LEFT-MERGE-TOKEN-NOT-RNODE",nh,st); }
        cnt_merL++; it[cur].s=it[j].s; it[cur].n+=it[j].n; memmove(it+j,it+j+1,(ni-j-1)*sizeof(It)); ni--; cur=j; h=nh; continue; }
      else {
        if(st==4){ record(cur,'R',nh,st); h=nh; int j=itemat(h); if(j<0){ cnt_tail++; stop=1; break; } cur=j; continue; }
        int j=itemat(nh); if(j<0){ cnt_tail++; stop=1; break; }
        if(it[j].reg){
          cnt_coll++; if(st!=0||!it[j].low){ cnt_upA++; dumptape("COLLISION-NOT-A-OR-NOT-LOWER",nh,st); }
          record(cur,'R',nh,st); h=nh; cur=itemat(h); continue; }
        if(st!=0){ cnt_upA++; dumptape("RIGHT-MERGE-NOT-A",nh,st); }
        if(!isLW(tp+it[j].s,it[j].n)){ cnt_tok++; dumptape("RIGHT-MERGE-TOKEN-NOT-LWORD",nh,st); }
        cnt_merR++; it[cur].n+=it[j].n; memmove(it+j,it+j+1,(ni-j-1)*sizeof(It)); ni--; h=nh; continue; }
    }
    if(t>=MAXST) cnt_maxst++;
  }
  printf("SUMMARY configs=%ld steps=%ld nodes_recorded=%ld NOTIN=%ld tokenbreak=%ld lowerLeftNotD=%ld leftMergeIntoRegion=%ld "
    "Hviol=%ld Hviol_near_tail=%ld halts=%ld chain=%ld merL=%ld merR=%ld coll=%ld collOrMergeBad=%ld stop_epoch=%ld stop_tail=%ld maxsteps=%ld maxregions=%ld\n",
    NC,totsteps,cnt_nodes,cnt_notin,cnt_tok,cnt_lowL,cnt_regadj,cnt_viol,cnt_violtail,cnt_halt,cnt_chain,cnt_merL,cnt_merR,cnt_coll,cnt_upA,cnt_epoch,cnt_tail,cnt_maxst,maxreg);
  return 0; }
