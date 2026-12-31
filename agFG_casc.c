/* agFG_casc.c (agent FG, 2026-12-31): agFC_m08.c (agent FC; the event system M08 of F08, no TM table) with cascade
 * bookkeeping added for AGFG_2026-12-31.md §3.  The rule branches and the time accounting are FC's, unchanged; FG only added
 * logging: for every F chain, whether it continues a cascade (last rules B0O, CWALK, CDE after an FCH1) or starts one (then its
 * "origin key" = the 4 rules before it and its safety-word start c(h+1) c(h+2)); at every B0Z the cascade's origin and walked runs;
 * the residual events R2 (A0 after AFP, unsafe start), R3 (odd chain right after a walk); per-key totals at the end (OKEY lines).
 * Rule ids: 1 CWALK 2 CK 3 CKM 4 CKD 5 CDE 6 ES 7 K 8 F0 9 FCH1 10 FCH2 11 AFP 12 A1 13 A0 14 B0Z 15 B0O 16 BCH1 17 BCH2.
 * Usage and FLAGS as agFC_m08.c (bit8 = 256: WALK lines; bit9 unused).  Origin key printed r1.r2.r3.r4 (r1 = the rule just before).
 *
 * Original header of agFC_m08.c: */
/* the event system M08 of F08, written from scratch.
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
static long Z3=0, Z2=0;   /* number of windows 000 / 00 lying inside [lo,hi] */
static inline int w3(long s){ return s>=lo && s+2<=hi && !c[s]&&!c[s+1]&&!c[s+2]; }
static inline int w2(long s){ return s>=lo && s+1<=hi && !c[s]&&!c[s+1]; }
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
enum{R_CW=1,R_CK,R_CKM,R_CKD,R_CDE,R_ES,R_K,R_F0,R_FCH1,R_FCH2,R_AF,R_A1,R_A0,R_B0Z,R_B0O,R_BCH1,R_BCH2};
static int rid=0,r1=0,r2=0,r3=0,r4=0,r5=0;
static u64 okey[1<<20][6]; static u64 nR2=0, nR3=0; /* per origin key: cascades, continued steps, B0Z ends, risky continued */
static int csafe=0; static long nriskyprint=0; static long rlen=0;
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
  int inwalk=0; int ckey=0; static long cr[64]; int ncr=0; long crl=0; long cn=0, cn_last=0; int cpar=0; int ctype=0, cpiv=0; u128 ct=0; char cs0[9]=""; (void)cn_last; (void)ct; static u64 dr3[64]; long lastZ3=0; long maxdr=0;
  static u64 hist3[8][8], hist2[16]; u64 n3=0, nchk=0; long maxz2=0; int pst=st; int pread=0;
  Z3=z3(); Z2=z2();
  while(t<TMAX){
    nev++; pst=st; pread=c[h];
    if(out && (t<=T1 || nev%SAMP==0)){ u64 r[3]={(u64)t,(u64)(t>>64),key(st,h)}; fwrite(r,8,3,out); }
    if((nev&0xFFFFF)==0 && difftime(time(0),w0)>CPU){ printf("CPULIMIT\n"); break; }
    if(h<1000||h>NW-1000){ printf("TAPE\n"); break; }
    if(t>>120){ printf("T2^120 stop\n"); break; }
    int wasB0Z=0;
    switch(st){
    case SC:
      if(c[h]){ long k=h; while(c[k]) k--; t+=h-k; rlen=h-k; h=k; nCWALK++; rid=R_CW; break; }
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
          t += 56 + 8*(u128)n + 8*(u128)pk + 14*(u128)m; nCKM++; rid=R_CKM; break;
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
            nCKD++; rid=R_CKD; nCKDsteps+=(u64)d; nCKMcross+=(u64)cross;
            if((FL&4) && b2==0 && r>=16){ printf("EPOCH t="); pr128(stdout,t); printf(" r=%d l1=%d l=%d width=%ld lo=%ld ev=%llu key=%016llx z2=%ld z3=%ld\n",r,l1,l,hi-lo+1,lo-ORG,nev,key(st,h),z2(),z3()); fflush(stdout); }
            if((FL&8) && t>=T1){ printf("TAPE t="); pr128(stdout,t); printf(" l1=%d l=%d r=%d %s ",l1,l,r, a2==(((u128)1<<l)-1)?"Lfull":"R0"); for(long i=lo;i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
            if(FL&64){ printf("CKD t="); pr128(stdout,t); printf(" h=%ld l1=%d l=%d r=%d d=",h-ORG,l1,l,r); pr128(stdout,d); printf(" cross="); pr128(stdout,cross); printf(" %s\n", a2==(((u128)1<<l)-1)?"Lfull":"R0"); }
          } else {
            /* single CK: L +1, R -1 */
            long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* 1111 -> 0101 */
            setc(pp-1,1); setc(pp-3,1);                                                  /* 0101 -> 1111 */
            long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; }                     /* 1101 -> 1111 */
            setc(qq+2,0);                                                                 /* 1111 -> 1101 */
            t += 34 + 8*(u128)n + 14*(u128)m; nCK++; rid=R_CK;
          }
          break;
        }
      }
      fine:
      if(!c[h+1]){ x08=1; break; }
      if(c[h+2]){ setc(h,1); h+=3; st=SF; t+=3; nCDE++; rid=R_CDE; if(insweep&&(FL&4)){ printf("SWEEPEND t="); pr128(stdout,t); printf(" n=%d pos=%ld right=%d%d%d%d%d%d\n",sweepn,h-3-ORG-(lo-ORG),c[h-1],c[h],c[h+1],c[h+2],c[h+3],c[h+4]); } insweep=0; break; }
      if(!inwalk){ inwalk=1; long u=h+1; while(!(c[u]&&c[u+1])) u++; long v=h+2; while(c[v]||c[v+1]||c[v+2]) v++; long nk=0; for(long i=h;i<u;i++) if(!c[i]&&!c[i+1]) nk++;
        long v2=u; while(v2<u+400 && (c[v2]||c[v2+1]||c[v2+2])) v2++;
        if(FL&256){ printf("WALK t="); pr128(stdout,t); printf(" fresh=%d z-lo=%ld hi-z=%ld u-z=%ld v-z=%ld K=%ld next000-after-u=%ld ",prevB0Z,h-lo,hi-h,u-h,v-h,nk-1,v2-u);
          for(long i=(h-6>lo?h-6:lo);i<=u+6;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } }
      if(c[h+3]){ if(prevB0Z){ nfresh++; insweep=1; sweepn=0; sweep_start=h; }
        setc(h,1); h+=2; t+=4; nES++; sweepn++; rid=R_ES; break; }
      setc(h,1); h+=3; t+=3; nK++; rid=R_K; if(FL&4){ printf("K t="); pr128(stdout,t); printf(" pos=%ld off=%ld next=%d tape ",h-ORG,h-lo,c[h+1]);
        for(long i=lo;i<=hi&&i<h+60;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } break;
    case SF:
      if(!c[h]){ setc(h,1); h++; st=SA; t++; nF0++; rid=R_F0; break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&32) && leftblank(k)){ printf("LEND t="); pr128(stdout,t); printf(" F L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld z2=%ld z3=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG,z2(),z3());
          printf("LTAPE "); for(long i=lo;i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
        for(long i=h;i>k;i-=2) setc(i,0);
        { /* cascade bookkeeping at every F chain: continuation iff the last three rules were B0O, CWALK, CDE */
          int cont = (r1==R_CDE && r2==R_CW && r3==R_B0O && r4==R_FCH1);
          if(cont){ if(ncr<60) cr[ncr]=crl; ncr++; cn_last=cn; okey[ckey][1]++;
             if(crl>=4) csafe=1;
             if(!csafe){ okey[ckey][3]++; if(nriskyprint<80){ nriskyprint++; printf("RISKY t="); pr128(stdout,t); printf(" key=%d.%d.%d.%d.%d r=%ld prevn=%ld L=%ld S0=%s near:",r1,r2,r3,r4,r5,crl,cn,L,cs0);
               for(long i=(h-20>lo?h-20:lo);i<=hi&&i<h+40;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } } }
          else { ncr=0; ctype=r1; ckey = ((r1*18+r2)*18+r3)*18+r4; okey[ckey][0]++; csafe = (c[h+1]&&c[h+2]); if(!csafe) okey[ckey][4]++; if(L&1) okey[ckey][5]++;
                 if(r1==R_CDE && (r2==R_ES||r2==R_K) && (L&1)){ nR3++; printf("R3 t="); pr128(stdout,t); printf(" L=%ld\n",L); }
                 if(r1==R_CDE && r2==R_CW && r3==R_B0O && r4==R_A0 && r5==R_AF && !csafe){ nR2++; if(nR2<=200){ printf("R2 t="); pr128(stdout,t); printf(" L=%ld S0=%s\n",L,cs0);} } cpiv=(r1==R_CDE)? ( (r2==R_CK||r2==R_CKM||r2==R_CKD)? 1 : (r2==R_ES||r2==R_K)? 2 : 3) : 0; ct=t;
                 for(int i=0;i<8;i++) cs0[i]='0'+c[h+1+i]; cs0[8]=0; }
          cn=(L-1)/2; cpar=L&1; }
        t+=L; h=k; if(L&1){ st=SB; nFCH1++; rid=R_FCH1; } else { st=SF; nFCH2++; rid=R_FCH2; } }
      break;
    case SA:
      if(c[h]&&!c[h+1]){ while(c[h]&&!c[h+1]){ setc(h,0); setc(h+1,1); h+=2; t+=2; } nAF++; rid=R_AF; break; }
      if(c[h]){ setc(h,0); h++; st=SF; t++; nA1++; rid=R_A1; } else { setc(h,1); h++; st=SB; t++; nA0++; rid=R_A0; }
      break;
    case SB:
      if(!c[h]){ wasB0Z = !c[h-1]; rid = wasB0Z? R_B0Z : R_B0O;
        if(wasB0Z){ okey[ckey][2]++; printf("B0Z safe=%d key=%d t=",csafe,ckey); pr128(stdout,t); printf(" after=%d leftend=%d origin=%d piv=%d S0=%s n0..: rs=",r1,leftblank(h),ctype,cpiv,cs0);
          for(int i=0;i<ncr&&i<60;i++) printf("%ld,",cr[i]); printf(" ncasc=%d lastn=%ld lastpar=%d walk:",ncr,cn,cpar);
          for(long i=h+1;i<=hi&&i<h+2*cn+30;i++) putchar('0'+c[i]); putchar('\n'); }
        setc(h,1); h--; st=SC; t++; nB0++; break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&32) && leftblank(k)){ printf("LEND t="); pr128(stdout,t); printf(" B L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG); }
        for(long i=h-1;i>k;i-=2) setc(i,0);
        t+=L; h=k; if(L&1){ st=SF; nBCH1++; rid=R_BCH1; } else { st=SB; nBCH2++; rid=R_BCH2; } }
      break;
    }
    if(x08) break;
    prevB0Z = wasB0Z; r5=r4; r4=r3; r3=r2; r2=r1; r1=rid; if(rid==R_CW) crl=rlen;
    if(0){ nchk++; if(Z3!=z3()||Z2!=z2()){ printf("ZCHECK FAIL t="); pr128(stdout,t); printf(" %ld %ld %ld %ld\n",Z3,z3(),Z2,z2()); return 3; } }
    if(!(st==SC && !c[h] && c[h+1] && !c[h+2])) inwalk=0;
    if(0 && Z3>0 && (Z3!=lastZ3 || (nev&1023)==0)){ long s3=lo; while(!(!c[s3]&&!c[s3+1]&&!c[s3+2])) s3++; long dr=hi-s3; dr3[dr<63?dr:63]++;
      if(dr>maxdr){ maxdr=dr; printf("MAXDR %ld t=",dr); pr128(stdout,t); printf(" s3-lo=%ld st=%d h-s3=%ld ",s3-lo,st,h-s3); for(long i=(s3-40>lo?s3-40:lo);i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } }
    lastZ3=Z3;
    hist2[Z2<15?Z2:15]++;
    if(Z2>maxz2 && (FL&128)){ maxz2=Z2; printf("MAXZ2 %ld t=",Z2); pr128(stdout,t); printf("\n"); }
    if(Z3>0){ hist3[pst][st]++; n3++; if((FL&128)){ printf("Z3 t="); pr128(stdout,t); printf(" from %d%d to %d off=%ld Z3=%ld Z2=%ld ",pst,pread,st,h-lo,Z3,Z2);
        for(long i=(h-30>lo?h-30:lo);i<=hi&&i<h+30;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } }
  }
  if(out) fclose(out);
  if(SF_ && !x08){ FILE*g=fopen(SF_,"wb"); u64 *cn[]={&nCKM,&nCKMcross,&nCWALK,&nES,&nK,&nCDE,&nF0,&nFCH1,&nFCH2,&nAF,&nA1,&nA0,&nB0,&nBCH1,&nBCH2,&nCK,&nCKD,&nCKDsteps,&nfresh};
    fwrite(&st,sizeof st,1,g); fwrite(&h,sizeof h,1,g); fwrite(&t,sizeof t,1,g); fwrite(&lo,sizeof lo,1,g); fwrite(&hi,sizeof hi,1,g);
    fwrite(&H,sizeof H,1,g); fwrite(&nev,sizeof nev,1,g); fwrite(&prevB0Z,sizeof prevB0Z,1,g); fwrite(&insweep,sizeof insweep,1,g); fwrite(&sweepn,sizeof sweepn,1,g);
    for(int i=0;i<19;i++) fwrite(cn[i],8,1,g); fwrite(c+lo,1,hi-lo+1,g); fclose(g); }
  for(int k=0;k<(1<<20);k++) if(okey[k][0]||okey[k][1]) printf("OKEY %d.%d.%d.%d cascades=%llu oddfirst=%llu steps=%llu B0Z=%llu riskyorigins=%llu riskysteps=%llu\n",k/5832,(k/324)%18,(k/18)%18,k%18,okey[k][0],okey[k][5],okey[k][1],okey[k][2],okey[k][4],okey[k][3]);
  printf("R2 %llu R3 %llu BCH2 %llu\n",nR2,nR3,nBCH2);
  printf("DR3"); for(int i=0;i<64;i++) printf(" %llu",dr3[i]); printf("\n");
  printf("NCHK %llu N3 %llu MAXZ2 %ld\nHIST2",nchk,n3,maxz2); for(int i=0;i<16;i++) printf(" %llu",hist2[i]); printf("\n");
  for(int a=0;a<8;a++) for(int b=0;b<8;b++) if(hist3[a][b]) printf("HIST3 from %d to %d: %llu\n",a,b,hist3[a][b]);
  if(x08){ printf("X08 t="); pr128(stdout,t); printf(" h=%ld\n",h-ORG); }
  printf("END t="); pr128(stdout,t); printf(" events=%llu width=%ld lo=%ld\n",nev,hi-lo+1,lo-ORG);
  printf("CWALK %llu ES %llu K %llu CDE %llu F0 %llu FCH1 %llu FCH2 %llu AF %llu A1 %llu A0 %llu B0 %llu BCH1 %llu BCH2 %llu CK %llu CKD %llu CKDsteps %llu fresh %llu CKM %llu CKMcross %llu\n",
    nCWALK,nES,nK,nCDE,nF0,nFCH1,nFCH2,nAF,nA1,nA0,nB0,nBCH1,nBCH2,nCK,nCKD,nCKDsteps,nfresh,nCKM,nCKMcross);
  return 0;
}
