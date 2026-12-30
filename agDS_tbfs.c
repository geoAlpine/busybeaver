/* agDS_tbfs.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * Closure of the right-end window under isolated visits.
 * A window is the content of cells [hi-W, hi] (hi = rightmost visited cell; blank beyond).
 * A visit: the head enters cell w = hi-W by a right move, in one of the states ENTRY (default "ABCE"),
 * and runs in isolation (cells < w are never read: the visit ends when the head leaves w to the left).
 * Next window = cells [hi'-W, hi'] at the end of the visit.
 * BFS from the init window(s) given on the command line; prints every edge
 *   content state -> content' exitstate steps growth hprimeviol
 * and a summary.  A visit that halts, exceeds CAP steps, or leaves the array is reported as BAD.
 * Usage: agDS_tbfs W ENTRY CAP INIT1 [INIT2 ...]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define MAXN 4096
#define LEN 256
static char seen[MAXN][LEN]; static int ns;
static int find(const char*s){ for(int i=0;i<ns;i++) if(!strcmp(seen[i],s)) return i; return -1; }
int main(int argc,char**argv){
  int W=atoi(argv[1]); const char*EN=argv[2]; long CAP=atol(argv[3]);
  for(int i=4;i<argc;i++) if(find(argv[i])<0) strcpy(seen[ns++],argv[i]);
  int bad=0, edges=0, hviol=0;
  for(int q=0;q<ns;q++){
    for(const char*e=EN;*e;e++){
      int st=strchr("ABCDEF",*e)-"ABCDEF";
      unsigned char tp[LEN*4]; memset(tp,0,sizeof tp);
      int n=strlen(seen[q]); for(int i=0;i<n;i++) tp[i]=seen[q][i]-'0';
      int h=0, hi=n-1; long t=0; int hv=0; int ok=1;
      for(;;){
        int r=tp[h];
        if(st==5&&r==0){ ok=0; printf("BAD halt %s %c\n",seen[q],*e); break; }
        if(st==4&&r==0&&tp[h+1]&&tp[h+2]&&!tp[h+3]&&tp[h+4]&&!tp[h+6]) hv++;
        int mv=M[st][r]; tp[h]=Wr[st][r]; st=N[st][r]; h+=mv; t++;
        if(h<0) break;
        if(h>hi) hi=h;
        if(hi>=LEN*4-8||t>CAP){ ok=0; printf("BAD cap %s %c\n",seen[q],*e); break; }
      }
      if(!ok){ bad++; continue; }
      char nx[LEN]; if(W+1>=LEN){printf("W too big\n");return 1;}
      for(int i=0;i<=W;i++) nx[i]='0'+tp[hi-W+i]; nx[W+1]=0;
      printf("%s %c -> %s %c %ld %d %d\n",seen[q],*e,nx,"ABCDEF"[st],t,hi-(n-1),hv);
      edges++; hviol+=hv;
      if(find(nx)<0){ if(ns>=MAXN){printf("too many\n");return 1;} strcpy(seen[ns++],nx); }
    }
  }
  printf("SUMMARY W=%d entries=%s windows=%d edges=%d bad=%d hprime_viol=%d\n",W,EN,ns,edges,bad,hviol);
  return 0;
}
