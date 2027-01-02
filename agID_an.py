# text only: analyse an iteration run: grammar depth D, first local defect F, 3-epoch settled depth S, settled defects
import sys,re; sys.path.insert(0,'/home/bear/busybeaver'); sys.path.insert(0,'.')
from agID_defect import defects
from agHZ_depth import depth
from agID_settle import shift,reach
def load(tag,base=None,a0=230,nz0=8):
    base=base or 'v_%s.txt'%tag
    S={a0:(nz0,open(base).read().split())}
    nz={}
    for l in open('log_%s.txt'%tag):
        m=re.match(r'\s+W_(\d+) nz=(\d+)',l)
        if m: nz[int(m.group(1))]=int(m.group(2))
    for l in open('w_%s.txt'%tag):
        p=l.split(); a=int(p[0][2:])
        if a in nz: S[a]=(nz[a],p[1:])
    return S
def analyse(S,J=3,pmin=22):
    keys=sorted(S); rows=[]
    for a in keys:
        nz,A=S[a]; D,_=depth(A,nz) if nz in (5,6,7,8) else (-1,None)
        bd=sorted(p for p in defects(A) if p>=pmin); F=bd[0] if bd else len(A)
        Sd=None
        if all(a+j in S for j in range(J+1)):
            sig=0; Sd=10**9
            for j in range(1,J+1):
                sig+=shift(S[a+j-1][1],S[a+j][1]); Sd=min(Sd,reach(A,S[a+j][1],sig))
        sdef=[p for p in bd if Sd is not None and p<Sd-3]
        rows.append((a,nz,D,F,Sd,sdef))
    return rows
if __name__=='__main__':
    for tag in sys.argv[1:]:
        S=load(tag); R=analyse(S)
        bad=[(a,sd) for a,nz,D,F,Sd,sd in R if sd]
        nocl=[a for a,nz,D,F,Sd,sd in R if D<0]
        print('%-8s epochs %3d  cluster-parse fails at %s  settled-defect epochs %d %s'%(tag,len(R),nocl[:8],len(bad),bad[:4]))
        print('   D:',' '.join(str(D) for a,nz,D,F,Sd,sd in R[:60:3]))
        print('   F:',' '.join(str(F) for a,nz,D,F,Sd,sd in R[:60:3]))
        print('   S:',' '.join(str(Sd) for a,nz,D,F,Sd,sd in R[:60:3]))
