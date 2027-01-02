# text only (agent IF): compares agIF_call VERB=1 lines with the plain-TM trace (agIC_trace SEG lines, EXT=1) visit by visit
# usage: agIF_cmpc.py CALLOUT TRACE   (only the trace's E-entry visits before the first non-D exit, plus that one)
import sys
A=[l.split() for l in open(sys.argv[1]) if l.startswith('CALL ')]
B=[]
for l in open(sys.argv[2]):
    if not l.startswith('SEG '): continue
    f=l.split(); B.append(f)
n=len(A); bad=0
for i in range(n):
    a=A[i]; b=B[i]
    # a: CALL i st=X steps=s ext=e : IN -> OUT ; b: SEG i ext=e in=.. st=E out=.. st=Y c(U-1)=.. steps=s : IN -> OUT
    ti=b[10]; mi=a[6]; okin=mi[:len(ti)]==ti and set(mi[len(ti):])<=set('0')
    ka=(a[2][3],a[3][6:],a[4][4:],a[8]); kb=(b[6][3],b[8][6:],b[2][4:],b[12])
    if b[4]!='st=E' or ka!=kb or not okin: bad+=1; print('DIFF',i+1,ka,kb)
print('%s: %d calls compared, %d differ; trace visit %d entry %s (post-front visits in trace: %d)'%(sys.argv[2],n,bad,n,B[n-1][6],len(B)-n))
