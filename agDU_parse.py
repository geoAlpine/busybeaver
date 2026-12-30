# agDU_parse.py (agent DU): parse F15 root words (RET lines of agDU_ra or agDQ_y ret) into the AGDU digit grammar. Summarizer only.
import sys,re
def cells(toks):
    s=''
    for t in toks:
        if t=='$': break
        s+=('1' if t[0]=='a' else '0')*int(t[1:])
    return s
def parse(s):
    out=[]; b=False; i=0
    while True:
        r=('1' if b else '')+s[i:]
        if r.strip('0')=='' : return out,'$' if not b else 'BORROW-FROM-BLANK'
        m=None
        for name,pat,bor in [('3.0','1110',0),('3.1','1010',0),('3.2','11110',1),('3.3','10110',1)]:
            if r.startswith(pat) and not (name=='3.1' and re.match(r'101+0',r) and False):
                m=(name,len(pat),bor); break
        mm=re.match(r'(1+)0',r)
        k=len(mm.group(1)) if mm else 0
        if k>=6 and k%3==0: m=('D%d.1'%(k-2),k+1,0)
        mm2=re.match(r'101(1+)0',r)
        if mm2:
            p=1+len(mm2.group(1))
            if p>=4 and p%3==1: m=('D%d.0'%p,p+3,0)
        if m is None: return out,'END['+r[:40]+']'
        out.append(m[0]); used=m[1]-(1 if b else 0); i+=used; b=bool(m[2])
for line in open(sys.argv[1]):
    if not line.startswith('RET'): continue
    f=line.split(); t=int(f[1])
    if t<int(sys.argv[2]): continue
    toks=f[f.index('X')+1:]
    d,e=parse(cells(toks)+'0'*8)
    print(t,f[2],' '.join(d),e)
