/* agFP_cps.c -- agent FP, 2026-12-31.
 * Flagged n-gram "closed position set" fixpoint for F08 (or any 2-symbol 6-state TM).
 *
 * Abstract local item: (q, fL, l[0..n-1], h, r[0..n-1], fR)
 *   l[i] = c(x-n+i), h = c(x), r[i] = c(x+1+i);
 *   fL = 1 iff some cell < x-n is 1;  fR = 1 iff some cell > x+n is 1.
 * Gram sets:  GL = {(f,g)}: g = c(i..i+n-1) with i+n-1 <= x-1, f = [some 1 at < i]
 *             GR = {(f,g)}: g = c(i..i+n-1) with i >= x+1,   f = [some 1 at > i+n-1]
 * The invariant I(config) says: the local item is in LOC, every left gram is in GL, every right gram in GR.
 * This program computes the least (LOC,GL,GR) closed under the one-step rules below, starting from the blank
 * tape in state A, writes it to a file, and prints queries. Closure is re-checked independently by agFP_check.c.
 *
 * Words are integers: bit i = cell i of the word (cell 0 = leftmost).
 * usage: agFP_cps n outfile [query...]   query = "Q:left:h:right" e.g. "A:11:0:1" (left = suffix of l, right = prefix of r)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const char *TM = "1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int W[6][2], D[6][2], NQ[6][2];   /* NQ = -1 : halt */
static int n; static uint64_t M;          /* M = 2^n */
static uint8_t *LOC, *GL, *GR;
#define LIDX(q,fl,l,h,r,fr) ((((((uint64_t)(q)*2+(fl))*M+(l))*2+(h))*M+(r))*2+(fr))
#define GIDX(f,g) ((uint64_t)(f)*M+(g))
static int getb(uint8_t*a,uint64_t i){return (a[i>>3]>>(i&7))&1;}
static int setb(uint8_t*a,uint64_t i){if(getb(a,i))return 0;a[i>>3]|=1<<(i&7);return 1;}

static void parse(void){
  for(int q=0;q<6;q++)for(int s=0;s<2;s++){const char*p=TM+q*7+s*3;
    if(p[0]=='-'){NQ[q][s]=-1;W[q][s]=0;D[q][s]=0;}
    else{W[q][s]=p[0]-'0';D[q][s]=(p[1]=='R')?1:-1;NQ[q][s]=p[2]-'A';}}
}

int main(int argc,char**argv){
  if(argc<3){fprintf(stderr,"usage\n");return 1;}
  n=atoi(argv[1]); M=1ull<<n; parse();
  uint64_t NL=6ull*2*M*2*M*2, NG=2*M;
  LOC=calloc(NL/8+1,1); GL=calloc(NG/8+1,1); GR=calloc(NG/8+1,1);
  if(!LOC||!GL||!GR){fprintf(stderr,"mem\n");return 1;}
  setb(LOC,LIDX(0,0,0,0,0,0)); setb(GL,GIDX(0,0)); setb(GR,GIDX(0,0));
  uint64_t mask=M-1; int changed=1, pass=0; int haltable=0;
  while(changed){ changed=0; pass++;
    for(uint64_t id=0; id<NL; id++){
      if(!(LOC[id>>3])){ id|=7; continue; }
      if(!getb(LOC,id)) continue;
      uint64_t t=id; int fr=t%2; t/=2; uint64_t r=t%M; t/=M; int h=t%2; t/=2; uint64_t l=t%M; t/=M; int fl=t%2; t/=2; int q=(int)t;
      if(NQ[q][h]<0){ haltable=1; continue; }
      int w=W[q][h], d=D[q][h], q2=NQ[q][h];
      if(d>0){
        int fl2 = fl | (int)(l&1);
        uint64_t l2 = (l>>1) | ((uint64_t)w<<(n-1));
        changed |= setb(GL,GIDX(fl2,l2));
        int h2 = r&1;
        for(int c=0;c<2;c++)for(int f2=0;f2<2;f2++){
          uint64_t g=(r>>1)|((uint64_t)c<<(n-1));
          if(!getb(GR,GIDX(f2,g))) continue;
          if((c|f2)!=fr) continue;
          changed |= setb(LOC,LIDX(q2,fl2,l2,h2,g,f2));
        }
      } else {
        int fr2 = fr | (int)((r>>(n-1))&1);
        uint64_t r2 = (uint64_t)w | ((r<<1)&mask);
        changed |= setb(GR,GIDX(fr2,r2));
        int h2 = (l>>(n-1))&1;
        for(int c=0;c<2;c++)for(int f2=0;f2<2;f2++){
          uint64_t g=(uint64_t)c|((l<<1)&mask);
          if(!getb(GL,GIDX(f2,g))) continue;
          if((c|f2)!=fl) continue;
          changed |= setb(LOC,LIDX(q2,f2,g,h2,r2,fr2));
        }
      }
    }
    fprintf(stderr,"pass %d\n",pass);
  }
  uint64_t cnt=0; for(uint64_t i=0;i<NL;i++) cnt+=getb(LOC,i);
  uint64_t cl=0,cr=0; for(uint64_t i=0;i<NG;i++){cl+=getb(GL,i);cr+=getb(GR,i);}
  printf("n=%d passes=%d LOC=%llu GL=%llu GR=%llu haltable=%d\n",n,pass,(unsigned long long)cnt,(unsigned long long)cl,(unsigned long long)cr,haltable);
  FILE*fo=fopen(argv[2],"wb"); fwrite(&n,sizeof n,1,fo);
  fwrite(LOC,1,NL/8+1,fo); fwrite(GL,1,NG/8+1,fo); fwrite(GR,1,NG/8+1,fo); fclose(fo);
  /* queries */
  for(int a=3;a<argc;a++){
    char qs[64]; strncpy(qs,argv[a],63); qs[63]=0;
    char*Q=strtok(qs,":"),*Ls=strtok(NULL,":"),*Hs=strtok(NULL,":"),*Rs=strtok(NULL,":");
    if(!Q||!Ls||!Hs||!Rs){printf("bad query %s\n",argv[a]);continue;}
    if(Ls[0]=='-')Ls=""; if(Rs[0]=='-')Rs="";
    int q=Q[0]-'A', hh=Hs[0]-'0'; int nl=strlen(Ls), nr=strlen(Rs);
    uint64_t hits=0;
    for(int fl=0;fl<2;fl++)for(uint64_t l=0;l<M;l++){
      int ok=1; for(int i=0;i<nl;i++) if((int)((l>>(n-nl+i))&1)!=Ls[i]-'0'){ok=0;break;} if(!ok)continue;
      for(uint64_t r=0;r<M;r++){
        int ok2=1; for(int i=0;i<nr;i++) if((int)((r>>i)&1)!=Rs[i]-'0'){ok2=0;break;} if(!ok2)continue;
        for(int fr=0;fr<2;fr++) hits+=getb(LOC,LIDX(q,fl,l,hh,r,fr));
      }}
    printf("query %s : %s (%llu items)\n",argv[a],hits?"REACHABLE-IN-ABSTRACTION":"EXCLUDED",(unsigned long long)hits);
  }
  return 0;
}
