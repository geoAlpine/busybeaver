/* agCT_enum.c (agent CT, 2026-12-20): exhaustive search for (K)-violations from C-configurations with a constrained left part.
 * Configuration: blank | L | C on 0 | [Z: one more 0] | (1 b_1)...(1 b_m) 1 1 | blank   (AGCL §1 C-configuration).
 * L ranges over all bit strings of length <= NL that start with 1 (or L empty) and satisfy the left predicate LP:
 *   LP=0 : no isolated 0 in L (no "1 0 1") and L does not end in "1 0" (so C does not stand with left (1,0))
 *   LP=1 : as 0, every 0-run strictly inside L has length = 3 mod 4 (3, 7, ...), the last 0-run of L (touching the head) = 0 mod 4
 *   LP=2 : as 1, and the first 1-run of L is exactly 11 (the left end of the real tape)
 *   LP=4 : as 2, and every other 1-run has length 1 mod 4
 *   LP=3 : no restriction
 * W = b_1..b_m ranges over all bit strings of length <= NW with every maximal 1-run of even length (Lemma E's set), WP=1 for any W.
 * env KMODE: 0 = (K): C reads 1 with left (1,0); 1 = (K3): left (0,1,0); 2 = halting pattern: left (1,0,1,0).
 * Runs each for at most LIMIT steps; reports a (K)-violation (C reads 1 at p with (p-2,p-1) = (1,0)) or a halt.
 * usage: agCT_enum NL NW LIMIT LP WP ZMODE(0: no Z, 1: Z, 2: both)   Prints the first violations (shortest L+W first) and totals. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*SPEC="1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB---";
static int Wt[6][2],Mv[6][2],Nx[6][2],H[6][2];
static int lp_ok(int len,unsigned v,int LP){ /* bit i of v = L[i], L[0] leftmost */
 if(len==0) return 1; if(!(v&1)) return 0; if(LP==3) return 1;
 for(int i=1;i+1<len;i++) if(((v>>(i-1))&1)&&!((v>>i)&1)&&((v>>(i+1))&1)) return 0;
 if(len>=2&&((v>>(len-2))&1)&&!((v>>(len-1))&1)) return 0; /* L ends in "1 0": C would stand with left (1,0) */
 if(LP==0) return 1;
 { int k=0; while(k<len&&!((v>>(len-1-k))&1)) k++; if(k%4!=0) return 0; } /* last 0-run (touching the head) = 0 mod 4 */
 int i=0; int runidx=0; while(i<len){ int b=(v>>i)&1; int j=i; while(j<len&&(((v>>j)&1)==b)) j++; int r=j-i;
   if(b==0&&j<len&&r%4!=3) return 0; if(LP>=2&&b==1&&runidx==0&&r!=2) return 0; if(LP==4&&b==1&&runidx>0&&r%4!=1) return 0; runidx++; i=j; }
 return 1; }
static int w_ok(int len,unsigned w,int WP){ if(WP) return 1; int i=0; while(i<len){ if((w>>i)&1){int j=i;while(j<len&&((w>>j)&1))j++; if((j-i)&1) return 0; i=j;} else i++; } return 1; }
int main(int c,char**v){ int NL=atoi(v[1]),NW=atoi(v[2]); long LIMIT=atol(v[3]); int LP=atoi(v[4]),WP=atoi(v[5]),ZM=atoi(v[6]); int KM=getenv("KMODE")?atoi(getenv("KMODE")):0;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=SPEC+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}Wt[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 long S=1L<<20; unsigned char*tp=malloc(2*S); long long tested=0,viol=0,halts=0,out=0; int shown=0;
 for(int tot=0;tot<=NL+NW;tot++) for(int ll=0;ll<=NL&&ll<=tot;ll++){ int wl=tot-ll; if(wl>NW) continue;
  for(unsigned lv=0;lv<(1u<<ll);lv++){ if(!lp_ok(ll,lv,LP)) continue;
   for(unsigned wv=0;wv<(1u<<wl);wv++){ if(!w_ok(wl,wv,WP)) continue;
    for(int z=0;z<2;z++){ if(ZM==0&&z) continue; if(ZM==1&&!z) continue;
     memset(tp,0,2*S); long base=S-ll; for(int i=0;i<ll;i++) tp[base+i]=(lv>>i)&1; long p=S; long x=p+1+z;
     for(int i=0;i<wl;i++){tp[x++]=1; tp[x++]=(wv>>i)&1;} tp[x++]=1; tp[x++]=1;
     int st=2; tested++; long t; int res=0;
     for(t=0;t<LIMIT;t++){ int b=tp[p]; if(st==2&&b==1&&tp[p-2]==1&&tp[p-1]==0&&(KM==0||(tp[p-3]==0&&(KM==1||tp[p-4]==1)))){res=1;break;} if(H[st][b]){res=2;break;}
       tp[p]=Wt[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){res=3;break;} }
     if(res==1)viol++; if(res==2)halts++; if(res==3)out++;
     if((res==1||res==2)&&shown<12){ shown++; printf("%s at step %ld: L=",res==1?"KVIOL":"HALT",t); for(int i=0;i<ll;i++)putchar('0'+((lv>>i)&1)); printf(" Z=%d W=",z); for(int i=0;i<wl;i++)putchar(((wv>>i)&1)?'1':'.'); printf("\n"); }
 }}}}
 printf("KMODE=%d tested %lld kviol %lld halt %lld out %lld (LP=%d WP=%d NL=%d NW=%d LIMIT=%ld)\n",KM,tested,viol,halts,out,LP,WP,NL,NW,LIMIT); return 0; }
