# agFV_an.py (agent FV, 2027-01-01): text only, reads agFV_seg output (FVW / FVU lines). No machine loop.
#   python3 agFV_an.py decay  out.txt   : suffix log-weights L_i = sum_{j>=i}(w_j/2-3); max_i (L_i + beta*#tokens right of i)
#   python3 agFV_an.py widths out.txt   : widths of U at the first START vs widths of the epoch-start word
#   python3 agFV_an.py six    out.txt R : positions (from the right) of the non-width-4 tokens among the last R
#   python3 agFV_an.py frozen out.txt   : how far the width pattern of W_a reappears in W_{a+1} shifted by 1 / 0 / 2
import sys
mode=sys.argv[1]; fn=sys.argv[2]
W={}; U={}; NZ={}
for line in open(fn):
    p=line.split()
    if not p: continue
    if p[0]=='FVW':
        a=int(p[1][2:]); NZ[a]=int(p[3][3:]); W[a]=p[p.index(':')+1:]
    if p[0]=='FVU':
        a=int(p[1][2:]); U[a]=p[p.index(':')+1:p.index('|')]
if mode=='decay':
    betas=[0,0.1,0.2,0.25,0.3,0.4,0.5]
    for a in sorted(W):
        w=[int(t[:-1]) for t in W[a]]; n=len(w); L=0; Ls=[]
        for i in range(n-1,-1,-1):
            L+=w[i]//2-3; Ls.append((L,n-1-i))
        print('a=%d n=%d Lleft=%d M=%.4f'%(a,n,L,sum(2.0**l for l,r in Ls)),' '.join('%.2f'%max(l+b*r for l,r in Ls) for b in betas))
elif mode=='widths':
    for a in sorted(U):
        if a in W: print('a=%d m=%d widths equal: %s'%(a,len(U[a]),[x.split('/')[0] for x in U[a]]==[x[:-1] for x in W[a]]))
elif mode=='six':
    R=int(sys.argv[3])
    for a in sorted(W):
        t=W[a][::-1]; print('a=%2d nz=%d :'%(a,NZ[a]),' '.join('%d:%s'%(i,x) for i,x in enumerate(t[:R]) if not x.startswith('4')))
elif mode=='frozen':
    for a in sorted(W):
        if a+1 not in W: continue
        x=[int(t[:-1]) for t in W[a]][::-1]; y=[int(t[:-1]) for t in W[a+1]][::-1]; res=[]
        for sh in (1,0,2):
            q=12
            while q<len(x) and q-sh<len(y) and x[q]==y[q-sh]: q+=1
            res.append(q)
        print('a=%d->%d n=%d agree from position 12 up to (shift 1, 0, 2) = %s'%(a,a+1,len(x),res))
