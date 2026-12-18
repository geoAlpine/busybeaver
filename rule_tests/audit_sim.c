#include <stdio.h>
#include <string.h>
int main(int c,char**v){const char*s=v[1];static unsigned char t[2000001];long p=1000000;int st=0;
for(long i=1;i<=100000000;i++){int b=t[p];const char*q=s+7*st+3*b;if(q[0]=='-'){printf("halts: state %c reads %d at step %ld (%ld steps done)\n",'A'+st,b,i,i-1);return 0;}
t[p]=q[0]-'0';p+=q[1]=='R'?1:-1;st=q[2]-'A';if(p<1||p>2000000){puts("tape");return 1;}}puts("no halt in 1e8");}
