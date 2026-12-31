/* agFM_asw.c (agent FM 2026-12-31): agFC_m08.c plus a histogram of the non-AFP A-events by entry (CDE+F0, AFP of 1/2/>=3 pairs),
   the 6 cells from the head, and the parity of the 1-run ending at y-5 (CDE+F0) or y-3 (AFP of 1 pair); prints every BCH2.
   Same rule branches as agFC_m08.c (logging only).  Run: agFM_asw 3e38 19 - 0 1 540 */
/* agFC_m08.c (agent FC, 2026-12-31): the event system M08 of F08, written from scratch.
 * It contains NO Turing-machine transition table and executes no TM step: it applies only the rules of
 * agFC_m08.rule (INIT, CWALK, ES, K, CDE, F0, FCH1, FCH2, AFP, A1, A0, B0Z/B0O, BCH1, BCH2, and optionally CK, CKM),
 * on a cell array, and keeps the TM time t as the sum of the rules' step counts (see AGFC_2026-12-31.md).
 *
 *   agFC_m08 TMAX FLAGS OUT T1 SAMP [WALLSEC [STATEFILE]]
 *     FLAGS bit0: use CK (single steps; with bit4 also CKM);  bit1: use CK^d (Lemma CKD, AGFC §3.2; with bit4 across one marker)
 *           bit2: log fresh sweeps (SWEEPEND), K events and epoch ends with r >= 16 (EPOCH)
 *           bit3: print the tape at every CK^d stop with t >= T1;  bit4: the marker 0 1101 (CKM);
 *           bit5: log left-end chains (LEND);  bit6: log every CK^d stop
 *     OUT: binary file of (t:u64 lo, t:u64 hi, key:u64) records for every event with t <= T1 and every SAMP-th
 *          event after (or "-" for none).  key = tape hash ^ state/head mix (same formula as agFC_tm.c).
 *     WALLSEC: stop after this many seconds of wall time.  STATEFILE: resume from it if it exists; written at the end.
 *   Stops at the first X08 configuration (C reading 0 with 0 to its right) and prints X08.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned long long u64; typedef unsigned __int128 u128;
#define NW (1<<22)
#define ORG (NW/2)
static unsigned char c[NW];
static u64 pw[NW], H;
enum {SA=0, SB=1, SC=2, SF=5};
static long lo = ORG, hi = ORG;   /* every cell outside [lo,hi] is 0 */
static inline void setc(long i, int v){ if(c[i]!=v){ if(v) H+=pw[i]; else H-=pw[i]; c[i]=v; } if(i<lo)lo=i; if(i>hi)hi=i; }
static u64 key(int st, long h){ u64 k = H ^ ((u64)st*0x9E3779B97F4A7C15ull) ^ ((u64)(h)*0xC2B2AE3D27D4EB4Full); return k; }
static void pr128(FILE*f,u128 x){ char b[64]; int n=0; if(!x){fputc('0',f);return;} while(x){b[n++]='0'+(int)(x%10); x/=10;} while(n) fputc(b[--n],f); }
static int leftblank(long k){ for(long i=k-1;i>=lo;i--) if(c[i]) return 0; return 1; }   /* no 1 left of cell k */
static long z3(void){ long k=0; for(long i=lo;i+2<=hi;i++) if(!c[i]&&!c[i+1]&&!c[i+2]) k++; return k; }
static long z2(void){ long k=0; for(long i=lo;i+1<=hi;i++) if(!c[i]&&!c[i+1]) k++; return k; }
static int pc(u128 x){ int s=0; while(x){ s+=(int)(x&1); x>>=1; } return s; }
static int nu2(u128 x){ int s=0; if(!x) return 0; while(!(x&1)){ s++; x>>=1; } return s; }
static int tz1(u128 x){ int s=0; while(x&1){ s++; x>>=1; } return s; }
/* counters */
static int last=0,last2=0,last3=0; static long lastP=0; static u64 hist[4][64][2][3]; static u64 nR1a=0;
static u64 nCKM,nCKMcross,nCWALK,nES,nK,nCDE,nF0,nFCH1,nFCH2,nAF,nA1,nA0,nB0,nBCH1,nBCH2,nCK,nCKD,nCKDsteps,nfresh;
int main(int argc,char**argv){
  if(argc<6){fprintf(stderr,"usage\n");return 1;}
  u128 TMAX=(u128)strtold(argv[1],0); int FL=atoi(argv[2]); FILE*out = strcmp(argv[3],"-")? fopen(argv[3],"wb"):0;
  u128 T1=(u128)strtold(argv[4],0); u64 SAMP=strtoull(argv[5],0,10); double CPU = argc>6? atof(argv[6]) : 1e18;
  pw[0]=1; for(long i=1;i<NW;i++) pw[i]=pw[i-1]*0x100000001B3ull;
  /* INIT: A $|$ -> C $| 0 1 1 $ ; head at ORG-1 */
  int st=SC; long h=ORG-1; setc(ORG,1); setc(ORG+1,1); u128 t=3; H=pw[ORG]+pw[ORG+1];
  u64 nev=0; int x08=0; int prevB0Z=0; long sweep_start=0; int insweep=0; int sweepn=0;
  const char*SF_ = argc>7? argv[7] : 0;   /* state file: resume from it if it exists, write it at the end */
  if(SF_){ FILE*g=fopen(SF_,"rb"); if(g){ u64 *cn[]={&nCKM,&nCKMcross,&nCWALK,&nES,&nK,&nCDE,&nF0,&nFCH1,&nFCH2,&nAF,&nA1,&nA0,&nB0,&nBCH1,&nBCH2,&nCK,&nCKD,&nCKDsteps,&nfresh};
      memset(c,0,sizeof c); int ok=1;
      ok&=fread(&st,sizeof st,1,g)==1; ok&=fread(&h,sizeof h,1,g)==1; ok&=fread(&t,sizeof t,1,g)==1; ok&=fread(&lo,sizeof lo,1,g)==1; ok&=fread(&hi,sizeof hi,1,g)==1;
      ok&=fread(&H,sizeof H,1,g)==1; ok&=fread(&nev,sizeof nev,1,g)==1; ok&=fread(&prevB0Z,sizeof prevB0Z,1,g)==1; ok&=fread(&insweep,sizeof insweep,1,g)==1; ok&=fread(&sweepn,sizeof sweepn,1,g)==1;
      for(int i=0;i<19;i++) ok&=fread(cn[i],8,1,g)==1;
      ok&=fread(c+lo,1,hi-lo+1,g)==(size_t)(hi-lo+1); fclose(g); if(!ok){ fprintf(stderr,"bad state file\n"); return 2; }
      printf("RESUME t="); pr128(stdout,t); printf("\n"); } }
  clock_t c0=clock(); time_t w0=time(0); (void)c0;
  while(t<TMAX){
    nev++;
    if(out && (t<=T1 || nev%SAMP==0)){ u64 r[3]={(u64)t,(u64)(t>>64),key(st,h)}; fwrite(r,8,3,out); }
    if((nev&0xFFFFF)==0 && difftime(time(0),w0)>CPU){ printf("CPULIMIT\n"); break; }
    if(h<1000||h>NW-1000){ printf("TAPE\n"); break; }
    if(t>>120){ printf("T2^120 stop\n"); break; }
    int wasB0Z=0;
    switch(st){
    case SC:
      if(c[h]){ long k=h; while(c[k]) k--; t+=h-k; h=k; nCWALK++; last3=last2; last2=last; last=9; break; }
      /* C reads 0 */
      if((FL&1) && c[h+1]&&c[h+2]&&c[h+3]&&c[h+4]){
        /* CK: L = 0101 1111^n left of h, R = 1101^m 1111 from h+5 */
        long p=h-1; int n=0; while(c[p]&&c[p-1]&&c[p-2]&&c[p-3]){ n++; p-=4; }
        int Lok = (!c[p-3]&&c[p-2]&&!c[p-1]&&c[p]);   /* 0101 in tape order at p-3..p */
        long q=h+5; int m=0; while(c[q]&&c[q+1]&&!c[q+2]&&c[q+3]){ m++; q+=4; }
        int Rok = (c[q]&&c[q+1]&&c[q+2]&&c[q+3]);
        /* CKM: L_low all ones (n digits) and then the marker 0 1101, L_high = 0101 1111^pk */
        int Mok=0; long mp=0; int pk=0;
        if(!Lok && (FL&16) && c[p]&&!c[p-1]&&c[p-2]&&c[p-3]&&!c[p-4]){ mp=p-5; while(c[mp]&&c[mp-1]&&c[mp-2]&&c[mp-3]){ pk++; mp-=4; }
          Mok = (!c[mp-3]&&c[mp-2]&&!c[mp-1]&&c[mp]); }
        if(Mok&&Rok&&!(FL&2)){
          long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* L_low 1111 -> 0101 */
          pp=p-5; for(int i=0;i<pk;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }      /* L_high trailing 1111 -> 0101 */
          setc(pp-1,1); setc(pp-3,1);
          long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; } setc(qq+2,0);
          t += 56 + 8*(u128)n + 8*(u128)pk + 14*(u128)m; nCKM++; last3=last2; last2=last; last=9; break;
        }
        if((Lok||Mok)&&Rok){
          if(FL&2){
            /* CK^d over the combined counter: L_low digits, optionally one marker 0 1101 (tape order), L_high digits */
            u128 a=0,b=0; int l=0,l1=-1,r=0; long pp=h-1; long mk=0;
            while(l<120){ int d1 = c[pp]&&c[pp-1]&&c[pp-2]&&c[pp-3]; int d0 = c[pp]&&!c[pp-1]&&c[pp-2]&&!c[pp-3];
              if(!(d1||d0)){
                if(l1<0 && (FL&16) && c[pp]&&!c[pp-1]&&c[pp-2]&&c[pp-3]&&!c[pp-4] &&
                   c[pp-5]&&c[pp-7]&&(c[pp-6]==c[pp-8])){ l1=l; mk=pp; pp-=5; continue; }
                break; }
              if(d1) a|=(u128)1<<l; l++; pp-=4; }
            if(l1<0) l1=l;
            long qq=h+5;
            while(r<120){ int d1 = c[qq]&&c[qq+1]&&c[qq+2]&&c[qq+3]; int d0 = c[qq]&&c[qq+1]&&!c[qq+2]&&c[qq+3];
              if(!(d1||d0)) break; if(d1) b|=(u128)1<<r; r++; qq+=4; }
            u128 room = (((u128)1<<l)-1) - a; u128 d = room<b? room:b;
            if(d==0){ goto fine; }   /* cannot happen when Lok&&Rok; kept as a guard */
            u128 a2=a+d, b2=b-d; u128 alow = a & ((((u128)1)<<l1)-1);
            u128 cross = (l1<l)? (alow + d) >> l1 : 0;
            t += (u128)34*d + (u128)8*(d - pc(a2) + pc(a)) + (u128)14*(d - pc(b) + pc(b2)) + (u128)22*cross;
            pp=h-1; for(int i=0;i<l;i++){ if(i==l1 && l1<l) pp-=5; int bit=(int)((a2>>i)&1); setc(pp,1); setc(pp-1,bit); setc(pp-2,1); setc(pp-3,bit); pp-=4; }
            qq=h+5; for(int i=0;i<r;i++){ int bit=(int)((b2>>i)&1); setc(qq,1); setc(qq+1,1); setc(qq+2,bit); setc(qq+3,1); qq+=4; }
            nCKD++; last3=last2; last2=last; last=9; nCKDsteps+=(u64)d; nCKMcross+=(u64)cross;
            if((FL&4) && b2==0 && r>=16){ printf("EPOCH t="); pr128(stdout,t); printf(" r=%d l1=%d l=%d width=%ld lo=%ld ev=%llu key=%016llx z2=%ld z3=%ld\n",r,l1,l,hi-lo+1,lo-ORG,nev,key(st,h),z2(),z3()); fflush(stdout); }
            if((FL&8) && t>=T1){ printf("TAPE t="); pr128(stdout,t); printf(" l1=%d l=%d r=%d %s ",l1,l,r, a2==(((u128)1<<l)-1)?"Lfull":"R0"); for(long i=lo;i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
            if(FL&64){ printf("CKD t="); pr128(stdout,t); printf(" h=%ld l1=%d l=%d r=%d d=",h-ORG,l1,l,r); pr128(stdout,d); printf(" cross="); pr128(stdout,cross); printf(" %s\n", a2==(((u128)1<<l)-1)?"Lfull":"R0"); }
          } else {
            /* single CK: L +1, R -1 */
            long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* 1111 -> 0101 */
            setc(pp-1,1); setc(pp-3,1);                                                  /* 0101 -> 1111 */
            long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; }                     /* 1101 -> 1111 */
            setc(qq+2,0);                                                                 /* 1111 -> 1101 */
            t += 34 + 8*(u128)n + 14*(u128)m; nCK++; last3=last2; last2=last; last=9;
          }
          break;
        }
      }
      fine:
      if(!c[h+1]){ x08=1; break; }
      if(c[h+2]){ setc(h,1); h+=3; st=SF; t+=3; nCDE++; last3=last2; last2=last; last=1; if(insweep&&(FL&4)){ printf("SWEEPEND t="); pr128(stdout,t); printf(" n=%d pos=%ld right=%d%d%d%d%d%d\n",sweepn,h-3-ORG-(lo-ORG),c[h-1],c[h],c[h+1],c[h+2],c[h+3],c[h+4]); } insweep=0; break; }
      if(c[h+3]){ if(prevB0Z){ nfresh++; insweep=1; sweepn=0; sweep_start=h; }
        setc(h,1); h+=2; t+=4; nES++; last3=last2; last2=last; last=9; sweepn++; break; }
      setc(h,1); h+=3; t+=3; nK++; last3=last2; last2=last; last=9; if(FL&4){ printf("K t="); pr128(stdout,t); printf(" pos=%ld off=%ld next=%d tape ",h-ORG,h-lo,c[h+1]);
        for(long i=lo;i<=hi&&i<h+60;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } break;
    case SF:
      if(!c[h]){ setc(h,1); h++; st=SA; t++; nF0++; last3=last2; last2=last; last=2; break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&32) && leftblank(k)){ printf("LEND t="); pr128(stdout,t); printf(" F L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld z2=%ld z3=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG,z2(),z3()); }
        for(long i=h;i>k;i-=2) setc(i,0);
        t+=L; h=k; if(L&1){ st=SB; nFCH1++; last3=last2; last2=last; last=9;} else { st=SF; nFCH2++; last3=last2; last2=last; last=3;} }
      break;
    case SA:
      if(c[h]&&!c[h+1]){ long P=0; while(c[h]&&!c[h+1]){ setc(h,0); setc(h+1,1); h+=2; t+=2; P++; } nAF++; last3=last2; last2=last; last=5; lastP=P; break; }
      { int ent; if(last==5) ent = lastP>=3?3:(int)lastP; else if(last==2&&last2==1) ent=0; else ent=-1;
        if(ent>=0){ int pat=0; for(int i=0;i<6;i++) pat=pat*2+c[h+i]; int par; long j;
          if(ent==0){ j=h-5; while(c[j]) j--; par=(int)((h-5-j)&1); } else if(ent==1){ j=h-3; while(c[j]) j--; par=(int)((h-3-j)&1); } else par=0;
          int sub = (last==5)? (last3==4?1:(last3==3?2:0)) : 0;
          hist[ent][pat][par][sub]++; } }
      if(c[h]){ setc(h,0); h++; st=SF; t++; nA1++; last3=last2; last2=last; last=9; } else { setc(h,1); h++; st=SB; t++; nA0++; last3=last2; last2=last; last=9; }
      break;
    case SB:
      if(!c[h]){ wasB0Z = !c[h-1]; setc(h,1); h--; st=SC; t++; nB0++; last3=last2; last2=last; last=9; break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&32) && leftblank(k)){ printf("LEND t="); pr128(stdout,t); printf(" B L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG); }
        for(long i=h-1;i>k;i-=2) setc(i,0);
        t+=L; h=k; if(L&1){ st=SF; nBCH1++; last3=last2; last2=last; last=4;} else { st=SB; nBCH2++; last3=last2; last2=last; last=9; printf("BCH2 t="); pr128(stdout,t); printf("\n"); } }
      break;
    }
    if(x08) break;
    prevB0Z = wasB0Z;
  }
  { const char*en[4]={"CDE+F0","AFP1","AFP2","AFP3+"}; for(int e=0;e<4;e++) for(int p=0;p<64;p++) for(int q=0;q<2;q++) for(int u=0;u<3;u++) if(hist[e][p][q][u]){ printf("H %s sub=%d right=",en[e],u); for(int i=5;i>=0;i--) putchar('0'+((p>>i)&1)); printf(" lpar=%d n=%llu\n",q,hist[e][p][q][u]); } }
  if(out) fclose(out);
  if(SF_ && !x08){ FILE*g=fopen(SF_,"wb"); u64 *cn[]={&nCKM,&nCKMcross,&nCWALK,&nES,&nK,&nCDE,&nF0,&nFCH1,&nFCH2,&nAF,&nA1,&nA0,&nB0,&nBCH1,&nBCH2,&nCK,&nCKD,&nCKDsteps,&nfresh};
    fwrite(&st,sizeof st,1,g); fwrite(&h,sizeof h,1,g); fwrite(&t,sizeof t,1,g); fwrite(&lo,sizeof lo,1,g); fwrite(&hi,sizeof hi,1,g);
    fwrite(&H,sizeof H,1,g); fwrite(&nev,sizeof nev,1,g); fwrite(&prevB0Z,sizeof prevB0Z,1,g); fwrite(&insweep,sizeof insweep,1,g); fwrite(&sweepn,sizeof sweepn,1,g);
    for(int i=0;i<19;i++) fwrite(cn[i],8,1,g); fwrite(c+lo,1,hi-lo+1,g); fclose(g); }
  if(x08){ printf("X08 t="); pr128(stdout,t); printf(" h=%ld\n",h-ORG); }
  printf("END t="); pr128(stdout,t); printf(" events=%llu width=%ld lo=%ld\n",nev,hi-lo+1,lo-ORG);
  printf("CWALK %llu ES %llu K %llu CDE %llu F0 %llu FCH1 %llu FCH2 %llu AF %llu A1 %llu A0 %llu B0 %llu BCH1 %llu BCH2 %llu CK %llu CKD %llu CKDsteps %llu fresh %llu CKM %llu CKMcross %llu\n",
    nCWALK,nES,nK,nCDE,nF0,nFCH1,nFCH2,nAF,nA1,nA0,nB0,nBCH1,nBCH2,nCK,nCKD,nCKDsteps,nfresh,nCKM,nCKMcross);
  return 0;
}
