# agEF_st.py (agent EF): text only. Parses the ST (first START) tape dumps of agEF_acc: C, U widths, front, N, rest. python3 agEF_st.py < out.txt
import sys,re,collections
# text summary of FIRSTSTART dumps (ST lines of agEF_acc): parse U (between b and the front f) as R-nodes,
# the front 0 1^k', N as L-words, and the rest (tail).
def Rparse(s):
    out=[];i=0
    while i<len(s):
        if s[i:i+4]!='1011': return out,s[i:]
        j=i+4
        while j+2<=len(s) and s[j:j+2] in('00','11'): j+=2
        out.append(s[i:j]); i=j
    return out,''
def Lparse(s):
    out=[];i=0
    while True:
        if s[i:i+3]=='010':
            r=0
            while i+3+r<len(s) and s[i+3+r]=='1': r+=1
            if r%2 and i+3+r<len(s) and s[i+3+r]=='0': out.append(s[i:i+3+r]); i+=3+r; continue
        elif s[i:i+2]=='01':
            r=0
            while i+1+r<len(s) and s[i+1+r]=='1': r+=1
            if r%2 and r>=3 and i+1+r<len(s) and s[i+1+r]=='0': out.append(s[i:i+1+r]); i+=1+r; continue
        return out,s[i:]
for line in sys.stdin:
    if not line.startswith('ST'): continue
    g=re.search(r't=(\d+) lo=(-?\d+) b=(-?\d+) z=(-?\d+) m=(\d+) d=(\d+) H=(-?\d+)',line).groups()
    t,lo,b,z,m,d,H=g; lo,b,H=int(lo),int(b),int(H)
    s=line.split(' : ')[1].strip().replace('[','')
    bi=b-lo; f=H-lo
    p=s.find('1'); q=p+4; a=0
    while s[q:q+5]=='11010': a+=1; q+=5
    C=s[q:bi]
    U,ur=Rparse(s[bi:f])
    k=0
    while f+1+k<len(s) and s[f+1+k]=='1': k+=1
    N,rest=Lparse(s[f+1+k:])
    wU=collections.Counter(len(x) for x in U); wN=collections.Counter(len(x) for x in N)
    Cok = len(C)%2==0 and all(C[2*i]==C[2*i+1] for i in range(len(C)//2))
    print('a=%d log10t=%d head=%s C=%d%s U=%d maxwU=%d Urest=%r widthsU=%s kprime=%d N=%s rest=%s'%(a,len(t)-1,s[p:p+4],len(C)//2,'' if Cok else '(notpairs)',len(U),max(wU) if U else 0,ur,dict(sorted(wU.items())),k,' '.join(N),rest.rstrip('0')))
