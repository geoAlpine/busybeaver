/* agCX_life.c (agent CX, 2026-12-20): life cycles of left 0-runs of F09-family runs.
 * Every KK_j step (C reads 0 at p, cells p-j-1..p-1 = 1 0^j, j>=1) is an event on the run whose left 1 is at x = p-j-1.
 * Route of the step (from the previous steps):
 *   a<k>  walk end with C on the run (previous step D1; k = walk length, i.e. the number of C1/D1 steps before),
 *   b<k>  walk end with D: D0, B0, C0 (k = walk length before the D0),
 *   g     F0, B0, C0 after an E-run (route gamma, j = r-2),
 *   d     D0, B0, C0 with no walk before the D0 (cannot happen: D is entered only by C1),
 *   o     other (B0 directly after A0, ...).
 * A route-g event at x starts a new life (the old one at x, if any, is closed). Events are printed as <route><j>.
 * Output: one line per distinct life (count, sequence), sorted by the caller. Lengths j > CAP are printed as ">CAP:j%4".
 * usage: START_STATE=X agCX_life SPEC N [CAP] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
#define MAXL 200
typedef struct { char s[MAXL]; int used; } Life;
static Life *lf;
/* simple hash table of sequences */
#define HT (1<<20)
static char *hk[HT]; static long long hc[HT];
static void tally(const char*s){ unsigned long h=5381; for(const char*q=s;*q;q++)h=h*33+(unsigned char)*q; h&=HT-1;
 while(hk[h]&&strcmp(hk[h],s)){h=(h+1)&(HT-1);} if(!hk[h])hk[h]=strdup(s); hc[h]++; }
int main(int c,char**v){ const char*s=v[1]; long long N=atoll(v[2]); int CAP=c>3?atoi(v[3]):12;
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 long S=1L<<26; unsigned char*tp=calloc(2*S,1); lf=calloc(2*S,sizeof(Life)); long p=S;
 int h1=-1,h2=-1,h3=-1; /* previous (state*2+sym) codes: h1 = last step */ long long walk=0, walkAtD0=0;
 for(long long i=0;i<N;i++){ int b=tp[p];
  if(st==2&&b==0&&tp[p-1]==0){ long y=p-1; int j=0; while(tp[y]==0&&j<100000){j++;y--;}
   long x=y; char ev[64]; char rt; long long kk=-1;
   if(h1==3*2+1){ rt='a'; kk=walk; } else if(h1==1*2+0&&h2==3*2+0){ rt='b'; kk=walkAtD0; } else if(h1==1*2+0&&h2==5*2+0) rt='g'; else rt='o';
   char js[32]; if(j>CAP) sprintf(js,">%d:%d",CAP,j%4); else sprintf(js,"%d",j);
   char ks[32]=""; if(kk>=0){ if(kk>CAP) sprintf(ks,"(k>%d:%lld)",CAP,kk%4); else sprintf(ks,"(k%lld)",kk); }
   sprintf(ev,"%c%s%s ",rt,js,ks);
   Life*L=&lf[x]; if(rt=='g'||!L->used){ if(L->used) tally(L->s); L->s[0]=0; L->used=1; if(rt!='g') strcpy(L->s,"? "); }
   if(strlen(L->s)+strlen(ev)<MAXL-4) strcat(L->s,ev); else if(!strstr(L->s,"...")) strcat(L->s,"...");
  }
  /* walk length bookkeeping */
  int code=st*2+b;
  if(code==2*2+1||code==3*2+1){ if(!(h1==2*2+1||h1==3*2+1)) walk=0; walk++; } 
  if(code==3*2+0){ walkAtD0=walk; }
  if(!(code==2*2+1||code==3*2+1)&&!(h1==2*2+1||h1==3*2+1)) walk=0;
  if(H[st][b]){printf("HALT %lld\n",i);break;}
  tp[p]=W[st][b]; p+=Mv[st][b]; st=Nx[st][b]; h3=h2; h2=h1; h1=code;
  if(p<16||p>2*S-16){printf("OUT\n");break;} }
 for(long x=0;x<2*S;x++) if(lf[x].used) tally(lf[x].s);
 for(long h=0;h<HT;h++) if(hk[h]) printf("%lld\t%s\n",hc[h],hk[h]);
 return 0; }
