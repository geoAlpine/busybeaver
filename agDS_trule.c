/* agDS_trule.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * For each argument "X:content" (X = entry state, content = window cells [w, hi], blank beyond),
 * runs one isolated tail visit (until the head steps from w to w-1) and prints
 *   - a rule_check DIRECT rule  P X | content $   ->  Q Y | content' $   (Y = state at w just before the exit step;
 *     the proof is STEP t-1, so the exit step itself, which reads only cell w, is not part of the rule);
 *   - as comments: the exit step (state Y reads c at w, writes, moves L into state Z), the growth of hi,
 *     the next window (last W+1 cells), and every E0 inside the visit with its right side c(e+1..e+6).
 * Usage: agDS_trule W NAMEPREFIX X:content ...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define LEN 4096
int main(int argc,char**argv){
  int W=atoi(argv[1]); const char*pre=argv[2];
  for(int a=3;a<argc;a++){
    const char*arg=argv[a]; int st=strchr("ABCDEF",arg[0])-"ABCDEF"; const char*c=arg+2;
    unsigned char tp[LEN]; memset(tp,0,sizeof tp); int n=strlen(c);
    for(int i=0;i<n;i++) tp[i]=c[i]-'0';
    int h=0,hi=n-1; long t=0; int st0=st; char ev[8192]; int el=0; ev[0]=0; int nviol=0;
    int ys=-1,yr=-1;
    for(;;){
      int r=tp[h];
      if(st==5&&r==0){printf("# HALT in %s\n",arg);return 1;}
      if(st==4&&r==0){ char rs[8]; for(int i=0;i<6;i++) rs[i]='0'+tp[h+1+i]; rs[6]=0;
        int v=(tp[h+1]&&tp[h+2]&&!tp[h+3]&&tp[h+4]&&!tp[h+6]); nviol+=v;
        el+=snprintf(ev+el,sizeof ev-el,"#   E0 at w+%d (hi-%d) right side %s%s\n",h,hi-h,rs,v?"  H'-VIOLATION":""); }
      if(h==0&&M[st][r]==-1){ ys=st; yr=r; break; }
      tp[h]=Wr[st][r]; h+=M[st][r]; st=N[st][r]; t++;
      if(h>hi) hi=h;
      if(h<0||hi>=LEN-8||t>100000000){printf("# BAD %s\n",arg);return 1;}
    }
    printf("# visit %s%d: entry %c, window w..hi = %d cells\n",pre,a-2,"ABCDEF"[st0],n);
    printf("RULE %s%d DIRECT\nP %c | ",pre,a-2,"ABCDEF"[st0]);
    for(int i=0;i<n;i++) printf("%c%s",c[i],i<n-1?" ":""); printf(" $\nQ %c | ","ABCDEF"[ys]);
    for(int i=0;i<=hi;i++) printf("%d%s",tp[i],i<hi?" ":""); printf(" $\n");
    if(t>0) printf("STEP %ld\n",t); printf("END\n");
    printf("# exit step: %c reads %d at w, writes %d, moves L into %c; hi grew by %d; total visit steps %ld\n",
      "ABCDEF"[ys],yr,Wr[ys][yr],"ABCDEF"[N[ys][yr]],hi-(n-1),t+1);
    tp[0]=Wr[ys][yr];
    printf("# content after exit: "); for(int i=0;i<=hi;i++) putchar('0'+tp[i]);
    printf("\n# next window (last %d cells): ",W+1); for(int i=hi-W;i<=hi;i++) putchar('0'+tp[i]); printf("\n");
    printf("%s# H'-violations in this visit: %d\n\n",ev,nviol);
  }
  return 0;
}
