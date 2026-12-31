/* lcheck.c (agent EY): run F06 (MIRROR optional) T steps; DFA state of the side left of the head (incremental);
 * report the first NEX times the DFA state is DEADQ (arg), with state and side, and counts per DFA state (to file). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<16)
int tw[8][2], tdir[8][2], tto[8][2];
int main(int argc,char**argv){ const char*tm="1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
 int mirror=atoi(argv[2]); long T=atol(argv[3]); int DEADQ=atoi(argv[4]); int NEX=atoi(argv[5]); long T0=argc>6?atol(argv[6]):0;
 {const char*p=tm;int s=0;while(*p){for(int r=0;r<2;r++){if(p[0]=='-')tto[s][r]=-1;else{tw[s][r]=p[0]-'0';tdir[s][r]=p[1]=='R'?1:-1;tto[s][r]=p[2]-'A';if(mirror)tdir[s][r]=-tdir[s][r];}p+=3;}s++;if(*p=='_')p++;}}
 FILE*f=fopen(argv[1],"r");int n,q0;if(fscanf(f,"%d %d",&n,&q0)!=2)return 2;int(*d)[2]=malloc(sizeof(int[2])*n);for(int q=0;q<n;q++)if(fscanf(f,"%d %d",&d[q][0],&d[q][1])!=2)return 2;fclose(f);
 long *cnt=calloc(n*8,sizeof(long)); unsigned char*tp=calloc(TS,1);int*qs=malloc(sizeof(int)*TS);for(int i=0;i<TS;i++)qs[i]=q0;
 int h=TS/2,st=0,lo=h,hi=h; long nd=0; long firstdead=-1;
 for(long t=0;t<T;t++){ int c=tp[h],q=qs[h];
  if(t>=T0){ cnt[q*8+st]++;
   if(q==DEADQ){ if(nd<NEX){ printf("DEAD t=%ld st=%c |",t,'A'+st); int a=lo; for(int y=a;y<h;y++)putchar('0'+tp[y]); printf(" [%d]",tp[h]); for(int y=h+1;y<=hi;y++)putchar('0'+tp[y]); putchar('\n'); } nd++; } }
  if(tto[st][c]<0){printf("HALT t=%ld\n",t);break;} int w=tw[st][c]; tp[h]=w;
  if(tdir[st][c]>0){qs[h+1]=d[q][w];h++;}else h--; st=tto[st][c]; if(h<lo)lo=h;if(h>hi)hi=h; if(h<2||h>TS-3){printf("tape\n");return 3;}}
 printf("steps=%ld deadconfigs=%ld\n",T,nd);
 if(argc>7){FILE*g=fopen(argv[7],"w");for(int q=0;q<n;q++)for(int s=0;s<8;s++)if(cnt[q*8+s])fprintf(g,"%d %d %ld\n",q,s,cnt[q*8+s]);fclose(g);}
 return 0;}
