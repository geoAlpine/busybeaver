/* agAZ_life.c: machine #1 from the blank tape.  Follows every pair 11 created in Lt by an A0 on a 1 (the A0 at cell c,
 * T[c-1] = 1; after the A0 the pair is cells c-1, c).  While the head is at h > c (the pair is in Lt) it records the
 * events with d = h - c <= D (state, read, d); an excursion with d > D is written as '^'.  The life ends when the head
 * comes to h <= c (pair popped).  Prints the distinct (right window at creation, event string) with counts.
 * Only the innermost pair is followed (a pair made while another is followed is followed in its place, the outer is
 * dropped).  env T, D, R (right window length). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<25)
static unsigned char tp[N];
#define MAXS 4096
typedef struct { char *k; long long n; } E; static E *tab; static size_t tc=1<<20, tn;
static void bump(const char *k){ unsigned long h=5381; for(const char*p=k;*p;p++) h=h*33+*p; size_t i=h&(tc-1);
  while(tab[i].k){ if(!strcmp(tab[i].k,k)){tab[i].n++;return;} i=(i+1)&(tc-1);} tab[i].k=strdup(k); tab[i].n=1; tn++; }
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000"); int D=atoi(getenv("D")?getenv("D"):"4"), R=atoi(getenv("R")?getenv("R"):"10");
  tab=calloc(tc,sizeof(E));
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2; int st=0, prevmv=0; long long lifes=0, trunc=0; int maxdepth=0;
  static long pc[1024]; static char pb[1024][MAXS]; static int pl[1024], pu[1024]; int np=0;
  for(long long t=0;t<T;t++){
    int r=tp[h];
    while(np>0 && h<=pc[np-1]){ np--; pb[np][pl[np]]=0; bump(pb[np]); lifes++; }
    for(int k=0;k<np;k++){ long d=h-pc[k]; char*buf=pb[k];
      if(d<=D){ if(pl[k]<MAXS-8) pl[k]+=sprintf(buf+pl[k],"%c%d%ld ",'A'+st,r,d); else trunc++; pu[k]=0; }
      else if(!pu[k]){ if(pl[k]<MAXS-8){buf[pl[k]++]='^';buf[pl[k]++]=' ';} pu[k]=1; } }
    if(st==0 && r==0 && prevmv<0 && tp[h-1]){
      if(np==1024){printf("too deep\n");return 1;}
      pc[np]=h; pu[np]=0; int bl=sprintf(pb[np],"[");
      for(int i=1;i<=R;i++) pb[np][bl++]='0'+tp[h+i]; bl+=sprintf(pb[np]+bl,"] "); pl[np]=bl; np++; if(np>maxdepth)maxdepth=np;
    }
    if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r]; prevmv=M[st][r]; h+=M[st][r]; st=X[st][r];
    if(h<8||h>N-8){printf("OOB %lld\n",t);return 1;}
  }
  printf("maxdepth %d open %d\n",maxdepth,np);
  printf("lifes %lld distinct %zu trunc %lld\n",lifes,tn,trunc);
  for(size_t i=0;i<tc;i++) if(tab[i].k) printf("%lld %s\n",tab[i].n,tab[i].k);
  return 0;
}
