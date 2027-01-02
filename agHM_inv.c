/* agHM_inv.c (agent HM, 2027-01-02): agHK_base.c + the HM checks (PHI, FREEZE, PSI, RT; see hmev below).  Read-only on the
 * tape: the rule branches are unchanged; setc only also updates the 00-site list.  Env PLANT=1 plants an error in the PHI check
 * (the class 1111 is treated as 1101) to show that the check can fire. */
/* agHK_base.c (agent HK, 2027-01-02): agHI_a0.c + a census of the train started at every AFP end with >= 2 pairs (HK lines).
 * Logging only (read-only on the tape): the train automaton of AGHI Theorem R1 is followed on the current tape.
 */
/* agHI_a0.c (agent HI, 2027-01-02): agHG_lw.c + an A-event and cascade census (hiev/hireport; env LW=1 needed).
 * Logging only: the rule branches are those of agHC_sev.c. Lines HIALERT, HIWEND, HICASC, HIOLEND and the HI summary. */
/* agHG_lw.c (agent HG, 2027-01-02): agHC_sev.c + a last-change recorder (env LW=1).  For every cell the event that last
 * CHANGED its value is kept (code = state+read letter at the event start: C0 c, C1 C, F0 f, F1 F, A0 a, A1 A, B0 b, B1 B;
 * macros: R = ROLL, X = CK^d, M = CKM, Y = single CK), with its time.  At every SEV LENDF/LENDB a line "LW" prints, for the
 * cells from the run end - 2 to the run end + 8, the cell value, the code and the time of the last change.
 * The rule branches are not changed (only setc records; a diff test against agHC_sev is in AGHG §4).
 */
/* agHC_sev.c (agent HC, 2027-01-02): agHB_ckh.c unchanged except for a super-event logger (FLAGS bit 13 = 8192).
 * Nothing in the rule branches is changed; only print statements and bookkeeping are added.
 * With bit 13, one line per super-event is printed (prefix "SEV"):
 *   SEV LENDF / LENDB  : an F- or B-chain whose run reaches the left blank (AGGB/AGGE LEND), with the run length L (left of the head)
 *   SEV FRESH          : the ES right after a B0Z (start of a fresh sweep);  SEV SWEND: the CDE that ends it (n = number of ES)
 *   SEV K              : a K event
 * each followed by a "TAPE" line (the compressed tape: 1-run lengths, zK = K zeros, @ = head, xK = repeats) and by
 *   "PRE"  = the last CK^d stop before the super-event (t, pivot h, l1, l, r, a = L value after, b = R value after, c, maxdepth of CKH since),
 * and, at the first CK^d application after the super-event, a line "POST" with (t, h, l1, l, r, a, b before the macro, c) and its TAPE.
 * After POST, "WORDS" = the base-rule letters (codes of agGB_m08r) from the last macro before the super-event up to POST
 *   (macros inside are not shown; capped at 4090 letters).
 * Values a, b are printed in decimal (at most 120 digits are read, as in CK^d).  ROLL events are printed as short "RL" lines.
 * Original header of agHB_ckh.c follows.
 */
/* agHB_ckh.c (agent HB, 2027-01-02): agGB_m08r.c unchanged except for a CHECK of the junction rule CKH_k of agHB_ckh.rule
 * (FLAGS bit 12).  CKH is NOT applied as a macro: at every C-event reading 0 where no macro fires, the tape is matched
 * against the left side of CKH_k (k >= 1 full levels, the L/L_high junction J = 0 11111 0 1 between levels):
 *     left (far end first):  0101 1111^p  J 1111^q_(k-1) ... J 1111^q_1  J 1111^n  | 0 1111 1101^m 1111   (right)
 * The predicted end configuration (Q of CKH_k: every full level 1111 -> 0101, the top 0101 1111^p -> 1111 0101^p,
 * R - 1 as in CK) and the predicted time  t + 62 + 8n + 8p + 14m + sum_i (28 + 8 q_i)  are stored; the base rules then run
 * on, and at the first event with time >= the predicted time the state, head and tape hash must equal the prediction.
 * env CKHPLANT: plant an error (predicted time - 2) to see CKHBAD fire.
 * CKHOK / CKHBAD / CKHINT (a macro fired inside the window) are counted; CKHLOG=n prints the first n instances.
 * Original header of agGB_m08r.c follows.
 */
/* agGB_m08r.c (agent GB, 2027-01-01): agent FC's agFC_m08.c (the event system M08 of F08, no TM table) with additions:
 *   - the certified counter-level rule ROLL of agGB_roll.rule (FLAGS bit 8): at a C-event reading 0 with
 *     L = 0101 1111^n on the left and 1111, k >= 1 digits 1101, then 0 1 and blank on the right:
 *     L+1 as in CK, R := 1111^k 1101 (value 2^k - 1, k+1 digits), time 62 + 8n + 14k;
 *   - the stretch census (bit 10): a "stretch" is a maximal run of consecutive base-rule events (no CK/CK^d/CKM/ROLL);
 *     its word is the string of rule codes  W=CWALK S=ES K=K D=CDE f=F0 1=FCH1 2=FCH2 P=AFP a=A1 o=A0 z=B0Z O=B0O b=BCH1 c=BCH2;
 *     bit 11 prints every distinct word with its count and first time (WORD lines) at the end;
 *     env XT1, XT2, XMAX: print the tape (EXIT) at the start of the first XMAX stretches that start in [XT1, XT2], then RET n word;
 *   - the counter invariant check (at every CK^d stop with r >= l1): (L_low + R) mod 2^l1 (INV counts the value 2^l1 - 2; an IRES line each time c = 2^l1 - residue, l1, l or the pivot changes);
 *   - compressed tape printing (bit 7: at CK^d stops "EP" (R exhausted, r >= RMIN) / "LF" (L full, l >= LMIN), and at LEND);
 *   - env TAPE="...[x]..." (and ST=A|B|C|F) starts from that tape instead of INIT (t = 0); env STOPB stops at the first BCH2.
 * Everything else (rule branches, time bookkeeping, state file) is FC's code unchanged.  Original header:
 *
 * agFC_m08.c (agent FC, 2026-12-31): the event system M08 of F08, written from scratch.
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
static char lwc[NW]; static u128 lwt[NW]; static char curc='?'; static u128 curt=0; static int LWON=0;
/* ---- agent HM 2027-01-02: 00-site tracker (read-only on the tape; only bookkeeping inside setc) ----
 * A "site" is j with lo <= j < hi and c[j] = c[j+1] = 0.  zl[] lists them, zidx[j] = index+1.
 * wmin/wmax: the range of cells passed to setc since the last hook call (the cells an event wrote). */
static int zidx[NW]; static long zl[4096]; static int nz=0; static unsigned long long hmzover=0;
static long wmin=1L<<60, wmax=-1; static long zend[NW]; static short zcls[NW];
static inline void zupd(long j){ int want = (j>=lo && j+1<=hi && !c[j] && !c[j+1]); int have = zidx[j]>0;
  if(want==have) return;
  if(want){ if(nz>=4096){ hmzover++; return; } zl[nz]=j; zidx[j]=++nz; zcls[j]=-1; }
  else { int k=zidx[j]-1; zidx[j]=0; nz--; if(k!=nz){ zl[k]=zl[nz]; zidx[zl[k]]=k+1; } } }
static void zrebuild(void){ for(int k=0;k<nz;k++) zidx[zl[k]]=0; nz=0; for(long j=lo;j<hi;j++) zupd(j); }
static long ph; static void hmbase(unsigned __int128 t, long y);
static inline void setc(long i, int v){ long lo0=lo, hi0=hi; if(c[i]!=v){ if(v) H+=pw[i]; else H-=pw[i]; c[i]=v; if(LWON){ lwc[i]=curc; lwt[i]=curt; } } if(i<lo)lo=i; if(i>hi)hi=i;
  if(lo!=lo0) for(long j=lo;j<=lo0;j++) zupd(j); if(hi!=hi0) for(long j=hi0-1;j<hi;j++) zupd(j); zupd(i-1); zupd(i); if(i<wmin) wmin=i; if(i>wmax) wmax=i; }
static u64 key(int st, long h){ u64 k = H ^ ((u64)st*0x9E3779B97F4A7C15ull) ^ ((u64)(h)*0xC2B2AE3D27D4EB4Full); return k; }
static void pr128(FILE*f,u128 x){ char b[64]; int n=0; if(!x){fputc('0',f);return;} while(x){b[n++]='0'+(int)(x%10); x/=10;} while(n) fputc(b[--n],f); }
static int leftblank(long k){ for(long i=k-1;i>=lo;i--) if(c[i]) return 0; return 1; }   /* no 1 left of cell k */
static long z3(void){ long k=0; for(long i=lo;i+2<=hi;i++) if(!c[i]&&!c[i+1]&&!c[i+2]) k++; return k; }
static long z2(void){ long k=0; for(long i=lo;i+1<=hi;i++) if(!c[i]&&!c[i+1]) k++; return k; }
static int pc(u128 x){ int s=0; while(x){ s+=(int)(x&1); x>>=1; } return s; }
static int nu2(u128 x){ int s=0; if(!x) return 0; while(!(x&1)){ s++; x>>=1; } return s; }
static int tz1(u128 x){ int s=0; while(x&1){ s++; x>>=1; } return s; }

static void ptapef(FILE*OF,const char*tag, u128 t, int st, long h){
  /* compressed: 1-run lengths; zero runs >1 as zK; head marked @ on the token containing it; repeats as xK */
  static char tok[1<<16][24]; int nt=0; long i=lo;
  while(i<=hi){ long j=i; while(j<=hi&&c[j]==c[i]) j++; int mk=(h>=i&&h<j);
    if(c[i]) snprintf(tok[nt++],24,"%s%ld",mk?"@":"",j-i);
    else if(j-i>1||mk) snprintf(tok[nt++],24,"%sz%ld",mk?"@":"",j-i);
    i=j; if(nt>=(1<<16)-2) break; }
  if(h>hi) snprintf(tok[nt++],24,"@$");
  fprintf(OF,"%s t=",tag); pr128(OF,t); fprintf(OF," st=%c ", "ABC??F"[st]);
  for(int k=0;k<nt;){ int m=k; while(m<nt&&!strcmp(tok[m],tok[k])) m++; if(m-k==1) fprintf(OF,"%s ",tok[k]); else fprintf(OF,"%sx%d ",tok[k],m-k); k=m; }
  fputc('\n',OF); }
static void ptape(const char*tag, u128 t, int st, long h){ ptapef(stdout,tag,t,st,h); }
static void plw(long h, int D){ if(!LWON) return; long e=h+D; printf("LW D=%d",D); for(long i=e-2;i<=e+8;i++){ printf(" [%+ld:%d %c ",i-e,c[i],lwc[i]?lwc[i]:'-'); pr128(stdout,lwt[i]); printf("]"); } printf("\n"); }
static unsigned char sv[NW]; static long svlo=0,svhi=-1,svh=0; static u128 svt=0;
static void psaved(void){ if(!LWON||svhi<svlo) return; printf("PRETAPE t="); pr128(stdout,svt); printf(" z=%ld ",svh-ORG);
  long i=svlo; while(i<=svhi){ long j=i; while(j<=svhi&&sv[j]==sv[i]) j++; int mk=(svh>=i&&svh<j);
    if(sv[i]) printf("%s%ld ",mk?"@":"",j-i); else if(j-i>1||mk) printf("%sz%ld ",mk?"@":"",j-i); i=j; } printf("\n"); }
static char rgc[16]; static long rgh[16], rgl[16]; static long long rgn=0;   /* HI: long long (an int overflows after 2^31 events, as in agHG_lw.c) */
static u64 nBFA=0, nL1[4][8];   /* nL1[pred][s]: FCH1 of length 1 -> B0O -> CWALK of length s; pred 0 = "Dfa", 1 = "bfa", 2 = "Pa", 3 = other */
static void rgpush(char ch,long hh,long ll){ rgc[rgn&15]=ch; rgh[rgn&15]=hh; rgl[rgn&15]=ll; rgn++;
  if(rgn>=3 && rgc[(rgn-3)&15]=='b' && rgc[(rgn-2)&15]=='f' && rgc[(rgn-1)&15]=='a') nBFA++;
  if(rgn>=6 && ch=='W' && rgc[(rgn-2)&15]=='O' && rgc[(rgn-3)&15]=='1' && rgl[(rgn-3)&15]==1){
    char a1=rgc[(rgn-4)&15], a2=rgc[(rgn-5)&15], a3=rgc[(rgn-6)&15]; int pr = (a1=='a'&&a2=='f'&&a3=='D')?0: (a1=='a'&&a2=='f'&&a3=='b')?1: (a1=='a'&&a2=='P')?2:3;
    long sw=ll; nL1[pr][sw<7?sw:7]++; } }
static void prg(void){ if(!LWON) return; printf("PREV"); for(long long i=(rgn>12?rgn-12:0);i<rgn;i++) printf(" %c@%ld/%ld",rgc[i&15],rgh[i&15]-ORG,rgl[i&15]); printf("\n"); }
/* ---- agent HI 2027-01-02: A-event / cascade census (logging only; no rule branch is changed) ---- */
static u64 hiA0R[4], hiA0F=0, hiA0B=0, hiA0Bpre=0, hiR1T=0, hiODD=0, hiA1C=0, hiA1R=0, hiA1Cp[64], hiA1Rp[64], hiWE=0, hiWE0=0, hiOLEND=0, hiSW=0, hiBZ=0;
static u64 hiA1Cd[3], hiA1Rd[3]; static int hiprint=0;
static int cac=0; static char cakey[8]; static long car[64], cal[64]; static int can=0; static u128 cat=0; static char cas0[16]; static int caP=0;
static char E(int i){ return rgn>i? rgc[(rgn-1-i)&15] : '?'; }
static long EH(int i){ return rgh[(rgn-1-i)&15]; }
static long EL(int i){ return rgl[(rgn-1-i)&15]; }
static void hiwin(char*s,long a,int n){ for(int i=0;i<n;i++) s[i]='0'+c[a+i]; s[n]=0; }
static void hicend(const char*why, u128 t){ if(!cac) return;
  if(cakey[0]=='R'||strcmp(why,"B0Z")==0){ printf("HICASC t="); pr128(stdout,cat); printf(" origin=%s P=%d S0=%s end=%s steps=%d r/lam:",cakey,caP,cas0,why,can);
    for(int i=0;i<can&&i<64;i++) printf(" %ld/%ld",car[i],cal[i]); printf("\n"); }
  cac=0; }

/* ---- agent HK 2027-01-02: train census at every AFP end with P >= 2 (read-only) ---- */
#define HKH (1<<16)
static char*hkw[HKH]; static u64 hkc[HKH]; static u128 hkt0[HKH]; static long hkd0[HKH], hkpv[HKH]; static u64 hkn=0, hkout[8], hkBCH2=0;
/* ph: declared above (HM) */
static void hkbase(u128 t, long y){
  char w[256]; int n=0, tr=0; long p=y; int s = c[p]? 1:0; char out='?';
  for(;;){ if(n>200){ out='L'; break; }
    if(s==1){ /* S11: c[p]=c[p+1]=1 */
      int a=c[p+2], b=c[p+3];
      if(a&&!b){ int d=c[p+4], e=c[p+5]; if(d&&!e){ out='N'; break; } /* new base */
        memcpy(w+n,"1110",4); n+=4; p+=4; s = (d&&e)?1:0; continue; }
      if(a&&b){ out='R'; break; }          /* A1R */
      if(!a&&!b){ out='F'; break; }        /* A0F */
      out = tr? 'c':'b'; break; }          /* TRD: BCH2 if tr odd */
    else { if(!c[p+1]){ out='o'; break; }  /* A0R */
      if(c[p+2]){ w[n++]='0'; p+=1; tr^=1; s=1; continue; }
      out='E'; break; } }                  /* TRE: new base */
  w[n++]='/'; w[n++]=out; w[n]=0;
  const char*O="NRFbcoEL"; for(int i=0;i<8;i++) if(O[i]==out) hkout[i]++;
  if(out=='c'){ hkBCH2++; printf("HKALERT BCH2-train t="); pr128(stdout,t); printf(" w=%s\n",w); }
  u64 x=1469598103934665603ull; for(int i=0;w[i];i++){ x^=(unsigned char)w[i]; x*=1099511628211ull; }
  u64 j=x&(HKH-1); while(hkw[j]&&strcmp(hkw[j],w)) j=(j+1)&(HKH-1);
  if(!hkw[j]){ if(hkn>HKH/2) return; hkw[j]=strdup(w); hkt0[j]=t; hkd0[j]=hi-y; hkpv[j]=y-ORG-ph; hkn++;
    printf("HKNEW t="); pr128(stdout,t); printf(" w=%s hi-y=%ld y-pivot=%ld P=%ld ",w,hi-y,y-ORG-ph,-EL(0)/2); ptape("TAPE",t,SA,y); }
  hkc[j]++; }
static void hkreport(void){ printf("HK outcomes N R F b c o E L: %llu %llu %llu %llu %llu %llu %llu %llu  BCH2-trains %llu words %llu\n",hkout[0],hkout[1],hkout[2],hkout[3],hkout[4],hkout[5],hkout[6],hkout[7],hkBCH2,hkn);
  for(u64 j=0;j<HKH;j++) if(hkw[j]){ printf("HKWORD %llu t0=",hkc[j]); pr128(stdout,hkt0[j]); printf(" hi-y=%ld y-piv=%ld %s\n",hkd0[j],hkpv[j],hkw[j]); } }
static void hiev(u128 t, long hnow){
  char e0=E(0), e1=E(1), e2=E(2); long y=EH(0);
  if(e0=='P' && -EL(0)/2>=2){ hkbase(t,hnow); hmbase(t,hnow); }
  if(e0=='o'){ /* A0 at y: c[y] was 0 and is now 1 */
    if(e1=='P'){ int P=(int)(-EL(1)/2); if(!c[y+1]){ hiA0R[P<3?P:3]++; caP=P; }
      else { hiA0B++; if(!c[y+2]&&!c[y+3]&&!c[y+4]) hiA0Bpre++; } }
    else if(e1=='f'&&e2=='D'){ if(!c[y+1]) hiA0F++; else { hiR1T++; printf("HIALERT R1T t="); pr128(stdout,t); printf("\n"); } }
    else { hiODD++; printf("HIALERT A0odd t="); pr128(stdout,t); printf(" %c%c\n",e2,e1); } }
  if(e0=='a'){ /* A1 at y: c[y] was 1, now 0; c[y+1]=1 */
    int p4 = (c[y+2]<<3)|(c[y+3]<<2)|(c[y+4]<<1)|c[y+5]; int p6 = (p4<<2)|(c[y+6]<<1)|c[y+7];
    int d1101 = (!c[y+2]&&c[y+3]), d111000 = (p4==8), d11101000=(p6==(2<<4|8)); /* y+2..y+7 = 101000 */
    if(e1=='P'){ hiA1C++; hiA1Cp[p6]++; if(d1101) hiA1Cd[0]++; if(d111000) hiA1Cd[1]++; if(d11101000) hiA1Cd[2]++;
      if((d1101||d111000||d11101000)&&hiprint<200){ hiprint++; printf("HIALERT A1C t="); pr128(stdout,t); printf(" P=%ld w=11%d%d%d%d%d%d\n",-EL(1)/2,c[y+2],c[y+3],c[y+4],c[y+5],c[y+6],c[y+7]); } }
    else if(e1=='f'&&e2=='D'){ hiA1R++; hiA1Rp[p6]++; if(d1101) hiA1Rd[0]++; if(d111000) hiA1Rd[1]++; if(d11101000) hiA1Rd[2]++;
      if((d1101||d111000)&&hiprint<200){ hiprint++; printf("HIALERT A1R t="); pr128(stdout,t); printf(" cz-1=%d w=11%d%d%d%d%d%d\n",c[y-5],c[y+2],c[y+3],c[y+4],c[y+5],c[y+6],c[y+7]); } }
    else { hiODD++; printf("HIALERT A1odd t="); pr128(stdout,t); printf(" %c%c\n",e2,e1); } }
  if(e0=='D' && (e1=='S'||e1=='K')){ long u=y; hiWE++; if(!c[u+3]) hiWE0++;
    printf("HIWEND t="); pr128(stdout,t); printf(" after=%c u+3..u+11=",e1); for(int i=3;i<=11;i++) putchar('0'+c[u+i]); printf("\n"); }
  /* cascades: an F chain ('1' or '2') continues one iff the three events before it are O, W, D and the one before O is '1' */
  if(e0=='1'||e0=='2'){ int cont = (e1=='D'&&e2=='W'&&E(3)=='O'&&E(4)=='1');
    long lam=EL(0);
    if(cont&&cac){ if(can<64){ car[can]=EL(2); cal[can]=lam; } can++; if(e0=='2') hicend("CASCE",t); }
    else { if(cac) hicend("new",t);
      if(e0=='1'){ cac=1; can=0; cat=t; caP=0;
        /* origin key */
        if(e1=='D'&&e2=='W'&&E(3)=='O'&&E(4)=='o'){ strcpy(cakey, E(5)=='P'?"R":"F"); if(E(5)=='P') caP=(int)(-EL(5)/2); }
        else if(e1=='D'&&(e2=='M')) strcpy(cakey,"PIV");
        else if(e1=='a') strcpy(cakey, E(2)=='P'?"A1C":"A1R");
        else if(e1=='D'&&(e2=='S'||e2=='K')) strcpy(cakey,"WEND");
        else if(e1=='D'&&e2=='W'&&E(3)=='O'&&E(4)=='c') strcpy(cakey,"BCH2");
        else { cakey[0]='?'; cakey[1]=e1; cakey[2]=e2; cakey[3]=E(3); cakey[4]=E(4); cakey[5]=0; }
        hiwin(cas0, hnow+lam, 12);  /* S0 = c(h) c(h+1) ... after the chain (h = origin) */
        if(cakey[0]=='R'||cakey[0]=='F'){ if(leftblank(hnow)){ hiOLEND++; printf("HIOLEND t="); pr128(stdout,t); printf(" origin=%s P=%d lam=%ld S0=%s\n",cakey,caP,lam,cas0); } }
      } else if(e1=='D'&&e2=='W'&&E(3)=='O'&&E(4)=='o'&&leftblank(hnow)){ hiOLEND++; printf("HIOLEND t="); pr128(stdout,t); printf(" even lam=%ld via %c\n",lam,E(5)); } } }
  if(cac){ if(e0=='f'&&e1=='D') hicend("CASC1",t); else if(e0=='M') hicend("macro",t); else if(e0=='z'){ hiBZ++; hicend("B0Z",t); } }
}
static void hireport(void){
  printf("HI A0R P=1,2,3+: %llu %llu %llu  A0F %llu  A0->BCH1(3) %llu (with 000 after: %llu)  R1-trigger(A after CDE+F0 reads 01) %llu  odd %llu\n",hiA0R[1],hiA0R[2],hiA0R[3],hiA0F,hiA0B,hiA0Bpre,hiR1T,hiODD);
  printf("HI A1C %llu (1101 %llu, 111000 %llu, 11101000 %llu)  A1R %llu (1101 %llu, 111000 %llu, 11101000 %llu)\n",hiA1C,hiA1Cd[0],hiA1Cd[1],hiA1Cd[2],hiA1R,hiA1Rd[0],hiA1Rd[1],hiA1Rd[2]);
  printf("HI walk ends %llu (c(u+3)=0: %llu)  class-O LENDs %llu  B0Z ends %llu\n",hiWE,hiWE0,hiOLEND,hiBZ);
  printf("HI A1C reads 11+c(y+2..y+7):"); for(int i=0;i<64;i++) if(hiA1Cp[i]){ printf(" "); for(int b=5;b>=0;b--) putchar('0'+((i>>b)&1)); printf(":%llu",hiA1Cp[i]); } printf("\n");
  printf("HI A1R reads 11+c(y+2..y+7):"); for(int i=0;i<64;i++) if(hiA1Rp[i]){ printf(" "); for(int b=5;b>=0;b--) putchar('0'+((i>>b)&1)); printf(":%llu",hiA1Rp[i]); } printf("\n");
}
static int runD(long h){ int d=0; while(c[h+1+d]) d++; return d; }

static char wbuf[4096]; static int wl=0;
static char lastc='?'; static void RC(char ch){ lastc=ch; if(wl<4090) wbuf[wl++]=ch; else wbuf[4090]='+'; }
#define HT (1<<20)
static char*hw[HT]; static u64 hc[HT]; static u128 ht0[HT]; static u64 nw=0;
static void addword(u128 t){ wbuf[wl<4091?wl:4091]=0; u64 x=1469598103934665603ull; for(int i=0;wbuf[i];i++){ x^=(unsigned char)wbuf[i]; x*=1099511628211ull; }
  u64 j=x&(HT-1); while(hw[j] && strcmp(hw[j],wbuf)) j=(j+1)&(HT-1);
  if(!hw[j]){ if(nw>HT/2) return; hw[j]=strdup(wbuf); ht0[j]=t; nw++; } hc[j]++; }
/* counters */
static u64 nROLL, nIok, nIbad, nIna; char*gpbuf;
 static int havebuf=0; static int inbase=0, ptape_pre=0; static u64 basecnt=0,nstretch=0,nxp=0,XMAX=200; static u128 XT1=0,XT2=0; static u64 hist[7]; static u64 nCKM,nCKMcross,nCWALK,nES,nK,nCDE,nF0,nFCH1,nFCH2,nAF,nA1,nA0,nB0,nBCH1,nBCH2,nCK,nCKD,nCKDsteps,nfresh;
static int RMIN=12,LMIN=1000;
/* HC super-event logger state */
static int sevpend=0; static u128 pA=0,pB=0,pT=0; static int pl1=0,pl=0,pr=0,pset=0; static int maxdep=0; static u64 nSEV=0;
static void prPRE(void){ printf("PRE t="); pr128(stdout,pT); printf(" h=%ld l1=%d l=%d r=%d a=",ph,pl1,pl,pr); pr128(stdout,pA); printf(" b="); pr128(stdout,pB);
  if(pl1>=1&&pl1<120){ u128 M=((u128)1)<<pl1; printf(" c="); pr128(stdout,(pA%M+pB)%M); } printf(" maxdep=%d set=%d\n",maxdep,pset); }
/* CKH check state */
static int ckpend=0; static u128 ckT=0; static u64 ckH=0; static long ckh=0; static u64 nCKHok=0,nCKHbad=0,nCKHint=0,nCKHdepth[8]; static long CKHLOG=20, nlog=0;
static int ckhmatch(long h, u128 t){
  /* right: 0 at h, 1111 at h+1..h+4, m digits 1101, then 1111 */
  if(!(c[h+1]&&c[h+2]&&c[h+3]&&c[h+4])) return 0;
  long q=h+5; int m=0; while(c[q]&&c[q+1]&&!c[q+2]&&c[q+3]){ m++; q+=4; }
  if(!(c[q]&&c[q+1]&&c[q+2]&&c[q+3])) return 0;
  long qm=q;
  /* left levels */
  long pp=h-1; int k=0; long lev[64]; int len[64]; u128 dt=0; int n0=0;
  for(;;){ int n=0; long st0=pp; while(c[pp]&&c[pp-1]&&c[pp-2]&&c[pp-3]){ n++; pp-=4; }
    /* J in tape order at pp-7..pp: 0 1 1 1 1 1 0 1 */
    if(c[pp]&&!c[pp-1]&&c[pp-2]&&c[pp-3]&&c[pp-4]&&c[pp-5]&&c[pp-6]&&!c[pp-7]){
      if(k>=64) return 0; lev[k]=st0; len[k]=n; if(k==0){ n0=n; dt+=62+8*(u128)n; } else dt+=28+8*(u128)n; k++; pp-=8; continue; }
    /* top: 0101 1111^n at pp-3..pp after the ones */
    if(k>=1 && !c[pp-3]&&c[pp-2]&&!c[pp-1]&&c[pp]){
      int p=n; dt+=8*(u128)p+14*(u128)m;
      /* predicted hash */
      u64 Hp=H;
      #define SETP(i,v) do{ if(c[i]!=(v)){ if(v) Hp+=pw[i]; else Hp-=pw[i]; } }while(0)
      for(int i=0;i<k;i++){ long a=lev[i]; for(int d=0;d<len[i];d++){ SETP(a-1,0); SETP(a-3,0); a-=4; } }
      { long a=st0; for(int d=0;d<p;d++){ SETP(a-1,0); SETP(a-3,0); a-=4; } SETP(a-1,1); SETP(a-3,1); }
      { long b=h+5; for(int i=0;i<m;i++){ SETP(b+2,1); b+=4; } SETP(b+2,0); (void)qm; }
      ckpend=1; ckT=t+dt-(getenv("CKHPLANT")?2:0); ckH=Hp; ckh=h; nCKHdepth[k<7?k:7]++; if(k>maxdep) maxdep=k;
      if(nlog<CKHLOG){ nlog++; printf("CKH t="); pr128(stdout,t); printf(" depth=%d p=%d m=%d levels(n first):",k,p,m); for(int i=0;i<k;i++) printf(" %d",len[i]); printf(" dt="); pr128(stdout,dt); printf("\n"); }
      (void)n0; return 1; }
    return 0; }
}
/* ---- agent HM 2027-01-02: checks after every event (base rule or macro).  ph = pivot of the last CK^d stop.
 *  PHI   : a site j > h (right of the head) whose lookahead c(j+2..) reads (1110)^b 1101  -> violation of invariant HM-Phi
 *  FREEZE: the lookahead class of a site right of the head changes while the site lives     -> violation of Lemma HM-A
 *  PSI   : at every F chain start (F reading 1 after CDE or A1) with c(h+1) = 0: the class of c(h+1..) = 0 (1110)^b X;
 *          X = 1101 is PSI (Theorem HM-2), counted and printed.
 *  TH    : at every 64th macro, every occurrence of Theta = 0 (1110)^b 1101 on the tape, classified by side and left context.
 *  RT    : at every macro (C at the pivot h): the right side must read 0 1111 D^r T with D in {1111,1101}; T is classified.
 */
static void hmbase(u128 t, long y);
static unsigned long long hm_ev=0, hm_phi=0, hm_frz=0, hm_sR=0, hm_sH=0, hm_psi=0, hm_psic[2][17][4], hm_bases=0, hm_b00=0;
static unsigned long long hm_rt=0, hm_rt01=0, hm_rtnp=0, hm_rtlong=0; static int hm_pr=0;
#define RTK (1<<12)
static char*rtk[RTK]; static unsigned long long rtkc[RTK]; static unsigned long long rtkn=0;
static int zlook(long j){ long p=j+2; for(;;){ if(p+3>hi) return 16; int v=(c[p]<<3)|(c[p+1]<<2)|(c[p+2]<<1)|c[p+3]; if(v==14){ p+=4; continue; } zend[j]=p+4; return v; } }
static void bstr(int v, char*o){ if(v==16){ strcpy(o,"$$$$"); return;} for(int i=0;i<4;i++) o[i]='0'+((v>>(3-i))&1); o[4]=0; }
static void hmbase(u128 t, long y){ hm_bases++; if(!c[y]) { hm_b00++; return; } for(int k=0;k<nz;k++) if(zl[k]>=y){ hm_b00++; return; } }
static void hmright(u128 t, int st, long h){
  hm_rt++;
  if(st!=SC || c[h] || !(c[h+1]&&c[h+2]&&c[h+3]&&c[h+4])){ hm_rtnp++; return; }
  long q=h+5; while(q+3<=hi && c[q]&&c[q+1]&&c[q+3]) q+=4;
  if(q+1==hi && !c[q] && c[q+1]){ hm_rt01++; return; }
  char key[96]; int n=0; long e=hi; if(e-q>60){ hm_rtlong++; n+=sprintf(key,"LONG:"); e=q+60; } for(long i=q;i<=e;i++) key[n++]='0'+c[i]; key[n]=0;
  unsigned long long x=1469598103934665603ull; for(int i=0;key[i];i++){ x^=(unsigned char)key[i]; x*=1099511628211ull; }
  unsigned long long w=x&(RTK-1); while(rtk[w]&&strcmp(rtk[w],key)) w=(w+1)&(RTK-1);
  if(!rtk[w]){ if(rtkn>RTK/2) return; rtk[w]=strdup(key); rtkn++; printf("RTNEW t="); pr128(stdout,t); printf(" T=%s h-piv=%ld\n",key,h-ORG-ph); }
  rtkc[w]++; }

/* TH: Theta = 0 (1110)^b 1101 occurrences on the whole tape, scanned at every 64th macro (C at the pivot h) */
#define THK (1<<12)
static char*thk[THK]; static unsigned long long thkc[THK], thkn=0, th_scans=0, th_occ=0, hm_mac=0;
static void hmtheta(u128 t, long h){ th_scans++;
  for(long j=lo;j+4<=hi;j++){ if(c[j]) continue; long p=j+1; int b=0; while(p+3<=hi && c[p]&&c[p+1]&&c[p+2]&&!c[p+3]){ b++; p+=4; }
    if(!(p+3<=hi && c[p]&&c[p+1]&&!c[p+2]&&c[p+3])) continue;
    th_occ++; char key[64]; int n=sprintf(key,"%s b=%d left=",(j<h)?"L":"R",b); for(long i=j-8;i<j;i++) key[n++]=(i<lo)?'$':'0'+c[i]; key[n]=0;
    unsigned long long x=1469598103934665603ull; for(int i=0;key[i];i++){ x^=(unsigned char)key[i]; x*=1099511628211ull; }
    unsigned long long w=x&(THK-1); while(thk[w]&&strcmp(thk[w],key)) w=(w+1)&(THK-1);
    if(!thk[w]){ if(thkn>THK/2) continue; thk[w]=strdup(key); thkn++; printf("THNEW t="); pr128(stdout,t); printf(" %s j-h=%ld ",key,j-h); ptape("TAPE",t,SC,h); }
    thkc[w]++; } }
static void hmev(u128 t, int st, long h, int ismacro, char lc){
  hm_ev++;
  if(ismacro){ hmright(t,st,h); if((hm_mac++&63)==0) hmtheta(t,h); }
  if(!ismacro && st==SF && c[h] && (lc=='D'||lc=='a')){   /* F chain start */
    int src = lc=='D'?0:1;
    if(!c[h+1]){ long p=h+2; int b=0, cl;
      for(;;){ if(p+3>hi){ cl=16; break; } int v=(c[p]<<3)|(c[p+1]<<2)|(c[p+2]<<1)|c[p+3]; if(v==14){ b++; p+=4; continue; } cl=v; break; }
      hm_psic[src][cl][b<3?b:3]++;
      if(cl==13){ hm_psi++; if(hm_pr<40){ hm_pr++; printf("HMPSI src=%c b=%d t=",lc,b); pr128(stdout,t); printf(" "); ptape("TAPE",t,st,h); } } } }
  for(int k=0;k<nz;k++){ long j=zl[k];
    if(j<=h){ hm_sH++; zcls[j]=-1; continue; }          /* at or left of the head */
    hm_sR++;
    if(zcls[j]<0){ zcls[j]=zlook(j); }
    else if(wmax>=j && wmin<=zend[j]){ int v=zlook(j); if(v!=zcls[j]){ hm_frz++; if(hm_pr<40){ hm_pr++; printf("HMFREEZE t="); pr128(stdout,t); printf(" j-h=%ld\n",j-h); } zcls[j]=v; } }
    if(zcls[j]==13 || (getenv("PLANT") && zcls[j]==15)){ hm_phi++; if(hm_pr<40){ hm_pr++; printf("HMPHI t="); pr128(stdout,t); printf(" j-h=%ld ",j-h); ptape("TAPE",t,st,h); } } }
  wmin=1L<<60; wmax=-1; }
static void hmreport(void){ char o[8]; printf("HMTH scans %llu occurrences %llu classes %llu\n",th_scans,th_occ,thkn); for(unsigned long long w=0;w<THK;w++) if(thk[w]) printf("HMTHKEY %llu %s\n",thkc[w],thk[w]);
  printf("HM events %llu  sites right of head (summed over events) %llu, at/left %llu  PHI %llu  FREEZE %llu  PSI %llu  zover %llu\n",hm_ev,hm_sR,hm_sH,hm_phi,hm_frz,hm_psi,hmzover);
  printf("HM bases(P>=2) %llu  with a 00 at >= y-1 (pre-sweep) %llu\n",hm_bases,hm_b00);
  for(int s=0;s<2;s++) for(int a=0;a<17;a++) for(int b=0;b<4;b++) if(hm_psic[s][a][b]){ bstr(a,o); printf("HMPSIC %s c(h+1..)=0(1110)^%d%s %s %llu\n", s?"A1":"CDE", b, b==3?"+":"", o, hm_psic[s][a][b]); }
  printf("HMRT macros %llu  not-at-pivot %llu  T=01 %llu  long %llu  other classes %llu\n",hm_rt,hm_rtnp,hm_rt01,hm_rtlong,rtkn);
  for(unsigned long long w=0;w<RTK;w++) if(rtk[w]) printf("HMRTKEY %llu %s\n",rtkc[w],rtk[w]); }
int main(int argc,char**argv){ LWON = getenv("LW")?1:0; if(getenv("XT1")) XT1=(u128)strtold(getenv("XT1"),0); if(getenv("XT2")) XT2=(u128)strtold(getenv("XT2"),0); if(getenv("XMAX")) XMAX=atoll(getenv("XMAX")); if(getenv("RMIN")) RMIN=atoi(getenv("RMIN")); if(getenv("LMIN")) LMIN=atoi(getenv("LMIN")); if(getenv("CKHLOG")) CKHLOG=atol(getenv("CKHLOG"));
  if(argc<6){fprintf(stderr,"usage\n");return 1;}
  u128 TMAX=(u128)strtold(argv[1],0); int FL=atoi(argv[2]); FILE*out = strcmp(argv[3],"-")? fopen(argv[3],"wb"):0;
  u128 T1=(u128)strtold(argv[4],0); u64 SAMP=strtoull(argv[5],0,10); double CPU = argc>6? atof(argv[6]) : 1e18;
  pw[0]=1; for(long i=1;i<NW;i++) pw[i]=pw[i-1]*0x100000001B3ull;
  /* INIT: A $|$ -> C $| 0 1 1 $ ; head at ORG-1 */
  int st=SC; long h=ORG-1; u128 t=3; H=0;
  const char*TS=getenv("TAPE");
  if(!TS){ setc(ORG,1); setc(ORG+1,1); }
  else { long k=0; lo=hi=ORG; for(const char*q=TS;*q;q++){ if(*q=='['){ h=ORG+k; continue;} if(*q==']') continue; setc(ORG+k,*q-'0'); k++; }
    t=0; const char*ss=getenv("ST"); if(ss) st= ss[0]=='A'?SA: ss[0]=='B'?SB: ss[0]=='F'?SF: SC; }
  int STOPB = getenv("STOPB")?1:0;
  u64 nev=0; int x08=0; int prevB0Z=0; long sweep_start=0; int insweep=0; int sweepn=0;
  const char*SF_ = argc>7? argv[7] : 0;   /* state file: resume from it if it exists, write it at the end */
  if(SF_){ FILE*g=fopen(SF_,"rb"); if(g){ u64 *cn[]={&nCKM,&nCKMcross,&nCWALK,&nES,&nK,&nCDE,&nF0,&nFCH1,&nFCH2,&nAF,&nA1,&nA0,&nB0,&nBCH1,&nBCH2,&nCK,&nCKD,&nCKDsteps,&nfresh};
      memset(c,0,sizeof c); int ok=1;
      ok&=fread(&st,sizeof st,1,g)==1; ok&=fread(&h,sizeof h,1,g)==1; ok&=fread(&t,sizeof t,1,g)==1; ok&=fread(&lo,sizeof lo,1,g)==1; ok&=fread(&hi,sizeof hi,1,g)==1;
      ok&=fread(&H,sizeof H,1,g)==1; ok&=fread(&nev,sizeof nev,1,g)==1; ok&=fread(&prevB0Z,sizeof prevB0Z,1,g)==1; ok&=fread(&insweep,sizeof insweep,1,g)==1; ok&=fread(&sweepn,sizeof sweepn,1,g)==1;
      for(int i=0;i<19;i++) ok&=fread(cn[i],8,1,g)==1;
      ok&=fread(c+lo,1,hi-lo+1,g)==(size_t)(hi-lo+1); fclose(g); if(!ok){ fprintf(stderr,"bad state file\n"); return 2; }
      printf("RESUME t="); pr128(stdout,t); printf("\n"); zrebuild(); } }
  clock_t c0=clock(); time_t w0=time(0); (void)c0;
  while(t<TMAX){
    nev++;
    if(ckpend && t>=ckT){ ckpend=0; if(t==ckT && st==SC && h==ckh && H==ckH) nCKHok++; else { nCKHbad++; printf("CKHBAD t="); pr128(stdout,t); printf("\n"); } }
    if(out && (t<=T1 || nev%SAMP==0)){ u64 r[3]={(u64)t,(u64)(t>>64),key(st,h)}; fwrite(r,8,3,out); }
    if((nev&0xFFFFF)==0 && difftime(time(0),w0)>CPU){ printf("CPULIMIT\n"); break; }
    if(h<1000||h>NW-1000){ printf("TAPE\n"); break; }
    if(t>>120){ printf("T2^120 stop\n"); break; }
    if(LWON){ curt=t; curc="aAbBcC??fF"[st*2+c[h]]; }
    havebuf=0; int wasB0Z=0; int ismacro=0; u128 tbefore=t; int stbefore=st; long hbefore=h;
    if((FL&1024) && !inbase && t>=XT1 && t<=XT2 && nxp<XMAX){ static char pbuf[1<<17]; FILE*pf=fmemopen(pbuf,sizeof pbuf,"w"); ptapef(pf,"EXIT",t,st,h); fclose(pf); havebuf=1; gpbuf=pbuf; }
    switch(st){
    case SC:
      if(c[h]){ long k=h; while(c[k]) k--; t+=h-k; h=k; nCWALK++; RC('W'); break; }
      /* C reads 0 */
      if((FL&256) && c[h+1]&&c[h+2]&&c[h+3]&&c[h+4]){
        /* ROLL (agGB_roll.rule): L = 0101 1111^n left of h; right: 1111 then k>=1 digits 1101, then 0 1, then blank */
        long p=h-1; int n=0; while(c[p]&&c[p-1]&&c[p-2]&&c[p-3]){ n++; p-=4; }
        int Lok = (!c[p-3]&&c[p-2]&&!c[p-1]&&c[p]);
        long q=h+5; int k=0; while(c[q]&&c[q+1]&&!c[q+2]&&c[q+3]){ k++; q+=4; }
        int Rend = (k>=1 && !c[q] && c[q+1]); if(Rend) for(long j=q+2;j<=hi;j++) if(c[j]){ Rend=0; break; }   /* 0 1 and nothing written beyond */
        if(Lok&&Rend){ curc='R';
          long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* 1111 -> 0101 */
          setc(pp-1,1); setc(pp-3,1);                                                  /* 0101 -> 1111 */
          long qq=h+5; for(int i=0;i<k;i++){ setc(qq+2,1); qq+=4; }                     /* k digits 1101 -> 1111 */
          setc(qq,1); setc(qq+1,1); setc(qq+2,0); setc(qq+3,1); setc(qq+4,0); setc(qq+5,1); /* then 1101 0 1 */
          t += 62 + 8*(u128)n + 14*(u128)k; nROLL++; ismacro=1;
          if(FL&512){ ptape("ROLL",t,st,h); }
          if(FL&8192){ printf("RL t="); pr128(stdout,t); printf(" h=%ld n=%d k=%d\n",h-ORG,n,k); }
          break; }
      }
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
        if(Mok&&Rok&&!(FL&2)){ curc='M';
          long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* L_low 1111 -> 0101 */
          pp=p-5; for(int i=0;i<pk;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }      /* L_high trailing 1111 -> 0101 */
          setc(pp-1,1); setc(pp-3,1);
          long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; } setc(qq+2,0);
          t += 56 + 8*(u128)n + 8*(u128)pk + 14*(u128)m; nCKM++; ismacro=1; break;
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
            if((FL&8192) && sevpend){ sevpend=0; printf("POST t="); pr128(stdout,t); printf(" h=%ld l1=%d l=%d r=%d a=",h-ORG,l1<0?l:l1,l,r); pr128(stdout,a); printf(" b="); pr128(stdout,b); printf("\n"); ptape("TAPE",t,st,h);
              wbuf[wl<4091?wl:4091]=0; printf("WORDS %s\n",wbuf); }
            u128 room = (((u128)1<<l)-1) - a; u128 d = room<b? room:b;
            if(d==0){ goto fine; } curc='X';   /* cannot happen when Lok&&Rok; kept as a guard */
            u128 a2=a+d, b2=b-d; u128 alow = a & ((((u128)1)<<l1)-1);
            if(l1>=1 && r>=l1 && l1<120){ u128 M=((u128)1)<<l1; u128 res=(alow + b) % M; if(res==M-2) nIok++; else nIbad++;
              { static u128 lastres=~(u128)0; static int lastl1=-1, lastl=-1; static long lasth=0; static u64 nchg=0;
                if(M-res!=lastres || l1!=lastl1 || l!=lastl || h!=lasth){ nchg++; if(nchg<=3000){ printf("IRES t="); pr128(stdout,t); printf(" h=%ld l1=%d l=%d r=%d c=M-",h-ORG,l1,l,r); pr128(stdout,M-res); printf("\n"); }
                  lastres=M-res; lastl1=l1; lastl=l; lasth=h; } } } else nIna++;
            u128 cross = (l1<l)? (alow + d) >> l1 : 0;
            t += (u128)34*d + (u128)8*(d - pc(a2) + pc(a)) + (u128)14*(d - pc(b) + pc(b2)) + (u128)22*cross;
            pp=h-1; for(int i=0;i<l;i++){ if(i==l1 && l1<l) pp-=5; int bit=(int)((a2>>i)&1); setc(pp,1); setc(pp-1,bit); setc(pp-2,1); setc(pp-3,bit); pp-=4; }
            qq=h+5; for(int i=0;i<r;i++){ int bit=(int)((b2>>i)&1); setc(qq,1); setc(qq+1,1); setc(qq+2,bit); setc(qq+3,1); qq+=4; }
            nCKD++; nCKDsteps+=(u64)d; nCKMcross+=(u64)cross; ismacro=1;
            pA=a2; pB=b2; pT=t; pl1=l1; pl=l; pr=r; ph=h-ORG; pset=1;
            if(LWON){ svlo=lo; svhi=hi; svh=h; svt=t; memcpy(sv+lo,c+lo,hi-lo+1); }
            if((FL&128) && ((b2==0 && r>=RMIN)||(a2==(((u128)1<<l)-1) && l>=LMIN))) ptape(b2==0?"EP":"LF",t,st,h);
            if((FL&4) && b2==0 && r>=16){ printf("EPOCH t="); pr128(stdout,t); printf(" r=%d l1=%d l=%d width=%ld lo=%ld ev=%llu key=%016llx z2=%ld z3=%ld\n",r,l1,l,hi-lo+1,lo-ORG,nev,key(st,h),z2(),z3()); fflush(stdout); }
            if((FL&8) && t>=T1){ printf("TAPE t="); pr128(stdout,t); printf(" l1=%d l=%d r=%d %s ",l1,l,r, a2==(((u128)1<<l)-1)?"Lfull":"R0"); for(long i=lo;i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
            if(FL&64){ printf("CKD t="); pr128(stdout,t); printf(" h=%ld l1=%d l=%d r=%d d=",h-ORG,l1,l,r); pr128(stdout,d); printf(" cross="); pr128(stdout,cross); printf(" %s\n", a2==(((u128)1<<l)-1)?"Lfull":"R0"); }
          } else {
            /* single CK: L +1, R -1 */ curc='Y';
            long pp=h-1; for(int i=0;i<n;i++){ setc(pp-1,0); setc(pp-3,0); pp-=4; }   /* 1111 -> 0101 */
            setc(pp-1,1); setc(pp-3,1);                                                  /* 0101 -> 1111 */
            long qq=h+5; for(int i=0;i<m;i++){ setc(qq+2,1); qq+=4; }                     /* 1101 -> 1111 */
            setc(qq+2,0);                                                                 /* 1111 -> 1101 */
            t += 34 + 8*(u128)n + 14*(u128)m; nCK++; ismacro=1;
          }
          break;
        }
      }
      fine:
      if((FL&4096) && !ckpend) ckhmatch(h,t);
      if(!c[h+1]){ x08=1; break; }
      if(c[h+2]){ if((FL&8192)&&insweep){ printf("SEV SWEND t="); pr128(stdout,t); printf(" n=%d h=%ld\n",sweepn,h-ORG); ptape("TAPE",t,st,h); }
        setc(h,1); h+=3; st=SF; t+=3; nCDE++; RC('D'); if(insweep&&(FL&4)){ printf("SWEEPEND t="); pr128(stdout,t); printf(" n=%d pos=%ld right=%d%d%d%d%d%d\n",sweepn,h-3-ORG-(lo-ORG),c[h-1],c[h],c[h+1],c[h+2],c[h+3],c[h+4]); } insweep=0; break; }
      if(c[h+3]){ if(prevB0Z){ nfresh++; insweep=1; sweepn=0; sweep_start=h; if(FL&8192){ nSEV++; printf("SEV FRESH t="); pr128(stdout,t); printf(" h=%ld\n",h-ORG); ptape("TAPE",t,st,h); prPRE(); maxdep=0; sevpend=1; } }
        setc(h,1); h+=2; t+=4; nES++; RC('S'); sweepn++; break; }
      if(FL&8192){ nSEV++; printf("SEV K t="); pr128(stdout,t); printf(" h=%ld\n",h-ORG); ptape("TAPE",t,st,h); prPRE(); maxdep=0; sevpend=1; }
      setc(h,1); h+=3; t+=3; nK++; RC('K'); if(FL&4){ printf("K t="); pr128(stdout,t); printf(" pos=%ld off=%ld next=%d tape ",h-ORG,h-lo,c[h+1]);
        for(long i=lo;i<=hi&&i<h+60;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); } break;
    case SF:
      if(!c[h]){ setc(h,1); h++; st=SA; t++; nF0++; RC('f'); break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&8192) && leftblank(k)){ nSEV++; printf("SEV LENDF t="); pr128(stdout,t); printf(" L=%ld h=%ld lo=%ld hi=%ld\n",L,h-ORG,lo-ORG,hi-ORG); ptape("TAPE",t,st,h); prPRE(); plw(h,runD(h)); psaved(); prg(); maxdep=0; sevpend=1; }
        if((FL&32) && leftblank(k)){ if(FL&128) ptape("LENDF",t,st,h); printf("LEND t="); pr128(stdout,t); printf(" F L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld z2=%ld z3=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG,z2(),z3()); }
        for(long i=h;i>k;i-=2) setc(i,0);
        t+=L; h=k; if(L&1){ st=SB; nFCH1++; RC('1'); } else { st=SF; nFCH2++; RC('2'); } }
      break;
    case SA:
      if(c[h]&&!c[h+1]){ while(c[h]&&!c[h+1]){ setc(h,0); setc(h+1,1); h+=2; t+=2; } nAF++; RC('P'); break; }
      if(c[h]){ setc(h,0); h++; st=SF; t++; nA1++; RC('a'); } else { setc(h,1); h++; st=SB; t++; nA0++; RC('o'); }
      break;
    case SB:
      if(!c[h]){ wasB0Z = !c[h-1]; setc(h,1); h--; st=SC; t++; nB0++; RC(wasB0Z?'z':'O'); break; }
      { long k=h; while(c[k]) k--; long L=h-k;
        if((FL&8192) && leftblank(k)){ nSEV++; printf("SEV LENDB t="); pr128(stdout,t); printf(" L=%ld h=%ld lo=%ld hi=%ld\n",L,h-ORG,lo-ORG,hi-ORG); ptape("TAPE",t,st,h); prPRE(); maxdep=0; sevpend=1; }
        if((FL&32) && leftblank(k)){ printf("LEND t="); pr128(stdout,t); printf(" B L=%ld par=%ld right=%d%d%d%d%d%d lo=%ld\n",L,L&1,c[h+1],c[h+2],c[h+3],c[h+4],c[h+5],c[h+6],lo-ORG); }
        for(long i=h-1;i>k;i-=2) setc(i,0);
        t+=L; h=k; if(L&1){ st=SF; nBCH1++; RC('b'); } else { st=SB; nBCH2++; RC('c'); if(STOPB){ ptape("BCH2",t,st,h); printf("BCH2STOP\n"); goto done; } } }
      break;
    }
    if(x08) break;
    hmev(t,st,h,ismacro,lastc);
    if(LWON){ char ch = ismacro? 'M' : lastc; long ll = (long)(hbefore-h); rgpush(ch,hbefore,ll); hiev(t,h); }
    if(FL&1024){
      if(ismacro && !inbase) wl=0;
      if(!ismacro){ if(!inbase){ inbase=1; nstretch++; basecnt=0; if(havebuf && nxp<XMAX){ nxp++; ptape_pre=1; extern char*gpbuf; char*gpbuf2=gpbuf;
 fputs(gpbuf2,stdout); } } basecnt++; }
      else if(inbase){ inbase=0; addword(tbefore); wl=0; hist[basecnt<1?0: basecnt<10?1: basecnt<100?2: basecnt<1000?3: basecnt<10000?4: basecnt<100000?5:6]++; if(ptape_pre){ printf("RET n=%llu %s\n",basecnt,wbuf); ptape_pre=0; } }
    }
    if((FL&8192) && !(FL&1024) && ismacro && !sevpend) wl=0;   /* HC: keep the base-rule word since the last macro; while a super-event is pending keep it all */
    if(ckpend && ismacro){ ckpend=0; nCKHint++; }
    prevB0Z = wasB0Z;
  }
  done:
  if(out) fclose(out);
  if(SF_ && !x08){ FILE*g=fopen(SF_,"wb"); u64 *cn[]={&nCKM,&nCKMcross,&nCWALK,&nES,&nK,&nCDE,&nF0,&nFCH1,&nFCH2,&nAF,&nA1,&nA0,&nB0,&nBCH1,&nBCH2,&nCK,&nCKD,&nCKDsteps,&nfresh};
    fwrite(&st,sizeof st,1,g); fwrite(&h,sizeof h,1,g); fwrite(&t,sizeof t,1,g); fwrite(&lo,sizeof lo,1,g); fwrite(&hi,sizeof hi,1,g);
    fwrite(&H,sizeof H,1,g); fwrite(&nev,sizeof nev,1,g); fwrite(&prevB0Z,sizeof prevB0Z,1,g); fwrite(&insweep,sizeof insweep,1,g); fwrite(&sweepn,sizeof sweepn,1,g);
    for(int i=0;i<19;i++) fwrite(cn[i],8,1,g); fwrite(c+lo,1,hi-lo+1,g); fclose(g); }
  if(FL&2048){ for(u64 j=0;j<HT;j++) if(hw[j]){ printf("WORD %llu t0=",hc[j]); pr128(stdout,ht0[j]); printf(" %s\n",hw[j]); } }
  if(x08){ ptape("X08TAPE",t,st,h); printf("X08 t="); pr128(stdout,t); printf(" h=%ld\n",h-ORG); }
  printf("END t="); pr128(stdout,t); printf(" events=%llu width=%ld lo=%ld\n",nev,hi-lo+1,lo-ORG);
  printf("CKHOK %llu CKHBAD %llu CKHINT %llu depth1..7+ %llu %llu %llu %llu %llu %llu %llu\n",nCKHok,nCKHbad,nCKHint,nCKHdepth[1],nCKHdepth[2],nCKHdepth[3],nCKHdepth[4],nCKHdepth[5],nCKHdepth[6],nCKHdepth[7]);
  hmreport(); printf("SEVS %llu\n",nSEV); if(LWON){ hireport(); hkreport(); }
  if(LWON){ printf("HG bfa %llu ; lambda1 climbs by predecessor (Dfa, bfa, Pa, other) x CWALK length s=0..6,7+:\n",nBFA); for(int i=0;i<4;i++){ printf("HG L1 %d:",i); for(int j=0;j<8;j++) printf(" %llu",nL1[i][j]); printf("\n"); } } printf("INV ok %llu bad %llu na %llu\n",nIok,nIbad,nIna); printf("ROLL %llu stretches %llu hist(<1,<10,<100,<1e3,<1e4,<1e5,more) %llu %llu %llu %llu %llu %llu %llu\n",nROLL,nstretch,hist[0],hist[1],hist[2],hist[3],hist[4],hist[5],hist[6]); printf("CWALK %llu ES %llu K %llu CDE %llu F0 %llu FCH1 %llu FCH2 %llu AF %llu A1 %llu A0 %llu B0 %llu BCH1 %llu BCH2 %llu CK %llu CKD %llu CKDsteps %llu fresh %llu CKM %llu CKMcross %llu\n",
    nCWALK,nES,nK,nCDE,nF0,nFCH1,nFCH2,nAF,nA1,nA0,nB0,nBCH1,nBCH2,nCK,nCKD,nCKDsteps,nfresh,nCKM,nCKMcross);
  return 0;
}
