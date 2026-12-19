/* tcounter_rules.c (2026-12-18, bear): per-block rewrite rules of M1's window increment.
 * stdin: window words (as tcounter_inc.c).  For each increment, cut the tape at the ORIGINAL separator cells
 * z_0..z_n, and for every pass (maximal run of the head in one direction, ended by a turn of > 20 cells) and
 * every block j the head crosses completely in that pass, print one rule line:
 *   R <dir> <state,cell at entry separator> <block cells before the pass> -> <block cells after> <state,cell at exit separator>
 * where entry/exit are the separator cells z_j (right side) / z_{j-1} (left side) for a left pass, and the
 * reverse for a right pass; "block cells" include the exit separator cell.   ./tcounter_rules < words */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB1RF_0RC1RD_1LC1LA_0LE1RE_1RA0RB_---0LC";
int W[6][2],D[6][2],S[6][2],H[6][2];
static unsigned char t[40000], snap[40000], bef[400][40], aft[400][40];
int main(void){
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=SPEC+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  char line[4096];
  while(fgets(line,sizeof line,stdin)){
    line[strcspn(line,"\r\n")]=0; if(!*line) continue;
    memset(t,0,sizeof t); long q=1000; memset(t+q,1,2000); q+=2000; long ws=q; q+=2;
    long zp[400]; int nz=0;
    long zall[400]; int na=0; zall[na++]=ws+1;
    for(char*ch=line;*ch;ch++){int d=*ch-'0'; memset(t+q,1,d); q+=d; zall[na++]=q; q+=1;} zall[na++]=q; q+=1;
    /* keep separators at pair boundaries, counted from the right end: the last (closing) one, then skip the
       '2' and b digits' separators... STRIDE from env (default 2), OFFSET from env */
    { int stride = getenv("STRIDE")?atoi(getenv("STRIDE")):2, off = getenv("OFF")?atoi(getenv("OFF")):0;
      int keep[400]={0}; for(int j=na-1-off;j>=0;j-=stride) keep[j]=1; keep[na-1]=1; keep[0]=1;
      nz=0; for(int j=0;j<na;j++) if(keep[j]) zp[nz++]=zall[j]; }
    long p=q-1,hi=q-1,minp=p; int st=1, dir=-1; long ext=p;
    /* per pass: entry record per separator */
    int estate[400], ecell[400]; char have[400]; memset(have,0,sizeof have); memcpy(snap,t,sizeof t);
    for(long i=1;i<200000;i++){
      for(int j=0;j<nz;j++) if(p==zp[j] && !have[j]){ have[j]=1; estate[j]=st; ecell[j]=t[p];
          /* at arrival at separator j: the block ahead (left of j for a left pass, right of j for a right pass)
             is taken as "before", the block just crossed as "after" */
          if(dir<0){ if(j>0) for(long u=zp[j-1];u<=zp[j];u++) bef[j][u-zp[j-1]]=t[u];
                     if(j>1) for(long u=zp[j-2];u<=zp[j-1];u++) bef[j-1][u-zp[j-2]]=t[u];
                     if(j+1<nz) for(long u=zp[j];u<=zp[j+1];u++) aft[j+1][u-zp[j]]=t[u]; }
          else     { if(j+1<nz) for(long u=zp[j];u<=zp[j+1];u++) bef[j+1][u-zp[j]]=t[u];
                     if(j+2<nz) for(long u=zp[j+1];u<=zp[j+2];u++) bef[j+2][u-zp[j+1]]=t[u];
                     if(j>0) for(long u=zp[j-1];u<=zp[j];u++) aft[j][u-zp[j-1]]=t[u]; } }
      int x=t[p]; if(H[st][x]) { printf("HALT\n"); break; }
      t[p]=W[st][x]; int nd=D[st][x]; p+=nd; st=S[st][x];
      if((dir<0&&p<ext)||(dir>0&&p>ext)) ext=p;
      int turned = (dir<0&&p>ext+20)||(dir>0&&p<ext-20);
      int done=0; if(p<minp)minp=p; if(p>hi){hi=p; if(st==1&&minp<=ws+2) done=1;}
      if(turned||done){
        /* emit rules for blocks crossed completely: consecutive separators both reached in this pass */
        for(int j=1;j<nz;j++){
          int a = dir<0 ? j : j-1, b = dir<0 ? j-1 : j;   /* entry separator a, exit separator b */
          if(!have[a]||!have[b]) continue;
          long lo=zp[j-1]+1, hi2=zp[j];   /* block cells between, plus the right separator */
          printf("R %c %c%d ", dir<0?'L':'R', 'A'+estate[a], ecell[a]);
          for(long u=zp[j-1];u<=hi2;u++) putchar('0'+bef[j][u-zp[j-1]]);
          putchar('/'); { int nb = dir<0 ? j-1 : j+1; if(nb>=1 && nb<nz) for(long u=zp[nb-1];u<=zp[nb];u++) putchar('0'+bef[nb][u-zp[nb-1]]); else putchar('#'); }
          printf(" -> ");
          for(long u=zp[j-1];u<=hi2;u++) putchar('0'+t[u]);
          printf(" %c%d\n", 'A'+estate[b], ecell[b]);
          (void)lo;
        }
        memset(have,0,sizeof have); memcpy(snap,t,sizeof t); dir=-dir; ext=p;
        if(done) break;
      }
    }
  }
}
