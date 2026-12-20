/* agCV_thm.c (agent CV, 2026-12-20): hypotheses of Theorem V (AGCV §3) on the F09 table.
 *   H1 (no PB): A never reads 0 at e with cells e+1..e+4 = 1 1 1 0.
 *   H2: every KK00 step (C reads 0 at p, (p-3,p-2,p-1) = (1,0,0)) has cells p+1..p+3 = 0 1 0 and cells p-8..p-4 != 1 0 0 0 0.
 *   H3: no B reads 0 at q with left 1 0^5 1^k, k even >= 4 (cells q-k-6 .. q-1).
 *   S : every KK0 step (C reads 0 at p, (p-2,p-1) = (1,0)) has cells p+1..p+4 = 1 0 1 0.
 *   K : C never reads 1 at p with (p-2,p-1) = (1,0).
 * run  : blank tape (env START_STATE), N steps: counts of KK0, KK00, and violations of H1, H2, H3, S, K (first steps).
 * enum : AGCT's C-configuration family (agCT_enum.c: blank | L | C on 0 | [Z] | (1 b)* 1 1 | blank), restricted to starts where
 *        N2 and N3 hold (L has no "1 0 1" and no "1 0 0 1") and L does not end in "1 0", "1 0 0" or "1 0 0 0 0" (KK0, KK00, H3 at step 0); runs to the first violation of S or K (LIMIT steps) and checks
 *        that an H violation came first.  Prints counts; "BAD" lines would be counterexamples to Theorem V.
 * usage: agCV_thm run N | agCV_thm enum NL NW LIMIT WP(0: W in E, 1: any W) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*SPEC="1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB---";
static int Wt[6][2],Mv[6][2],Nx[6][2],H[6][2];
/* returns bitmask: 1 H1, 2 H2, 4 H3, 8 S, 16 K ; also *kk = 1 KK0, 2 KK00 */
static int check(unsigned char*tp,long p,int st,int*kk){ int b=tp[p], m=0; *kk=0;
 if(st==0&&b==0&&tp[p+1]==1&&tp[p+2]==1&&tp[p+3]==1&&tp[p+4]==0) m|=1;
 if(st==2&&b==0&&tp[p-1]==0&&tp[p-2]==0&&tp[p-3]==1){ *kk=2; if(!(tp[p+1]==0&&tp[p+2]==1&&tp[p+3]==0)) m|=2;
   if(tp[p-4]==0&&tp[p-5]==0&&tp[p-6]==0&&tp[p-7]==0&&tp[p-8]==1) m|=2; }
 if(st==1&&b==0){ long x=p-1; long k=0; while(tp[x]==1){k++;x--;} if(k>=4&&k%2==0){ int z=0; while(tp[x]==0&&z<6){z++;x--;} if(z==5&&tp[x]==1) m|=4; } }
 if(st==2&&tp[p-2]==1&&tp[p-1]==0){ if(b==0){ *kk=1; if(!(tp[p+1]==1&&tp[p+2]==0&&tp[p+3]==1&&tp[p+4]==0)) m|=8; } else m|=16; }
 return m; }
static int w_ok(int len,unsigned w,int WP){ if(WP) return 1; int i=0; while(i<len){ if((w>>i)&1){int j=i;while(j<len&&((w>>j)&1))j++; if((j-i)&1) return 0; i=j;} else i++; } return 1; }
int main(int c,char**v){
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=SPEC+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}Wt[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 if(!strcmp(v[1],"run")){ long long N=atoll(v[2]); long S=1L<<28; unsigned char*tp=calloc(2*S,1); long p=S; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
  long long cnt[5]={0},first[5]={0},nk0=0,nk00=0; long long i;
  for(i=0;i<N;i++){ int kk; int m=check(tp,p,st,&kk); if(kk==1)nk0++; if(kk==2)nk00++;
   for(int j=0;j<5;j++) if(m>>j&1){ if(!cnt[j]) first[j]=i; cnt[j]++; }
   int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);break;} tp[p]=Wt[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
  printf("steps %lld KK0 %lld KK00 %lld | violations H1 %lld H2 %lld H3 %lld S %lld K %lld\n",i,nk0,nk00,cnt[0],cnt[1],cnt[2],cnt[3],cnt[4]); return 0; }
 int NL=atoi(v[2]),NW=atoi(v[3]); long LIMIT=atol(v[4]); int WP=atoi(v[5]);
 long S=1L<<20; unsigned char*tp=malloc(2*S); long long tested=0,ok=0,hfirst[8]={0},bad=0,sfail=0;
 for(int tot=0;tot<=NL+NW;tot++) for(int ll=0;ll<=NL&&ll<=tot;ll++){ int wl=tot-ll; if(wl>NW) continue;
  for(unsigned lv=0;lv<(1u<<ll);lv++){ if(ll>0&&!(lv&1)) continue; int good=1;
    for(int i=0;i+2<ll;i++) if(((lv>>i)&1)&&!((lv>>(i+1))&1)&&((lv>>(i+2))&1)) good=0;
    for(int i=0;i+3<ll;i++) if(((lv>>i)&1)&&!((lv>>(i+1))&1)&&!((lv>>(i+2))&1)&&((lv>>(i+3))&1)) good=0;
    if(ll>=2&&((lv>>(ll-2))&1)&&!((lv>>(ll-1))&1)) good=0; /* L ends in 1 0: KK0 at step 0 */
    if(ll>=3&&((lv>>(ll-3))&1)&&!((lv>>(ll-2))&1)&&!((lv>>(ll-1))&1)) good=0; /* L ends in 1 0 0: KK00 at step 0 */
    if(ll>=5&&((lv>>(ll-5))&1)&&!((lv>>(ll-4))&15)) good=0; /* L ends in 1 0000: C on a 0-run of length 5 at step 0 (H3 before time 0) */
    if(!good) continue;
   for(unsigned wv=0;wv<(1u<<wl);wv++){ if(!w_ok(wl,wv,WP)) continue;
    for(int z=0;z<2;z++){
     memset(tp,0,2*S); long base=S-ll; for(int i=0;i<ll;i++) tp[base+i]=(lv>>i)&1; long p=S; long x=p+1+z;
     for(int i=0;i<wl;i++){tp[x++]=1; tp[x++]=(wv>>i)&1;} tp[x++]=1; tp[x++]=1;
     int st=2; tested++; int hm=0; long t; int res=0;
     for(t=0;t<LIMIT;t++){ int kk; int m=check(tp,p,st,&kk); if(m&24){ res=1; break; } hm|=m&7;
       int b=tp[p]; if(H[st][b]){res=2;break;} tp[p]=Wt[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){res=3;break;} }
     if(res==1){ sfail++; if(hm) hfirst[hm]++; else { bad++; if(bad<=10){ printf("BAD t=%ld L=",t); for(int i=0;i<ll;i++)putchar('0'+((lv>>i)&1)); printf(" Z=%d W=",z); for(int i=0;i<wl;i++)putchar(((wv>>i)&1)?'1':'.'); printf("\n"); } } }
     else if(res==2){ bad++; printf("HALT without S violation?!\n"); } else ok++;
 }}}}
 printf("tested %lld no-violation %lld S/K-violations %lld: preceded by H1 %lld H2 %lld H3 %lld mixed %lld; BAD %lld\n",tested,ok,sfail,hfirst[1],hfirst[2],hfirst[4],sfail-hfirst[1]-hfirst[2]-hfirst[4]-bad,bad); return 0; }
