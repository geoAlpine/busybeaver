/* agBC_birthrun.c -- agent BC. Independent check of a counterexample word: builds the full tape
 * 0^omega 0 1 [0] 1 1 0 w 0^omega with the head on [0] (cell c) in state A, i.e. the moment of a birth (A0 at c with
 * T[c-1] = 1, right context 110 as in Lemma C (ii)), runs the real machine and prints every step with the head at
 * d = h - c in 0..6 until the head first moves left of c (the life ends) or STEPS.  Usage: agBC_birthrun w [STEPS] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char tp[1<<20];
int main(int argc,char**argv){
  long c=1000; tp[c-1]=1; tp[c]=0; tp[c+1]=1; tp[c+2]=1; tp[c+3]=0;
  for(size_t i=0;i<strlen(argv[1]);i++) tp[c+4+i]=argv[1][i]-'0';
  long steps=argc>2?atol(argv[2]):1000000; long h=c; int q=0;
  for(long t=0;t<steps;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%ld\n",t); return 0; }
    long d=h-c;
    if(d>=0&&d<=6){ printf("t=%ld %c%d@%ld  cells1..5=",t,"ABCDEF"[q],r,d); for(int i=1;i<=5;i++) putchar('0'+tp[c+i]); putchar('\n'); }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r];
    if(h<c){ printf("life ended t=%ld (head at c-1)\n",t+1); return 0; }
  }
  return 0; }
