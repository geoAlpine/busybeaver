/* agBJ_real.c -- agent BJ. Machine #1 on the real tape (blank start, one HOME, or random HOMEs as agBH_gchk).
 * Watches the (H_E0) points: E0 at cell c+5 moving right with T[c-1..c] = 11 and T[c+1..c+4] = 0000 (P7) or 0100 (P9).
 * For each, classifies the right tape R = T[c+6..] at the start:
 *   F1 : R = (110)^m 10 ... with m even;    F2 : R = (110)^m 111 ... with m odd;    other.
 * and records the return state at c+5.  Also counts all E1 points (E1 at c+5, window 0010) and their returns.
 * Prints the first NPR F1/F2 events with R (up to 80 cells).
 * Env: T (steps per start), HOMESPEC="a:k1,..:r", RAND=N (random HOMEs; I''' unless OUT=1, then k1 = 0 or several odd
 *      allowed), SEED, KMAX, NOODD, NPR. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT]; static long hi, lo;
static long long ev[2][3][6], e1ret[6], nP, halts; static int nprint, NPR; static char curname[512];
typedef struct { char key[200]; long long n; } KV; static KV *kv; static int nkv; static int SIGT;
static void bump(const char*k){ unsigned hsh=5381; for(const char*z=k;*z;z++) hsh=hsh*33+*z; int i=hsh%(1<<20);
  while(kv[i].n && strcmp(kv[i].key,k)) i=(i+1)%(1<<20); if(!kv[i].n){ strncpy(kv[i].key,k,199); nkv++; } kv[i].n++; }
/* token signature of the tape from p: greedy AGAD tokens, C(-1)/C0/Ce/Co, H0/He/Ho, E1(..)/E0(..) at the blank end;
   consecutive equal symbols collapse to X+ ; at most SIGT symbols, then "..". */
static void sigw(long p, char *out){ out[0]=0; char last[8]=""; int ns=0, rep=0;
  for(;;){ long x=0, q=p; while(tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
    char sym[8]; int end=0; long u;
    int bl=1; for(u=q;u<=hi+2;u++) if(tp[u]){ bl=0; break; }
    if(bl){ sprintf(sym, x==0?"E0(0)":(x%2?"E0o":"E0e")); end=1; }
    else if(tp[q]==0&&tp[q+1]==1){ int b2=1; for(u=q+2;u<=hi+2;u++) if(tp[u]){ b2=0; break; } if(b2){ sprintf(sym, x==0?"E1(0)":(x%2?"E1o":"E1e")); end=1; } }
    if(!end){ if(tp[q]==1){ long y=x-1; sprintf(sym, y==-1?"C-1":y==0?"C0":(y%2?"Co":"Ce")); p=q+1; } else { sprintf(sym, x==0?"H0":(x%2?"Ho":"He")); p=q+1; } }
    if(!strcmp(sym,last)){ if(!rep){ strcat(out,"+"); rep=1; } }
    else { if(ns>=SIGT){ strcat(out," .."); return; } if(ns) strcat(out," "); strcat(out,sym); strcpy(last,sym); rep=0; ns++; }
    if(end) return; } }
static int cls(long p, int *m){ int k=0; while(tp[p]==1&&tp[p+1]==1&&tp[p+2]==0){ k++; p+=3; } *m=k;
  if(tp[p]==1&&tp[p+1]==0&&k%2==0) return 0; if(tp[p]==1&&tp[p+1]==1&&tp[p+2]==1&&k%2==1) return 1; return 2; }
static void run(long long T, long h, int q){
  long oc=-1; int okind=0, ocls=0, oe1=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ halts++; printf("HALT t=%lld %s\n",t,curname); return; }
    int mv=M[q][r];
    if(SIGT && q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1&&tp[h+2]==1&&tp[h+3]==0){ char sg[200]; sigw(h+4,sg); bump(sg); }
    if(mv>0 && tp[h-6]&&tp[h-5]){ long c=h-5;
      if(q==4&&r==0&&!tp[c+1]&&!tp[c+3]&&!tp[c+4]){ int m; okind=tp[c+2]?1:0; ocls=cls(c+6,&m); oc=c; oe1=0; nP++;
        if((ocls<2||getenv("ALLP")) && nprint<NPR){ nprint++; printf("[%s t=%lld] %s F%d m=%d R=",curname,t,okind?"P9":"P7",ocls+1,m); for(long u=c+6;u<c+86&&u<=hi+1;u++) putchar('0'+tp[u]); puts(""); } }
      else if(q==4&&r==1&&!tp[c+1]&&!tp[c+2]&&tp[c+3]&&!tp[c+4]){ oc=c; oe1=1; } }
    tp[h]=W[q][r]; h+=mv; q=Nx[q][r]; if(h>hi) hi=h; if(h<lo) lo=h;
    if(mv<0 && oc>=0 && h==oc+5){ if(oe1) e1ret[q]++; else ev[okind][ocls][q]++; oc=-1; }
    if(h<64||h>NT-64) return; } }
static long put(long p, const char *s){ for(;*s;s++) tp[p++]=*s-'0'; return p; }
static void home(int a, int *k, int m, int r, long *ph){ long p=NT/4; lo=p; p=put(p,"1"); for(int i=0;i<a;i++) p=put(p,"001"); p=put(p,"01");
  for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++) p=put(p,"001"); p=put(p,"0001"); } for(int i=0;i<r;i++) p=put(p,"0001"); p=put(p,"0");
  hi=p; *ph=p; }
static unsigned long long rs=88172645463325252ULL; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); NPR=getenv("NPR")?atoi(getenv("NPR")):20; SIGT=getenv("SIGT")?atoi(getenv("SIGT")):0; kv=calloc(1<<20,sizeof(KV));
  if(getenv("SEED")) rs=strtoull(getenv("SEED"),0,10)*2654435761ULL+1;
  if(getenv("RAND")){ int N=atoi(getenv("RAND")); int KMAX=getenv("KMAX")?atoi(getenv("KMAX")):20; int out=getenv("OUT")!=NULL;
    for(int it=0;it<N;it++){ memset(tp+NT/4-4096, 0, NT/2); int m=1+rnd()%10, k[16]; for(int i=0;i<m;i++) k[i]=2*(rnd()%(KMAX/2+1));
      int a=rnd()%25;
      if(!out){ if(k[0]==0) k[0]=2; int oddpos=-1; if(!getenv("NOODD") && rnd()%2){ oddpos=rnd()%m; k[oddpos]+=1; } if(k[0]%2 && a<2) a=2+rnd()%10; }
      else { for(int i=0;i<m;i++) if(rnd()%3==0) k[i]+=1; if(rnd()%3==0) k[0]=0; }
      int r=rnd()%15; long h; home(a,k,m,r,&h); int o=sprintf(curname,"HOME(%d,[",a); for(int i=0;i<m;i++) o+=sprintf(curname+o,i?",%d":"%d",k[i]); sprintf(curname+o,"],%d)",r);
      memset(tp,0,0); run(T,h,3); memset(tp+lo-8,0,(size_t)(hi-lo+16)); } }
  else if(getenv("HOMESPEC")){ int a,r,k[64],m=0; char buf[512]; strcpy(buf,getenv("HOMESPEC")); strcpy(curname,buf); char*s1=strchr(buf,':'); *s1=0; a=atoi(buf); char*s2=strchr(s1+1,':'); *s2=0; r=atoi(s2+1);
    for(char*tk=strtok(s1+1,",");tk;tk=strtok(0,",")) k[m++]=atoi(tk); long h; home(a,k,m,r,&h); run(T,h,3); }
  else { strcpy(curname,"blank"); long h=NT/2; lo=hi=h; run(T,h,0); }
  printf("halts %lld  P7/P9 starts %lld\n",halts,nP);
  const char*cn[3]={"F1","F2","other"};
  for(int kd=0;kd<2;kd++) for(int c=0;c<3;c++){ long long s=0; for(int y=0;y<6;y++) s+=ev[kd][c][y]; if(!s) continue;
    printf("%s %-5s:",kd?"P9":"P7",cn[c]); for(int y=0;y<6;y++) if(ev[kd][c][y]) printf(" %c=%lld","ABCDEF"[y],ev[kd][c][y]); printf("\n"); }
  if(SIGT) for(int i=0;i<(1<<20);i++) if(kv[i].n) printf("SIG %lld %s\n",kv[i].n,kv[i].key);
  printf("E1 point returns:"); for(int y=0;y<6;y++) if(e1ret[y]) printf(" %c=%lld","ABCDEF"[y],e1ret[y]); printf("\n");
  return 0; }
