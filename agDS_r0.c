/* agDS_r0.c -- agent DS, 2026-12-31.  F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC
 * The front region R0 = [f, n0-1] (n0 = f+k'+1) as a finite automaton with BOTH neighbours as black boxes.
 * Start content (right after the front END at f with first run k'):  0 1 0 1^(k'-2)   (cell n0 = 0 is outside).
 * Events:
 *   left entry  LS : the head steps right from f-1 onto f in state S (S in LEFT, default "E")
 *   right entry RSx: the head steps left from n0 onto n0-1 in state S with c(n0) = x after that step
 *                    (all combinations a left move can produce: A1 (D0), C1 (B0/F1), D0 (A1), D1 (D1), F1 (C0))
 * From an entry the head runs inside R0 (it reads c(n0) only through x... it never reads n0: stepping onto n0 or
 * onto f-1 ends the run).  Results:  exit left (state at f-1) or exit right (state at n0, reading x).
 * BFS over (content, side) nodes (side L: the head is left of f, only left entries; side R: the head is in N, only right entries); prints every node and edge and every E0 inside R0 with its right side
 * (cells beyond n0-1: '?' unless it is n0 with known x).  c(n0) is known after a right entry (x) and stays known
 * while the head is left of n0; at the start c(n0) = 0.
 * With a 4th argument, also writes one rule_check DIRECT rule per edge to stderr (start config -> config one step
 * before the exit step; both sides are windows, so the rule holds for every context).
 * Usage: agDS_r0 KPRIME LEFT RIGHT [EMIT]   (RIGHT: list like "A1,C1,D0,D1,F1" or "D0")
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define MX 4096
char seen[MX][64]; int ns;
int add(const char*s){ for(int i=0;i<ns;i++) if(!strcmp(seen[i],s)) return i; strcpy(seen[ns],s); return ns++; }
int main(int argc,char**argv){
  int kp=atoi(argv[1]); const char*LEFT=argv[2]; const char*RIGHT=argv[3]; int emit=argc>4;
  int n=kp+1; char c0[64]; c0[0]='0'; c0[1]='1'; c0[2]='0'; for(int i=3;i<n;i++) c0[i]='1'; c0[n]='L'; c0[n+1]='0'; c0[n+2]=0;   /* node = content, side, c(n0) ('?' = unknown) */
  add(c0); int viol=0, unk=0;
  for(int q=0;q<ns;q++){
    char ent[64][4]; int ne=0;
    char side=seen[q][n];
    if(side=='L') for(const char*p=LEFT;*p;p++){ ent[ne][0]='L'; ent[ne][1]=*p; ent[ne][2]='?'; ent[ne][3]=0; ne++; }
    if(side=='R') for(const char*p=RIGHT;*p;p++){ if(*p==',') continue; ent[ne][0]='R'; ent[ne][1]=p[0]; ent[ne][2]=p[1]; ent[ne][3]=0; ne++; p++; }
    for(int e=0;e<ne;e++){
      int tp[80]; for(int i=0;i<n;i++) tp[i]=seen[q][i]-'0';
      int x = ent[e][0]=='R' ? ent[e][2]-'0' : (seen[q][n+1]=='?' ? -1 : seen[q][n+1]-'0');
      int h = ent[e][0]=='L'? 0 : n-1; int st=strchr("ABCDEF",ent[e][1])-"ABCDEF";
      long t=0; char evs[2048]; int el=0; evs[0]=0;
      int st0=st,h0=h,tp0[80]; for(int i=0;i<n;i++) tp0[i]=tp[i];
      int pst=st,ph=h,ptp[80]; for(int i=0;i<n;i++) ptp[i]=tp[i];
      printf("%s %s ->",seen[q],ent[e]);
      for(;;){
        int r=tp[h];
        if(st==5&&r==0){ printf(" HALT"); break; }
        if(st==4&&r==0){ char rs[7]; int v=1, known=1;
          for(int i=1;i<=6;i++){ int y=h+i; char ch; if(y<n) ch='0'+tp[y]; else if(y==n&&x>=0) ch='0'+x; else { ch='?'; known=0; } rs[i-1]=ch; }
          rs[6]=0;
          /* H' violation pattern 1101?0 */
          int could = (rs[0]!='0')&&(rs[1]!='0')&&(rs[2]!='1')&&(rs[3]!='0')&&(rs[5]!='1');
          int is = known && rs[0]=='1'&&rs[1]=='1'&&rs[2]=='0'&&rs[3]=='1'&&rs[5]=='0';
          if(is) viol++; else if(could) unk++;
          el+=snprintf(evs+el,sizeof evs-el," E0@%d[%s]%s",h,rs,is?"!VIOL":could?"?":"");
          (void)v; }
        pst=st; ph=h; for(int i=0;i<n;i++) ptp[i]=tp[i];
        int mv=M[st][r]; tp[h]=Wr[st][r]; st=N[st][r]; h+=mv; t++;
        if((h<0||h>=n)&&emit){ static int rn=0; rn++;
          fprintf(stderr,"# edge %s %s -> exit%c (the exit step itself is not part of the rule)\nRULE G%d_%d DIRECT\nP %c",seen[q],ent[e],h<0?'L':'R',kp,rn,"ABCDEF"[st0]);
          for(int i=0;i<h0;i++) fprintf(stderr," %d",tp0[i]); fprintf(stderr," |");
          for(int i=h0;i<n;i++) fprintf(stderr," %d",tp0[i]); if(x>=0) fprintf(stderr," %d",x);
          fprintf(stderr,"\nQ %c","ABCDEF"[pst]);
          for(int i=0;i<ph;i++) fprintf(stderr," %d",ptp[i]); fprintf(stderr," |");
          for(int i=ph;i<n;i++) fprintf(stderr," %d",ptp[i]); if(x>=0) fprintf(stderr," %d",x);
          fprintf(stderr,"\n"); if(t>1) fprintf(stderr,"STEP %ld\n",t-1); fprintf(stderr,"END\n"); }
        if(h<0){ char nc[64]; for(int i=0;i<n;i++) nc[i]='0'+tp[i]; nc[n]='L'; nc[n+1]=(x<0?'?':'0'+x); nc[n+2]=0; add(nc); printf(" exitL %c %s",("ABCDEF")[st],nc); break; }
        if(h>=n){ char nc[64]; for(int i=0;i<n;i++) nc[i]='0'+tp[i]; nc[n]='R'; nc[n+1]='?'; nc[n+2]=0; add(nc); printf(" exitR %c %s",("ABCDEF")[st],nc); break; }
        if(t>100000){ printf(" LOOP"); break; }
      }
      printf(" %ld%s\n",t,evs);
    }
  }
  printf("SUMMARY k'=%d LEFT=%s RIGHT=%s contents=%d hprime_viol=%d undetermined=%d\n",kp,LEFT,RIGHT,ns,viol,unk);
  return 0;
}
