/* agII_tr.c (agent II): plain TM of F06 on a finite window "L | R" from state S (head on R[0]) until it leaves the window;
 * prints every crossing of the cell boundaries B0, B0+4, B0+8, ... (relative to R[0]) : step, direction, state after the move.
 * usage: agII_tr S L R B0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(int c,char**v){ int s=v[1][0]-'A'; int a=strlen(v[2]), b=strlen(v[3]); unsigned char t[4096]; for(int i=0;i<a;i++) t[i]=v[2][i]-'0'; for(int i=0;i<b;i++) t[a+i]=v[3][i]-'0';
 int W=a+b, h=a, B0=atoi(v[4]); long st=0;
 while(h>=0&&h<W){ int r=t[h]; if(NX[s][r]<0){printf("HALT\n");return 0;} t[h]=WR[s][r]; int hn=h+MV[s][r]; s=NX[s][r]; st++;
   int rel=hn-a, rp=h-a; if(rel>=B0 && rp>=B0-1 && ((rel>rp && (rel-B0)%4==0) || (rel<rp && (rp-B0)%4==0))) printf("%ld %s %d %c\n",st, rel>rp?"R":"L", rel>rp?rel:rp, 'A'+s);
   h=hn; }
 printf("END %ld h=%d %c : ",st,h-a,'A'+s); for(int i=0;i<W;i++) putchar('0'+t[i]); putchar('\n'); return 0; }
