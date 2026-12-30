# agDU_cls.py (agent DU): classify RA/RB events dumped by agDU_ra (EXT / CUT / Dprime1, RB faces). Summarizer only.
import sys
def cells(toks):
    s=''
    for t in toks:
        if t=='$': break
        s+=('1' if t[0]=='a' else '0')*int(t[1:])
    return s
for line in open(sys.argv[1]):
    f=line.split()
    if f[0] not in ('RA','RB'): continue
    i=f.index('|'); L=cells(f[3:i]); R=cells(f[i+2:])
    if f[0]=='RB':
        # L' 1 0 0 1^j: find l = run before the 00
        s=L.rstrip('1'); j=len(L)-len(s); s2=s[:-2]; l=len(s2)-len(s2.rstrip('1'))
        print(f[1],'RB j=%d ell=%d'%(j,l), 'ell%3=',l%3); continue
    blank = R.strip('0')==''
    # chain: B1 -> D' at last cell of L
    x=L; r=0
    while x.endswith('1110'): x=x[:-4]; r+=1
    if x.endswith('1'): kind='Dprime1'      # D' reads 1
    elif x.endswith('00') or x=='0' or x=='': kind='CUT'
    elif x.endswith('10'):
        y=x[:-1]; 
        kind='HALT' if not y.endswith('11') else ('B0' if not y.endswith('111') else '??')
    else: kind='?'
    # frame below
    z=len(x)-len(x.rstrip('0')); c=len(x.rstrip('0'))-len(x.rstrip('0').rstrip('1'))
    print(f[1],'RA','blankR' if blank else 'R='+R[:12],'r=%d'%r,kind,'zeros=%d base1=%d'%(z,c))
