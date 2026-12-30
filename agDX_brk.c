/* agDX_brk.c (agent DX): agDV_obs-style parse at core starts; reports contract breaks with the STATE-ONLY contract (returns off z in D, entries onto z in E) and C overflows. Usage: agDX_brk STEPS FROM */
/* brk: like agDV_obs: parse tokens at core starts; report bottom breaks with local tape */
#include <stdio.h>
#include <stdlib.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1<<21)
unsigned char tp[T];
int parse(int p,int hi,int*nt){ int n=0; for(;;){ if(p>hi||tp[p]!=0||!tp[p+1]) break;
  int r1=0; while(tp[p+1+r1]) r1++;
  if(r1>=3&&(r1&1)&&r1<=9){ p+=1+r1; n++; continue; }
  if(r1==1){ int r2=0; while(tp[p+3+r2]) r2++; if((r2&1)&&r2<=7&&p+3+r2<=hi+1){ p+=3+r2; n++; continue; } }
  break; } *nt=n; return p; }
void show(int a,int b,int h,int z){ for(int y=a;y<=b;y++){ if(y==z) putchar('|'); if(y==h) putchar('['); putchar('0'+tp[y]); if(y==h) putchar(']'); } }
int main(int argc,char**argv){
  long steps=atol(argv[1]); long from=atol(argv[2]);
  int h=T/2,s=0,lo=h,hi=h; long t; int z=-1,b=-1,valid=0,cleft=0,ntok=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]==1){ int dd=0; while(h-2-2*dd>=lo && tp[h-2-2*dd]==tp[h-1-2*dd]) dd++;
      if(dd>=6){ b=h; z=parse(h,hi,&ntok); valid=1; int d=0; while(h-2-2*d-2>=lo && tp[h-2-2*d-2]==tp[h-2-2*d-1]) d++; cleft=h-2-2*d; } }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    int nh=h+M[s][r]; int ns=N[s][r]; tp[h]=W[s][r];
    if(valid&&z>=0){
      if(h==z&&nh==z-1&&!(ns==3)){ valid=0; if(t>=from){ printf("Lbad t=%ld st=%c z-b=%d hi-z=%d ntok=%d : ",t,"ABCDEF"[ns],z-b,hi-z,ntok); show(z-14>b?z-14:b,hi,nh,z); printf("\n");} }
      if(h==z-1&&nh==z&&!(ns==4)){ valid=0; if(t>=from){printf("Rbad t=%ld st=%c z-b=%d hi-z=%d : ",t,"ABCDEF"[ns],z-b,hi-z); show(z-14>b?z-14:b,hi,nh,z); printf("\n");} }
      if(valid&&nh<cleft){ valid=0; if(t>=from) printf("OVF t=%ld z-b=%d\n",t,z-b); }
    }
    h=nh; s=ns; if(h<lo)lo=h; if(h>hi)hi=h;
  }
  return 0;
}
