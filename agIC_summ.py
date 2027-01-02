# text only: summarises a trace e_<tag>.txt (C output of agIC_trace): pre-front visits (E in, D out), the front exit, post-front visits
import sys
for tag in sys.argv[1:]:
    try: L=[l.split() for l in open('e_%s.txt'%tag) if l.startswith('SEG')]
    except: continue
    cu=set(x[7] for x in L)
    fx=[i for i,x in enumerate(L) if not (x[4]=='st=E' and x[6]=='st=D')]
    f=fx[0] if fx else len(L)
    post=L[f:]
    print(tag,'visits',len(L),'preE/D',f,'c(U-1)',cu,'exit',(L[f][4],L[f][6],L[f][2]) if fx else None,
          'post',[(x[4][3],x[6][3],int(x[2][4:])) for x in post[1:]], 'maxext_pre',max(int(x[2][4:]) for x in L[:f]))
