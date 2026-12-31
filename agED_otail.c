/* agED_otail.c (agent ED; derived from agDZ_mtrk.c): as mtrk, plus FR's tail [zT,inf), zT = end of the greedy N parse
   (longest L-word followed by 0) at each START. Reports: zT-(hi-12) at STARTs, tail start cells, region adjacency to the tail,
   every E0 at a region cell e>=zT-6 (with its 6 cells), head entries into / returns off the tail, visits at w=hi-12.
   Original header: mtrk.c (agent DZ): follow ALL special regions of agDZ_reg's semantics (flags SMyc, KM2, KMIN) on the real orbit.
   At each front START (E0 at f, run k' in {4,6,8}, hi-f>12) the region list is reset to {[f,f+k'] upper}.
   When the head leaves a region: left in D / right in E -> new node (M split, then S split at side L);
   left in A -> merge the R-node token to the left (upper region only); right in A -> collision if a region starts at rr+1,
   else merge the L-word to the right. Every node reached is looked up in NODEFILE. Usage: mtrk STEPS NODEFILE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Wt[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
const char*LW0[8]={"0101","0111","010111","011111","01011111","01111111","0101111111","0111111111"};
const char*RN0[15]={"1011","101100","101111","10110000","10110011","10111100","10111111",
 "1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"};
#define T (1<<21)
unsigned char tp[T]; int KM2=5,KMIN=7;
#define HS (1<<16)
char *nodes[HS]; int hidx[HS]; int nn=0;
unsigned hh(const char*s){ unsigned x=2166136261u; while(*s){ x^=(unsigned char)*s++; x*=16777619u;} return x&(HS-1); }
int known(const char*s){ unsigned x=hh(s); while(hidx[x]){ if(!strcmp(nodes[hidx[x]-1],s)) return 1; x=(x+1)&(HS-1);} return 0; }
void ins(const char*s){ unsigned x=hh(s); while(hidx[x]) x=(x+1)&(HS-1); nodes[nn]=strdup(s); hidx[x]=++nn; }
typedef struct { int l,r,low; } Reg; Reg rg[256]; int nr=0;
long unk=0,nev=0,nst=0,mL=0,mR=0,coll=0,stopC=0,stopT=0,lwc[8],rnc[15];
int matchw(int p,const char*w){ for(int i=0;w[i];i++) if(tp[p+i]!=w[i]-'0') return 0; return 1; }
void check(int i,char side){ char b[400]; int q=0; for(int y=rg[i].l;y<=rg[i].r;y++) b[q++]='0'+tp[y]; b[q]=0; sprintf(b+q,":%c",rg[i].low?side+32:side); nev++; if(!known(b)){ unk++; if(unk<50) printf("node %s not in set\n",b);} }
int tokat(int p,int end,char side){ if(side=='R'){ for(int k=14;k>=0;k--){ int l=strlen(RN0[k]); if(p+l<=end&&matchw(p,RN0[k])) return l; } }
  else { for(int k=7;k>=0;k--){ int l=strlen(LW0[k]); if(p+l<=end&&matchw(p,LW0[k])) return l; } } return 0; }
void addnode(int i,char side,int isY){ /* region i just became a node at this side; apply M split recursively (X piece first), then S */
  int l=rg[i].l, n=rg[i].r-l+1;
  for(int p=KM2;p<n;p++){ int q=p,cnt=0,w; while(q<n&&(w=tokat(l+q,l+n-KM2,side))){ q+=w; cnt++; } if(cnt>=1&&n-q>=KM2){
      /* X = [l, l+p-1] keeps the lineage of i; Y = [l+q, r] is lower */
      if(nr>=255){ printf("too many regions\n"); exit(1);} rg[nr].l=l; rg[nr].r=l+p-1; rg[nr].low=rg[i].low; nr++; addnode(nr-1,side,0);
      rg[i].l=l+q; rg[i].low=1; isY=1; l=rg[i].l; n=rg[i].r-l+1; break; } }
  if(side=='L'){ int again=1; while(again){ again=0; for(int k=7;k>=0;k--){ int ln=strlen(LW0[k]); if(n-ln>=KMIN&&matchw(rg[i].r-ln+1,LW0[k])){ rg[i].r-=ln; n-=ln; again=1; break; } } } }
  check(i,side); }
int dumpA=0, follow=0; long nE0near=0,nE0adj=0,nadj=0,tin=0,tout=0,toutNotD=0,visits=0,stopB=0,hvio=0; long c1hist[4]; long zw[64]; int zT=0;
int main(int argc,char**argv){
  setvbuf(stdout,0,_IOLBF,0); long steps=atol(argv[1]); FILE*f=fopen(argv[2],"r"); char line[512];
  while(fgets(line,512,f)){ char a[400]; int id; if(sscanf(line,"node %d %399s",&id,a)==2) ins(a); } fclose(f); printf("loaded %d nodes\n",nn);
  int h=T/2,s=0,lo=h,hi=h; long t; int act=0;
  for(t=0;t<steps;t++){
    int r=tp[h];
    if(s==4&&r==0&&tp[h+1]&&tp[h+2]){ int k=0; while(tp[h+1+k]) k++;
      if((k==4||k==6||k==8)&&hi-h>12&&!act){ act=1; nst++; nr=1; rg[0].l=h; rg[0].r=h+k; rg[0].low=0; char b[64]; int q=0; for(int y=h;y<=h+k;y++) b[q++]='0'+tp[y]; b[q]=0; strcat(b,":L"); if(!known(b)){ unk++; printf("START %s not in set\n",b);}
        { int p=h+k+1, nt=0; for(;;){ int ok=0; for(int q=7;q>=0;q--){ int ln=strlen(LW0[q]); if(matchw(p,LW0[q])&&!tp[p+ln]){ p+=ln; nt++; ok=1; break; } } if(!ok) break; }
          zT=p; int dz=zT-(hi-12); if(dz>=-30&&dz<34) zw[dz+30]++; printf("START t=%ld k'=%d Ntokens=%d zT-w=%d tail=",t,k,nt,dz); for(int y=zT;y<=hi+1;y++) putchar(48+tp[y]); printf(" window=");for(int y=hi-12;y<=hi;y++) putchar(48+tp[y]); printf("\n"); } } }
    if(s==5&&r==0){printf("HALT %ld\n",t);return 0;}
    if(act){ if(s==4&&r==0){ for(int i=0;i<nr;i++) if(h>=rg[i].l&&h<=rg[i].r&&h+6>=zT){ nE0near++; int adj=(rg[i].r==zT-1); if(adj) nE0adj++;
            int m=tp[h+1]&&tp[h+2]&&!tp[h+3]&&tp[h+4]&&!tp[h+6]; if(m) hvio++;
            if(nE0near<=40) { printf("E0NEAR t=%ld e-zT=%d adj=%d region=",t,h-zT,adj); for(int y=rg[i].l;y<=rg[i].r;y++) putchar(48+tp[y]); printf(" cells="); for(int y=h+1;y<=h+6;y++) putchar(48+tp[y]); printf(" tail6="); for(int y=zT;y<zT+6;y++) putchar(48+tp[y]); printf(" w-zT=%d\n",hi-12-zT);} } }
      if(h==zT-1&&Mv[s][r]>0){ tin++; if(tin<=20) printf("TAILIN t=%ld state %c tail6=",t,"ABCDEF"[Nx[s][r]]),fflush(stdout); if(tin<=20){ for(int y=zT;y<zT+6;y++) putchar(48+tp[y]); printf(" w-zT=%d\n",hi-12-zT);} }
      if(h==zT&&Mv[s][r]<0){ tout++; if(Nx[s][r]!=3) toutNotD++; if(tout<=20){ printf("TAILOUT t=%ld state %c tape[zT-16..hi+1] before step=",t,"ABCDEF"[Nx[s][r]]); for(int y=zT-16;y<=hi+1;y++){ if(y==zT) putchar('|'); putchar(48+tp[y]);} printf("\n"); if(Nx[s][r]!=3){ dumpA=3; follow=1; } } }
      if(h==hi-13&&Mv[s][r]>0) visits++;
      for(int i=0;i<nr;i++) if(rg[i].r==zT-1){ c1hist[tp[zT]*2+tp[zT+1]]++; break; } }
    int nh=h+Mv[s][r], ns=Nx[s][r];
    if(follow){ for(int i=0;i<nr;i++) if(h==rg[i].r+1&&nh==rg[i].r){ printf("  sweep enters region %d [%d,%d] from the right in state %c at t=%ld (low=%d)\n",i,rg[i].l-zT,rg[i].r-zT,"ABCDEF"[ns],t,rg[i].low); }
      if(Mv[s][r]>0){ printf("  sweep turns right at zT%+d state %c->%c t=%ld; regions:",h-zT,"ABCDEF"[s],"ABCDEF"[ns],t); for(int i=0;i<nr;i++) printf(" [%d,%d]",rg[i].l-zT,rg[i].r-zT); printf("\n"); follow=0; } }
    tp[h]=Wt[s][r];
    if(act){ for(int i=0;i<nr;i++) if(h>=rg[i].l&&h<=rg[i].r&&(nh<rg[i].l||nh>rg[i].r)){
        if(nh<rg[i].l&&ns==3) addnode(i,'L',0);
        else if(nh>rg[i].r&&ns==4){ if(rg[i].r+1>=zT){ printf("t=%ld region right exit in E onto the tail\n",t); } addnode(i,'R',0); }
        else if(nh<rg[i].l){ if(rg[i].low) { printf("t=%ld lower region left exit in %c\n",t,"ABCDEF"[ns]); act=0; break; }
          int ok=-1; for(int k=14;k>=0;k--){ int ln=strlen(RN0[k]); if(matchw(rg[i].l-ln,RN0[k])){ ok=k; break; } }
          for(int j=0;j<nr;j++) if(j!=i&&rg[j].r==rg[i].l-1){ printf("t=%ld left merge into a region\n",t); ok=-2; }
          if(ok<0){ act=0; stopC++; if(ok==-1){ printf("t=%ld EPOCHEND state %c C-side:",t,"ABCDEF"[ns]); for(int y=rg[i].l-24;y<rg[i].l;y++) putchar(48+tp[y]); printf(" region:"); for(int y=rg[i].l;y<=rg[i].r;y++) putchar(48+tp[y]); printf(" (cell under head already written) others=%d\n",nr-1);} break; }
          rg[i].l-=strlen(RN0[ok]); mL++; rnc[ok]++; }
        else { int other=-1; for(int j=0;j<nr;j++) if(j!=i&&rg[j].l==rg[i].r+1) other=j;
          if(ns!=0) printf("t=%ld right exit in %c\n",t,"ABCDEF"[ns]);
          if(other>=0){ coll++; addnode(i,'R',0); }
          else { if(rg[i].r+1>=zT){ act=0; stopB++; printf("t=%ld (b) region right exit in A onto the tail zT, w-zT=%d\n",t,hi-12-zT); break; } if(rg[i].r+1>=hi-12){ act=0; stopT++; printf("t=%ld region reaches the tail\n",t); break; }
            int ok=-1; for(int k=7;k>=0;k--){ int ln=strlen(LW0[k]); if(matchw(rg[i].r+1,LW0[k])&&!tp[rg[i].r+1+ln]){ ok=k; break; } }
            if(ok<0){ act=0; printf("t=%ld right merge: no L-word right of a region\n",t); break; }
            rg[i].r+=strlen(LW0[ok]); mR++; lwc[ok]++; } }
        break; } }
    h=nh; s=ns; if(h<lo)lo=h; if(h>hi)hi=h;
    if(dumpA>0){ dumpA--; printf("  after: head zT%+d state %c tape=",h-zT,"ABCDEF"[s]); for(int y=zT-16;y<=zT+4;y++){ if(y==zT) putchar('|'); putchar(48+tp[y]);} printf("\n"); }
  }
  printf("SUMMARY starts=%ld events=%ld unknown=%ld mergeL=%ld mergeR=%ld coll=%ld stopC=%ld stopTail=%ld maxregions(now)=%d\n",nst,nev,unk,mL,mR,coll,stopC,stopT,nr);
  printf("TAIL E0near=%ld E0adj=%ld Hpattern=%ld tailIn=%ld tailOut=%ld tailOutNotD=%ld visitsWhileActive=%ld stopB=%ld adjacentSteps(c(zT)c(zT+1)=00,01,10,11)=%ld %ld %ld %ld\n",nE0near,nE0adj,hvio,tin,tout,toutNotD,visits,stopB,c1hist[0],c1hist[1],c1hist[2],c1hist[3]);
  printf("zT-w at STARTs:"); for(int i=0;i<64;i++) if(zw[i]) printf(" %d:%ld",i-30,zw[i]); printf("\n");
  printf("left merges:"); for(int k=0;k<15;k++) if(rnc[k]) printf(" %s=%ld",RN0[k],rnc[k]); printf("\nright merges:"); for(int k=0;k<8;k++) if(lwc[k]) printf(" %s=%ld",LW0[k],lwc[k]); printf("\n"); return 0; }
