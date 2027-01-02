/* agHD_ckd.c (agent HD, 2027-01-02): adversarial check of the macro branches of agGB_m08r.c / agHB_ckh.c
 * (ROLL, single CK, single CKM, and the acceleration CK^d = Lemma CKD, with its digit cap) against a plain TM.
 *
 * For random tapes built around a pivot (random digit words, optional marker 0 1101, random junk left of L and right of R,
 * including junk that imitates digits / markers / junctions), the macro branch is copied VERBATIM from agGB_m08r.c
 * (lines 108-180; only setc/c/t renamed onto a copy of the tape, logging removed, the cap 120 made a parameter CAP).
 * It gives a predicted tape and a predicted time dt.  The plain TM (table 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB,
 * written here independently) is then run from the original tape for exactly dt steps: it must not halt, and must be in
 * state C on the same cell with the whole tape equal to the prediction.  Additionally, the TM must NOT be at a C-event
 * on that cell with the predicted tape at any earlier time (so dt is not an overcount by a whole cycle either -- this
 * is implied by determinism if the first check passes, but it is cheap).
 *
 *   agHD_ckd NTRIALS SEED CAP FL      FL as in agGB_m08r: 1 CK, 2 CK^d, 16 CKM/marker, 256 ROLL
 * Output: counts per branch, and the first few mismatches.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64; typedef unsigned __int128 u128;
#define N 4096
#define ORG 2048
static unsigned char c[N], c0[N], tm[N];
static int CAP=120;
static u64 rs=88172645463325252ull; static u64 rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }
static void setc(long i,int v){ c[i]=(unsigned char)v; }
static int pc(u128 x){ int s=0; while(x){ s+=(int)(x&1); x>>=1; } return s; }
enum {SA=0, SB=1, SC=2, SF=5};
/* returns branch id (0 none, 1 ROLL, 2 CKM single, 3 CK^d, 4 CK single) and adds the time to *tt */
static int macro(long h,int FL,u128*tt){ u128 t=0; int br=0;
      if((FL&256) && c[h+1]&&c[h+2]&&c[h+3]&&c[h+4]){
        long p=h-1; int n=0; while(c[p]&&c[p-1]&&c[p-2]&&c[p-3]){ n++; p-=4; }
        int Lok = (!c[p-3]&&c[p-2]&&!c[p-1]&&c[p]);
        long q=h+5; int k=0; while(c[q]&&c[q+1]&&!c[q+2]&&c[q+3]){ k++; q+=4; }
        int Rend = (k>=1 && !c[q] && c[q+1]); if(Rend) for(long j=q+2;j<N-8;j++) if(c[j]){ Rend=0; break; }
        if(Lok&&Rend){
          long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }
          setc(pp-1,1); setc(pp-3,1);
          long qq=h+5; for(int i=0;i<k;i++){ setc(qq+2,1); qq+=4; }
          setc(qq,1); setc(qq+1,1); setc(qq+2,0); setc(qq+3,1); setc(qq+4,0); setc(qq+5,1);
          t += 62 + 8*(u128)n + 14*(u128)k; br=1; goto out; }
      }
      if((FL&1) && c[h+1]&&c[h+2]&&c[h+3]&&c[h+4]){
        long p=h-1; int n=0; while(c[p]&&c[p-1]&&c[p-2]&&c[p-3]){ n++; p-=4; }
        int Lok = (!c[p-3]&&c[p-2]&&!c[p-1]&&c[p]);
        long q=h+5; int m=0; while(c[q]&&c[q+1]&&!c[q+2]&&c[q+3]){ m++; q+=4; }
        int Rok = (c[q]&&c[q+1]&&c[q+2]&&c[q+3]);
        int Mok=0; long mp=0; int pk=0;
        if(!Lok && (FL&16) && c[p]&&!c[p-1]&&c[p-2]&&c[p-3]&&!c[p-4]){ mp=p-5; while(c[mp]&&c[mp-1]&&c[mp-2]&&c[mp-3]){ pk++; mp-=4; }
          Mok = (!c[mp-3]&&c[mp-2]&&!c[mp-1]&&c[mp]); }
        if(Mok&&Rok&&!(FL&2)){
          long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }
          pp=p-5; for(int i=0;i<pk;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }
          setc(pp-1,1); setc(pp-3,1);
          long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; } setc(qq+2,0);
          t += 56 + 8*(u128)n + 8*(u128)pk + 14*(u128)m; br=2; goto out;
        }
        if((Lok||Mok)&&Rok){
          if(FL&2){
            u128 a=0,b=0; int l=0,l1=-1,r=0; long pp=h-1;
            while(l<CAP){ int d1 = c[pp]&&c[pp-1]&&c[pp-2]&&c[pp-3]; int d0 = c[pp]&&!c[pp-1]&&c[pp-2]&&!c[pp-3];
              if(!(d1||d0)){
                if(l1<0 && (FL&16) && c[pp]&&!c[pp-1]&&c[pp-2]&&c[pp-3]&&!c[pp-4] &&
                   c[pp-5]&&c[pp-7]&&(c[pp-6]==c[pp-8])){ l1=l; pp-=5; continue; }
                break; }
              if(d1) a|=(u128)1<<l; l++; pp-=4; }
            if(l1<0) l1=l;
            long qq=h+5;
            while(r<CAP){ int d1 = c[qq]&&c[qq+1]&&c[qq+2]&&c[qq+3]; int d0 = c[qq]&&c[qq+1]&&!c[qq+2]&&c[qq+3];
              if(!(d1||d0)) break; if(d1) b|=(u128)1<<r; r++; qq+=4; }
            u128 room = (((u128)1<<l)-1) - a; u128 d = room<b? room:b;
            if(d==0){ return -1; }   /* the guard of the original ("cannot happen"): flag it */
            u128 a2=a+d, b2=b-d; u128 alow = a & ((((u128)1)<<l1)-1);
            u128 cross = (l1<l)? (alow + d) >> l1 : 0;
            t += (u128)34*d + (u128)8*(d - pc(a2) + pc(a)) + (u128)14*(d - pc(b) + pc(b2)) + (u128)22*cross;
            pp=h-1; for(int i=0;i<l;i++){ if(i==l1 && l1<l) pp-=5; int bit=(int)((a2>>i)&1); setc(pp,1); setc(pp-1,bit); setc(pp-2,1); setc(pp-3,bit); pp-=4; }
            qq=h+5; for(int i=0;i<r;i++){ int bit=(int)((b2>>i)&1); setc(qq,1); setc(qq+1,1); setc(qq+2,bit); setc(qq+3,1); qq+=4; }
            br=3;
          } else {
            long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }
            setc(pp-1,1); setc(pp-3,1);
            long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; }
            setc(qq+2,0);
            t += 34 + 8*(u128)n + 14*(u128)m; br=4;
          }
          goto out;
        }
      }
 out: *tt=t; return br; }

/* plain TM: returns 1 if it ran T steps without halting */
static const int W[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}}, MV[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}, NS[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
static int runtm(long*hh,int*ss,u64 T,long hp,u128 *firstret){ long h=*hh; int s=*ss; *firstret=0;
  for(u64 i=0;i<T;i++){ int r=tm[h]; if(NS[s][r]<0) return 0; int w=W[s][r], mv=MV[s][r], ns=NS[s][r]; tm[h]=(unsigned char)w; h+=mv; s=ns;
    if(h<8||h>N-8) return 0;
    if(!*firstret && s==SC && h==hp && i+1<T && !memcmp(tm,c,N)) *firstret=i+1; }
  *hh=h; *ss=s; return 1; }

static void digitL(long*pp,int bit){ /* write one L digit ending at *pp (tape order bit 1 bit 1) going left */
  c[*pp]=1; c[*pp-1]=(unsigned char)bit; c[*pp-2]=1; c[*pp-3]=(unsigned char)bit; *pp-=4; }
int main(int argc,char**argv){
  long NT=argc>1?atol(argv[1]):100000; rs^=argc>2?strtoull(argv[2],0,10)*0x9E3779B97F4A7C15ull:0; CAP=argc>3?atoi(argv[3]):120; int FL=argc>4?atoi(argv[4]):(1|2|16|256);
  u64 cnt[6]={0}, bad[6]={0}, early=0, guard=0; u64 maxdt=0;
  for(long tr=0;tr<NT;tr++){
    memset(c,0,N); long h=ORG;
    /* left: L_low l1 digits, optional marker, L_high digits, then junk */
    int l1=(int)(rnd()%6), lh=(int)(rnd()%5), mk=(int)(rnd()%3==0); long pp=h-1;
    int allone = (int)(rnd()%3==0);
    for(int i=0;i<l1;i++) digitL(&pp, allone?1:(int)(rnd()&1));
    if(mk){ c[pp]=1; c[pp-1]=0; c[pp-2]=1; c[pp-3]=1; c[pp-4]=0; pp-=5; }
    for(int i=0;i<lh;i++) digitL(&pp,(int)(rnd()&1));
    int jl=(int)(rnd()%4);   /* junk kind on the left */
    if(jl==1){ /* junction J = 0 11111 0 1 (tape order), then more digits */ unsigned char J[8]={0,1,1,1,1,1,0,1}; for(int i=7;i>=0;i--) c[pp--]=J[i]; for(int i=0;i<3;i++) digitL(&pp,(int)(rnd()&1)); }
    int nj=(int)(rnd()%12); for(int i=0;i<nj;i++) c[pp--]=(unsigned char)(rnd()&1);
    if(jl==2){ c[pp--]=0; c[pp--]=0; }
    /* right: 1111, R digits, then end */
    c[h]=0; c[h+1]=c[h+2]=c[h+3]=c[h+4]=1; long qq=h+5; int r=1+(int)(rnd()%6); int rz=(int)(rnd()%3==0);
    for(int i=0;i<r;i++){ int bit = rz?0:(int)(rnd()&1); c[qq]=1; c[qq+1]=1; c[qq+2]=(unsigned char)bit; c[qq+3]=1; qq+=4; }
    int jr=(int)(rnd()%3);
    if(jr==0){ c[qq]=0; c[qq+1]=1; }                              /* ROLL's right end 0 1 $ */
    else { int nr=(int)(rnd()%12); for(int i=0;i<nr;i++) c[qq++]=(unsigned char)(rnd()&1); }
    memcpy(c0,c,N);
    u128 dt=0; int br=macro(h,FL,&dt);
    if(br<0){ guard++; continue; }
    cnt[br]++; if(br==0) continue;
    if(dt>(u128)50000000){ continue; }
    if((u64)dt>maxdt) maxdt=(u64)dt;
    memcpy(tm,c0,N); long th=h; int ts=SC; u128 fr;
    int ok=runtm(&th,&ts,(u64)dt,h,&fr);
    if(!ok || ts!=SC || th!=h || memcmp(tm,c,N)){ bad[br]++; if(bad[br]<=3){ printf("BAD br=%d ok=%d st=%d dh=%ld dt=%llu l1=%d mk=%d lh=%d r=%d\n",br,ok,ts,th-h,(u64)dt,l1,mk,lh,r); } }
    if(fr) early++;
  }
  printf("CAP=%d FL=%d trials=%ld  none=%llu ROLL=%llu CKMsingle=%llu CKd=%llu CKsingle=%llu  BAD %llu %llu %llu %llu  guard(d=0)=%llu earlyreturn=%llu maxdt=%llu\n",
    CAP,FL,NT,cnt[0],cnt[1],cnt[2],cnt[3],cnt[4],bad[1],bad[2],bad[3],bad[4],guard,early,maxdt);
  return 0; }
