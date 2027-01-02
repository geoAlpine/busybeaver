# exact class of every LENDF from the PREV ring buffer of agHG_lw (the events before the LEND F-chain)
import sys,re
from collections import Counter
cnt=Counter()
L=open(sys.argv[1]).read().split('\n')
for i,l in enumerate(L):
    w=l.split()
    if not w or w[0]!='SEV' or w[1]!='LENDF': continue
    Lv=int(w[3][2:]); tp=L[i+1].split(); j=[q for q,x in enumerate(tp) if x.startswith('@')][0]
    X=int(re.match(r'@(\d+)',tp[j]).group(1)); D=X-Lv; Wt=' '.join(tp[j+1:j+3])
    pv=[x for x in L[i+2:i+8] if x.startswith('PREV')][0].split()[1:]
    ev=[(e.split('@')[0], int(e.split('/')[1])) for e in pv]
    assert ev[-1][0]=='D'
    p=ev[-2]
    if p[0]=='M': c='M'
    elif p[0] in 'SK': c='S'
    elif p[0]=='W':
        b=ev[-3]; f=ev[-4]
        assert b[0]=='O'
        if f[0]=='1' and f[1]>=3: c='C(lam=%d,s=%d)'%(f[1],p[1]); k='C'
        elif f[0]=='1': c='L1(%s,s=%d)'%(''.join(e[0] for e in ev[-7:-4]),p[1])
        elif f[0]=='o': c='oO(%s,s=%d)'%(''.join(e[0] for e in ev[-6:-4]),p[1])
        else: c='?'
    else: c='?'
    cnt[c.split('(')[0]]+=1
    print('L=%-4d %s D=%-3d W=%-12s %s'%(Lv,'odd ' if Lv%2 else 'even',D,Wt,c))
print(dict(cnt))
