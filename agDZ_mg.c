/* mg.c (agent DZ): parse tokens at core starts (as agDX_brk); at each state-only bottom break (left move off z not in D)
   print t, state, z-b, hi-z, the last 3 U tokens' current contents, and the front window [z, z+R). */
#include <stdio.h>
#include <stdlib.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
unsigned char tp[T]; int ts[4096];
int parse(int p,int hi,int*nt){ int n=0; for(;;){ if(p>hi||tp[p]!=0||!tp[p+1]) break;
  int r1=0; while(tp[p+1+r1]) r1++;
  if(r1>=3&&(r1&1)&&r1<=9){ ts[n++]=p; p+=1+r1; continue; }
  if(r1==1){ int r2=0; while(tp[p+3+r2]) r2++; if((r2&1)&&r2<=7&&p+3+r2<=hi+1){ ts[n++]=p; p+=3+r2; continue; } }
  break; } ts[n]=p; *nt=n; return p; }
int main(int argc,char**argv){
  setvbuf(stdout,0,_IOLBF,0); long steps=atol(argv[1]); int R=argc>2?atoi(argv[2]):16;
  int h=T/2,s=0,lo=h,hi=h; long t; int z=-1,b=-1,valid=0,ntok=0,trk=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]==1){ int dd=0; while(h-2-2*dd>=lo && tp[h-2-2*dd]==tp[h-1-2*dd]) dd++;
      if(dd>=6){ if(trk){ printf("   (next core start t=%ld)\n",t); trk=0; } b=h; z=parse(h,hi,&ntok); valid=1; } }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    int nh=h+M[s][r]; int ns=N[s][r]; tp[h]=W[s][r];
    if(valid&&z>=0){
      if(h==z&&nh==z-1&&ns!=3){ valid=0; printf("BRK t=%ld st=%c nt=%d hi-z=%d U:",t,"ABCDEF"[ns],ntok,hi-z);
        for(int i=ntok-3;i<ntok;i++){ if(i<0) continue; putchar(' '); for(int y=ts[i];y<ts[i+1];y++) putchar('0'+tp[y]); }
        printf(" | "); for(int y=z;y<z+R&&y<=hi;y++) putchar('0'+tp[y]); printf("\n"); trk=1; }

      if(h==z-1&&nh==z&&ns!=4){ valid=0; printf("RBRK t=%ld\n",t); }
    }
    if(trk&&!valid){ for(int i=0;i<ntok;i++) if(h==ts[i]&&nh==ts[i]-1){ if(ns!=3||getenv("ALLX")){ printf("   cross-left tok %d (from end %d) st=%c t=%ld into:",i,ntok-i,"ABCDEF"[ns],t); if(i>0) for(int y=ts[i-1];y<ts[i];y++) putchar('0'+tp[y]); printf("\n");} } }
    h=nh; s=ns; if(h<lo)lo=h; if(h>hi)hi=h;
  }
  return 0;
}
