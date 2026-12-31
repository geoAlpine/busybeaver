/* agFH_aud.c (agent FH): independent audit of AGEQ's EQ-3 / EQ-4 / EQ-5 on random tapes.
   M06 rules re-implemented from the P/Q lines of agEL_m06.rule (no TM table).
   Phases: E-phase (landing s .. start rule END/CH0/CH1, ends at the D-event y_s);
           D-phase (y_s .. TURN at y0, ends at the landing s').
   At each phase end every w1/w2 occurrence is SAME (occurrence at q before), DSHIFT (D-phase: at q+1 before) or CREATED.
   Created ones are classified by EQ-3's list; anything else is UNLISTED.  Every X_H is traced to its root.
   usage: aud NTAPES W MAXEV SEED0 [VERB] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TS (1<<15)
#define OR (TS/2)
unsigned char tp[TS]; static unsigned char S[TS];
static int occ[TS], occ2[TS];            /* occurrence id at q (0 = none), current and new */
static int lo, hi, H, ST;
enum { C_INIT=0, C_R1O, C_R1E, C_R2, C_R3, C_R4, C_R5, C_ENDm3, C_CH0w2, C_CH1w2, C_Dm2, C_Dm5s, C_UNL, NC };
static const char *CN[NC]={"INITIAL","R1odd","R1even","R2","R3","R4","R5","END-x3","CH0w2-7","CH1w2","TURN-2","TURN-5straddle","UNLISTED"};
static int idcls[2000000]; static int nid;
static long ccount[NC], xroot[NC], nxh, nxf, flipcnt, nflipx, dshift, ntapes;
static unsigned long long rs; static unsigned char P0[TS]; static int porig[TS], po2[TS], hiP; static unsigned char k2flag[TS], k2f2[TS]; static long fh5bad2; static long k2ch0, fh5bad; static long fh2bad, fh1bad, ch1n, ch0n, flipl, ch0o[10], ch1o[10], r2o[10], ccl[20];
static int isR2(int x){ extern unsigned char tp[]; return tp[x+1]==0&&tp[x+2]==1&&tp[x+3]==0&&tp[x+4]==1&&tp[x+6]==0; } static long w2m2,w2m2e;
static unsigned rnd(void){ rs ^= rs<<13; rs ^= rs>>7; rs ^= rs<<17; return (unsigned)(rs>>11); }
static void wr(int y,int v){ tp[y]=v; if(y<lo)lo=y; if(y>hi)hi=y; }
static int isw(const unsigned char *t,int q){ /* 1 = w1 0110110, 2 = w2 0110100 */
  if(t[q]||!t[q+1]||!t[q+2]||t[q+3]||!t[q+4]||t[q+6]) return 0; return t[q+5]?1:2; }
static int A,B;  /* scan range */
static void rng(void){ A=lo-10; B=hi+3; }
int main(int argc,char**argv){ setvbuf(stdout,0,_IOLBF,0);
  int N=atoi(argv[1]), W=atoi(argv[2]); long MAXEV=atol(argv[3]); rs=strtoull(argv[4],0,10)*2654435761ULL+12345; int VERB=argc>5?atoi(argv[5]):0;
  long unl_print=0;
  for(int tn=0;tn<N;tn++){
    memset(tp,0,sizeof tp); memset(occ,0,sizeof occ);
    long ev=0; int ok=1;
    if(W==0){ lo=hi=OR; wr(OR-1,1); wr(OR,1); H=OR+1; ST='E'; goto started; }
    lo=OR; hi=OR+W-1; for(int i=0;i<W;i++) tp[OR+i]=rnd()&1;
    H=OR+W/4+rnd()%(W/2); ST='D';
    /* run D-rules until the first TURN */
    while(1){ int y=H; if(tp[y]){int k=0;while(tp[y-k])k++;H=y-k;}
      else if(tp[y-1]){wr(y-1,0);wr(y,1);H=y-2;}
      else { int n=0; while(tp[y+1+n])n++; wr(y-1,1);wr(y,1);for(int i=0;i<n;i++)wr(y+1+i,0); H=y+1+n; ST='E'; break; }
      if(H<100){ok=0;break;} }
    if(!ok) continue;
    started: ntapes++; memset(porig,0,sizeof porig); { int phase=0; int sprev=-1; int lastEND=-1, lastENDtype=-1;
    rng(); for(int q=A;q<=B;q++) if(isw(tp,q)){ occ[q]=++nid; idcls[nid]=C_INIT; }
    int stop=0;
    while(!stop && ev<MAXEV){
      /* ---- E-phase from landing s ---- */
      int s=H; phase++;
      /* FH-2: every 00 pair at p>=s is SAME from the previous landing (p>=sprev, 00 there) or END-created at lastEND+2 */
      if(sprev>=0){ for(int p=s;p<=hi+2;p++){ if(tp[p]||tp[p+1]) { po2[p]=0; continue; }
          if(p>=sprev && P0[p]==0 && P0[p+1]==0 && p<=hiP+2) po2[p]= p>hiP? 1 : porig[p];
          else if(p>hiP) po2[p]=1;
          else if(lastEND>=0 && p==lastEND+2) po2[p]=2+lastENDtype;
          else { fh2bad++; po2[p]=9; if(fh2bad<10) printf("FH2 violation tape %d phase %d p-s=%d\n",tn,phase,p-s); } }
        for(int p=s;p<=hi+2;p++) porig[p]=po2[p]; }
      else { for(int p=s;p<=hi+2;p++) porig[p]= (tp[p]||tp[p+1])?0: (p>hi?1:8); }
      memcpy(P0+lo-12,tp+lo-12,hi-lo+30); hiP=hi; sprev=s; lastEND=-1;
      memcpy(S+lo-12,tp+lo-12,hi-lo+30);
      int endr=0,x=0,bb=0,endA=0;
      while(1){
        if(H<64||H>TS-64){stop=1;break;}
        x=H; ev++;
        if(tp[x+1]==1){
          if(tp[x+2]==0){
            if(tp[x+3]==1){int n=0;while(tp[x+4+n])n++; wr(x,1);wr(x+1,0);wr(x+2,1);wr(x+3,1);for(int i=0;i<n;i++)wr(x+4+i,0);H=x+4+n;continue;}
            else {wr(x,1);wr(x+1,1);wr(x+2,1);H=x+3;continue;}
          } else {
            int ok2 = tp[x+3]==1 || tp[x+4]==0 || tp[x+6]==1;
            if(!ok2){ nxh++; int id=occ[x]; int c = id? idcls[id] : -1;
              if(c<0){ printf("XH-NOT-AT-LANDING tape %d\n",tn); }
              else xroot[c]++;
              if(VERB && c!=C_INIT && c!=C_R1O && c!=C_R2 && c!=C_R3 && c!=C_R4 && c!=C_R5) printf("XH root %s tape %d seed-index\n", c>=0?CN[c]:"none", tn);
              stop=1; break; }
            if(tp[x+3]==0){ k2flag[x+2] = (tp[x-1]==0 && tp[x-2]==1); k2f2[x+2]=0; } else k2f2[x+6]=1;
            endA = tp[x+3]==1; lastEND=x; lastENDtype = endA?0:(tp[x+4]==0?1:(tp[x+5]?3:2));
            wr(x,0);wr(x+1,1);wr(x+2,0);H=x-1;ST='D';endr=1;break;
          }
        } else {
          if(tp[x-1]==1){ if(phase>1){ ch0n++; ch0o[porig[x]<10?porig[x]:9]++; if(isR2(x)) { r2o[porig[x]]++; } if(porig[x]>=2&&porig[x]<=5){ k2ch0++; if(!k2flag[x]) fh5bad++; if(!k2flag[x] && !k2f2[x]) fh5bad2++; } } wr(x-1,0);wr(x,0);wr(x+1,1);H=x-1;ST='D';endr=2;break; }
          int n=0; while(tp[x-2-2*n]==1&&tp[x-1-2*n]==0)n++;
          if(n>=1&&tp[x-1-2*n]==1){ int m=n-1; bb=x-2*m-3;
            if(phase>1){ ch1n++; if(m!=0||tp[bb-1]!=0||tp[bb-2]!=1||x==s) fh1bad++; ch1o[porig[x]<10?porig[x]:9]++; }
            if(tp[bb-1]==0&&tp[bb-2]==0){ flipcnt++; if(phase>1) flipl++; int u=bb-1; while(tp[u-1]==0 && u>lo-5) u--; if(occ[u-6]){ nflipx++; if(VERB) printf("FLIP next to occurrence class %s tape %d runlen %d\n",CN[idcls[occ[u-6]]],tn,bb-u); } }
            wr(bb,0);wr(bb+1,0);for(int y=bb+2;y<=x+1;y++)wr(y,1);H=bb;ST='D';endr=3;break; }
          nxf++; stop=1; break;
        }
      }
      if(stop) break;
      /* classify at y_s */
      rng(); memset(occ2+A-2,0,(B-A+5)*sizeof(int));
      for(int q=A;q<=B;q++){ int w=isw(tp,q); if(!w) continue;
        if(isw(S,q)){ occ2[q]=occ[q]; continue; }
        int c=C_UNL;
        if(endr==1){ if(q==x+2 && endA) c=C_R4; else if(q==x-3 && w==2 && !endA) c=C_ENDm3; }
        else if(endr==2){ if(q==x) c=C_R2; else if(q==x-7) c= (w==1)?C_R3:C_CH0w2; }
        else { if(q==bb-6 && w==1) c=C_R5; else if(w==2 && (q==bb-6||q==bb-5)) c=C_CH1w2; }
        if(c==C_UNL && unl_print<20){ unl_print++; printf("UNLISTED E endr=%d q-x=%d w=%d tape %d\n",endr,q-x,w,tn); }
        ccount[c]++; if(phase>1) ccl[c]++; occ2[q]=++nid; idcls[nid]=c; if(nid>1900000){ nid=0; }
      }
      memcpy(occ+A-2,occ2+A-2,(B-A+5)*sizeof(int));
      /* ---- D-phase from y_s ---- */
      int ys=H; memcpy(S+lo-12,tp+lo-12,hi-lo+30);
      int y0=0,nT=0;
      while(1){ int y=H; ev++; if(H<64){stop=1;break;}
        if(tp[y]){int k=0;while(tp[y-k])k++;H=y-k;}
        else if(tp[y-1]){wr(y-1,0);wr(y,1);H=y-2;}
        else { int n=0; while(tp[y+1+n])n++; wr(y-1,1);wr(y,1);for(int i=0;i<n;i++)wr(y+1+i,0); H=y+1+n; ST='E'; y0=y; nT=n; break; } }
      if(stop) break;
      rng(); memset(occ2+A-2,0,(B-A+5)*sizeof(int));
      for(int q=A;q<=B;q++){ int w=isw(tp,q); if(!w) continue;
        if(isw(S,q)){ occ2[q]=occ[q]; continue; }
        if(isw(S,q+1) && q+1>y0 && q+7<=ys){ occ2[q]=occ[q+1]; dshift++; continue; }
        int c=C_UNL;
        if(q==y0-2){ c=C_Dm2; if(w==2){ w2m2++; if(ys==y0) w2m2e++; } }
        else if(q==y0-5 && w==1){ c = nT==0? C_Dm5s : (nT&1? C_R1O: C_R1E); }
        if(c==C_UNL && unl_print<20){ unl_print++; printf("UNLISTED D q-y0=%d nT=%d w=%d ys-y0=%d tape %d\n",q-y0,nT,w,ys-y0,tn); }
        ccount[c]++; if(phase>1) ccl[c]++; occ2[q]=++nid; idcls[nid]=c; if(nid>1900000) nid=0;
      }
      memcpy(occ+A-2,occ2+A-2,(B-A+5)*sizeof(int));
    }
    if(W==0) printf("ORBIT stopped ev=%ld phase=%d hi-lo=%d\n",ev,phase,hi-lo); }
  }
  printf("FH1: CH1 after phase 1 = %ld, violations of (m=0, c(bb-1)=0, c(bb-2)=1, x>s) = %ld; flips after phase 1 = %ld\n",ch1n,fh1bad,flipl);
  printf("FH2 violations = %ld\n",fh2bad); printf("FH5: CH0 on a k2 pair = %ld, of which the END was not (a=0, c(xp-2)=1): %ld; neither that nor an END-A at xp-4 since: %ld\n",k2ch0,fh5bad,fh5bad2);
  printf("CH0 after phase 1 = %ld by pair origin: old=%ld blank=%ld ENDA=%ld ENDB=%ld ENDC=%ld ENDD=%ld none/other=%ld,%ld\n",ch0n,ch0o[0],ch0o[1],ch0o[2],ch0o[3],ch0o[4],ch0o[5],ch0o[8],ch0o[9]);
  printf("CH1 by pair origin: old=%ld blank=%ld ENDA=%ld ENDB=%ld ENDC=%ld ENDD=%ld other=%ld,%ld\n",ch1o[0],ch1o[1],ch1o[2],ch1o[3],ch1o[4],ch1o[5],ch1o[8],ch1o[9]);
  printf("R2 by pair origin: old=%ld blank=%ld ENDA=%ld ENDB=%ld ENDC=%ld ENDD=%ld\n",r2o[0],r2o[1],r2o[2],r2o[3],r2o[4],r2o[5]);
  for(int c=0;c<NC;c++) printf("later-phase class %-16s created=%ld\n",CN[c],ccl[c]);
  printf("w2_at_y0-2=%ld (empty phase %ld)\n",w2m2,w2m2e); printf("tapes=%ld XH=%ld XF=%ld CH1flip(c(b-1)=c(b-2)=0)=%ld flip_next_to_occ=%ld dshift=%ld\n",ntapes,nxh,nxf,flipcnt,nflipx,dshift);
  for(int c=0;c<NC;c++) printf("class %-16s created=%ld rootsXH=%ld\n",CN[c],ccount[c],xroot[c]);
  return 0; }
