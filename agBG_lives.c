/* agBG_lives.c -- agent BG. Independent finite check of (M4) for machine #1: for every k in [K0,K1] and every m with
 * 1 <= m <= k+2, runs the life of the pair born with  T[c-1..] = 1 [0] 110 11 R,  R = (011)^(2k+1) 01 (0111)^m 01, blank
 * after (state A at c), until the head first moves left of c (or a halt / cap).  Left context below c-1: (001)^8 then
 * blank, i.e. T[c-3..c-1] = 001 (the SW-type birth context of AGBE section 3).  It reports:
 *   - every return to c+5 (a move c+6 -> c+5), counted by the state after the move and by the kind of the step that
 *     started the excursion at c+5 (E1 sweep, A0, B1, D1, E0 at P7 = cells c+1..c+4 = 0000, E0 at P9 = 0100, other E0);
 *   - Z, P1, P3 events anywhere in the life (AGAY definitions; Z = B/D reads 0 with T[h-3]T[h-2] = 11; P1 = A0/E0 reads 0
 *     with T[h-5]T[h-4] = 11, T[h-2]T[h-1] = 00; P3 = E1 with T[h-4]T[h-3] = 11);
 *   - whether the final configuration (state, tape from c-1) equals the Q of the agBG / agBE rule for (k, m).
 * Usage: agBG_lives K0 K1   (prints one summary line; env VERB=1 prints one line per life) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<16)
static unsigned char tp[NT], ex[NT];
static long long lives, halts, caps, rets[7][6], z, p1, p3, qok, qbad, steps, ptreach[2];
static int put(unsigned char *t, int p, const char *s){ while(*s){ t[p++]=*s++-'0'; } return p; }
int main(int argc,char**argv){
  int K0=atoi(argv[1]), K1=atoi(argv[2]); int verb=getenv("VERB")!=NULL; const long cap=4000000000L;
  for(int k=K0;k<=K1;k++) for(int m=1;m<=k+2;m++){
    const int c=40; memset(tp,0,sizeof tp);
    int p=c-24; for(int i=0;i<8;i++) p=put(tp,p,"001");   /* ..., T[c-3..c-1] = 001 */
    p=put(tp,c,"0110" "11"); for(int i=0;i<2*k+1;i++) p=put(tp,p,"011"); p=put(tp,p,"01");
    for(int i=0;i<m;i++) p=put(tp,p,"0111");
    p=put(tp,p,"01");
    /* expected end (rule Q): state A, head at c-1, T[c-1..] = 1 then X */
    memset(ex,0,sizeof ex); put(ex,c-24,"001001001001001001001001"); int e;
    e=c-1; e=put(ex,e,"1");
    if(m==1){ e=put(ex,e,"110110110110111"); for(int i=0;i<2*k+1;i++) e=put(ex,e,"0111"); e=put(ex,e,"01"); }
    else { e=put(ex,e,"110110111"); for(int i=0;i<m-2;i++) e=put(ex,e,"0110110111"); e=put(ex,e,"011011011011");
           for(int i=0;i<2*(k-m+2);i++) e=put(ex,e,"0111");
           e=put(ex,e,"01"); }
    long h=c; int q=0; long s; int kind=-1; long long lz=0,l1=0,l3=0, lret[7][6]; memset(lret,0,sizeof lret);
    for(s=0;s<cap;s++){
      if(h<c) break;
      int r=tp[h]; if(Nx[q][r]<0){ halts++; break; }
      if((q==1||q==3)&&r==0&&tp[h-3]&&tp[h-2]) lz++;
      if((q==0||q==4)&&r==0&&tp[h-5]&&tp[h-4]&&!tp[h-2]&&!tp[h-1]) l1++;
      if(q==4&&r==1&&tp[h-4]&&tp[h-3]) l3++;
      int mv=M[q][r];
      if(h==c+5&&mv>0){
        if(q==4&&r==1) kind=0; else if(q==0) kind=1; else if(q==1) kind=2; else if(q==3) kind=3;
        else if(q==4&&r==0&&!tp[c+1]&&!tp[c+3]&&!tp[c+4]) kind=tp[c+2]?5:4; else kind=6;
      }
      tp[h]=W[q][r]; h+=mv; q=Nx[q][r];
      if(h>=NT-8){ fprintf(stderr,"tape\n"); return 2; }
      if(mv<0&&h==c+5) lret[kind][q]++;
    }
    lives++; steps+=s; if(s>=cap) caps++;
    z+=lz; p1+=l1; p3+=l3;
    for(int i=0;i<7;i++) for(int j=0;j<6;j++) rets[i][j]+=lret[i][j];
    if(lret[4][0]+lret[4][1]+lret[4][2]+lret[4][3]+lret[4][5]) ptreach[0]++;
    if(lret[5][0]+lret[5][1]+lret[5][2]+lret[5][3]+lret[5][5]) ptreach[1]++;
    int ok = (h==c-1 && q==0 && !memcmp(tp+c-30, ex+c-30, NT-(c-30)));
    if(ok) qok++; else qbad++;
    if(verb) printf("k=%d m=%d steps=%ld Q=%s Z=%lld P1=%lld P3=%lld P7ret=%lld%lld%lld%lld%lld%lld P9ret=%lld%lld%lld%lld%lld%lld\n",k,m,s,ok?"ok":"BAD",lz,l1,l3,
      lret[4][0],lret[4][1],lret[4][2],lret[4][3],lret[4][4],lret[4][5],lret[5][0],lret[5][1],lret[5][2],lret[5][3],lret[5][4],lret[5][5]);
  }
  const char *kn[7]={"E1sweep","A0","B1","D1","E0-P7","E0-P9","E0-other"};
  printf("k=%d..%d lives=%lld steps=%lld halts=%lld caps=%lld Qmatch=%lld Qmismatch=%lld Z=%lld P1=%lld P3=%lld livesreachingP7=%lld P9=%lld\n",K0,K1,lives,steps,halts,caps,qok,qbad,z,p1,p3,ptreach[0],ptreach[1]);
  for(int i=0;i<7;i++){ printf("  returns after %-8s:",kn[i]); for(int j=0;j<6;j++) printf(" %c=%lld","ABCDEF"[j],rets[i][j]); printf("\n"); }
  return 0; }
