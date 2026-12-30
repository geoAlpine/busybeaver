/* agDX_lev.c: copy of agDV_lev.c (agent DV) with one change by agent DX: env Z0UNK=1 makes c(z0) unknown in the H-prime check. */
/* agDV_lev.c -- agent DV, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * A tower level of F06 as a finite automaton with both neighbours as black boxes (generalises agDS_r0.c).
 * Region [u, z0-1] of width n, initial content CONTENT (a 0/1 string).  Contract at both borders:
 *   left entry : the head steps right from u-1 onto u in state E               (an arriving pass)
 *   return     : the head steps left from z0 onto z0-1 in state D with c(z0)=0  (the level below gave back)
 *   c(z0) = 0 at the start and after every return (z0 is never written while the head is left of z0).
 * From an entry the head runs inside the region until it leaves it:
 *   exit left  : must be "state D at u-1 with c(u)=0"  (= a return for the level above) -- else BAD
 *   exit right : must be "state E onto z0" (= a left entry for the level below; it reads c(z0)=0) -- else BAD
 * BFS over nodes (content, side): side L = head left of u (only left entries), side R = head right of z0-1 (only returns).
 * Every E0 inside the region is checked for the H' pattern c(e+1..e+6) = 1 1 0 1 ? 0 (cells > z0 unknown, c(z0)=0).
 * EMIT: one rule_check DIRECT rule per edge to stderr (from the entry configuration to one step before the exit step;
 * both sides are windows, the R side includes cell z0 = 0).  Rule names <PREFIX>_<i>.
 * Usage: agDV_lev CONTENT [PREFIX]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define MX 20000
#define W 80
char seen[MX][W]; int ns;
int add(const char*s){ for(int i=0;i<ns;i++) if(!strcmp(seen[i],s)) return i; if(ns>=MX){fprintf(stdout,"TOO MANY\n");exit(1);} strcpy(seen[ns],s); return ns++; }
int main(int argc,char**argv){
  char c0b[W]; strcpy(c0b,argv[1]); const char*pre=argc>2?argv[2]:NULL; int blank=0; if(c0b[strlen(c0b)-1]=='$'){blank=1;c0b[strlen(c0b)-1]=0;} const char*c0=c0b; int n=strlen(c0);
  char s0[W]; sprintf(s0,"%sL",c0); add(s0);
  long chains=0,bad=0,viol=0,und=0,edges=0,e0s=0,calls=0,lex=0; int rn=0;
  for(int q=0;q<ns;q++){
    int tp[W+2]; memset(tp,0,sizeof tp); if(blank) n=strlen(seen[q])-1; for(int i=0;i<n;i++) tp[i]=seen[q][i]-'0'; tp[n]=0;
    char side=seen[q][n];
    int h = side=='L'?0:n-1; int st = side=='L'?4:3;     /* E at u, or D at z0-1 */
    int h0=h, st0=st, tp0[W+2]; memcpy(tp0,tp,sizeof tp);
    int ph=h,pst=st,ptp[W+2]; long t=0;
    for(;;){
      int r=tp[h];
      if((st==2&&r==0)||st==5) chains++;   /* chain steps C0, F1 (and F0) */
      if(st==5&&r==0){ printf("HALT in node %d\n",q); bad++; break; }
      if(st==4&&r==0){ e0s++; char rs[7]; int known=1;
        for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n || (y==n && !getenv("Z0UNK"))) ch='0'+tp[y]; else {ch='?'; known=0;} rs[i-1]=ch; } rs[6]=0;
        int is = known&&rs[0]=='1'&&rs[1]=='1'&&rs[2]=='0'&&rs[3]=='1'&&rs[5]=='0';
        int could = rs[0]!='0'&&rs[1]!='0'&&rs[2]!='1'&&rs[3]!='0'&&rs[5]!='1';
        if(is){viol++; printf("VIOL node %d E0@%d [%s]\n",q,h,rs);} else if(could){und++; printf("UNDET node %d E0@%d [%s]\n",q,h,rs);} }
      ph=h; pst=st; memcpy(ptp,tp,sizeof tp);
      tp[h]=Wr[st][r]; h+=M[st][r]; st=N[st][r]; t++;
      if(blank&&h>=n){ n=h+1; if(n>=W-2){printf("TOO WIDE\n");exit(1);} }
      if(h<0||h>=n){
        char nc[W]; for(int i=0;i<n;i++) nc[i]='0'+tp[i];
        if(h<0){ if(!(st==3&&tp[0]==0)){ printf("BAD exitL node %d state %c c(u)=%d\n",q,"ABCDEF"[st],tp[0]); bad++; } nc[n]='L'; lex++; }
        else   { if(st!=4){ printf("BAD exitR node %d state %c\n",q,"ABCDEF"[st]); bad++; } nc[n]='R'; calls++; }
        nc[n+1]=0; int to=add(nc); edges++;
        printf("edge %d %c -> %d exit%c %ld steps\n",q,side,to,h<0?'L':'R',t);
        if(pre){ rn++;
          fprintf(stderr,"# %s_%d: node %d (%c entry) -> node %d, exit %s; the exit step is not part of the rule\n",pre,rn,q,side=='L'?'L':'R',to,h<0?"left (D at u-1, c(u)=0)":"right (E onto z0)");
          fprintf(stderr,"RULE %s_%d DIRECT\nP %c",pre,rn,"ABCDEF"[st0]);
          for(int i=0;i<h0;i++) fprintf(stderr," %d",tp0[i]); fprintf(stderr," |"); for(int i=h0;i<=n;i++) fprintf(stderr," %d",tp0[i]);
          fprintf(stderr,"\nQ %c","ABCDEF"[pst]);
          for(int i=0;i<ph;i++) fprintf(stderr," %d",ptp[i]); fprintf(stderr," |"); for(int i=ph;i<=n;i++) fprintf(stderr," %d",ptp[i]);
          fprintf(stderr,"\n"); if(t>1) fprintf(stderr,"STEP %ld\n",t-1); fprintf(stderr,"END\n"); }
        break; }
      if(t>10000000){ printf("LOOP node %d\n",q); bad++; break; }
    }
  }
  for(int i=0;i<ns;i++) printf("node %d %s\n",i,seen[i]);
  printf("SUMMARY content=%s n=%d nodes=%d edges=%ld calls=%ld leftexits=%ld chainsteps=%ld E0=%ld hviol=%ld undet=%ld bad=%ld\n",c0,n,ns,edges,calls,lex,chains,e0s,viol,und,bad);
  return 0;
}
