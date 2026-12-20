#define main rc_main
#include "../rule_check.c"
#undef main
static Side mk(const char **toks, int n, int rev){ Side s={0}; allowset=1; for(int i=0;i<n;i++){ It x; if(toks[i][0]=='('){ if(!psetblock(toks[i],&x,rev)){printf("parse fail %s\n",toks[i]);exit(1);} } else if(!ptok(toks[i],&x)){printf("pf %s\n",toks[i]);exit(1);} push(&s,x);} canon(&s); return s; }
static int T(const char **a,int na,int ra,const char **b,int nb,int rb){ Side r=mk(a,na,ra), g=mk(b,nb,rb); return sidesub(&r,&g); }
int main(void){
 int bad=0;
#define CHK(exp,...) do{ int v=(__VA_ARGS__); printf("%s %d (expect %d)\n", v==exp?"ok ":"BAD", v, exp); if(v!=exp) bad++; }while(0)
 const char *a1[]={"(001|010)^n"}, *g1[]={"(001|010|111)^n"};
 CHK(1, T(a1,1,0,g1,1,0));              /* subset, same exponent */
 const char *a2[]={"(001|111)^n"}, *g2[]={"(001|010)^n"};
 CHK(0, T(a2,1,0,g2,1,0));              /* not a subset */
 CHK(0, T(g1,1,0,a1,1,0));              /* superset into subset */
 const char *g3[]={"(001|010|111)^m"};
 CHK(0, T(a1,1,0,g3,1,0));              /* exponent differs */
 const char *a4[]={"(001|010)^n","111"}, *g4[]={"(001|010|111)^n+1"};
 CHK(1, T(a4,2,0,g4,1,0));              /* subset block plus one word */
 const char *a5[]={"(001|010)^n","110"};
 CHK(0, T(a5,2,0,g4,1,0));              /* extra cells not a word */
 CHK(0, T(a1,1,1,g1,1,0));              /* orientation differs */
 const char *a6[]={"(001|010)^n","(001|111)^m"}, *g6[]={"(001|010|111)^n+m"};
 CHK(0, T(a6,2,0,g6,1,0));              /* only one block may be taken (unchanged rule) */
 printf("bad %d\n",bad); return bad;
}
