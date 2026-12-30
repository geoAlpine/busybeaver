/* emit.c (agent DZ): one region edge as a rule_check DIRECT rule with window sides.
   Usage: emit NAME STATE HEADPOS CONTENT   (HEADPOS: index of the head cell in CONTENT; STATE in ABCDEF)
   Runs F06 on CONTENT until the head would leave it; the rule stops one step before that exit step.
   Prints the rule to stdout and, on stderr, the exit (direction, state after exit), the final content, and every E0 (index, cells to the right inside the window). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(int argc,char**argv){
  char*name=argv[1]; int st=strchr("ABCDEF",argv[2][0])-"ABCDEF"; int h=atoi(argv[3]); char c[512]; strcpy(c,argv[4]); int n=strlen(c);
  char p0[512]; strcpy(p0,c); int h0=h, s0=st; long t=0;
  for(;;){ int r=c[h]-'0'; if(st==5&&r==0){ fprintf(stderr,"HALT\n"); return 1; }
    if(st==4&&r==0){ fprintf(stderr,"  E0 at %d right:",h); for(int i=1;i<=6;i++) fputc(h+i<n?c[h+i]:'?',stderr); fputc('\n',stderr); }
    if((st==2&&r==0)||(st==5&&r==1)) fprintf(stderr,"  CHAIN step %c%d at %d\n","ABCDEF"[st],r,h);
    int nh=h+Mv[st][r]; if(nh<0||nh>=n){ fprintf(stderr,"%s: exit %s by %c%d -> state %c ; content %s ; steps %ld\n",name,nh<0?"LEFT":"RIGHT","ABCDEF"[st],r,"ABCDEF"[Nx[st][r]],c,t+1);
      /* print rule: P and Q, STEP t */
      printf("RULE %s DIRECT\nP %c",name,"ABCDEF"[s0]); for(int i=0;i<h0;i++) printf(" %c",p0[i]); printf(" |"); for(int i=h0;i<n;i++) printf(" %c",p0[i]); printf("\n");
      printf("Q %c","ABCDEF"[st]); for(int i=0;i<h;i++) printf(" %c",c[i]); printf(" |"); for(int i=h;i<n;i++) printf(" %c",c[i]); printf("\n");
      if(t>0) printf("STEP %ld\n",t); printf("END\n");
      /* final content after the exit step */
      c[h]='0'+Wr[st][r]; fprintf(stderr,"%s: after exit content %s\n",name,c); return 0; }
    c[h]='0'+Wr[st][r]; h=nh; st=Nx[st][r]; t++; if(t>100000000){ fprintf(stderr,"LONG\n"); return 1; } }
}
