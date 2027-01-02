# agHS_util.py (agent HS): parsing helpers for C output (compressed EXIT/TAPE lines, digit codes); no machine steps.
# HS helpers: parse C-program tape output (summaries only, no machine steps)
CODE={'1111':'1','1101':'0','1110':'e','1100':'c','1010':'a','0101':'o','0111':'s','1011':'b','1001':'9','1000':'8','0000':'z'}
def expand(toks):
    cells=[];head=None;prev1=False
    for tk in toks:
        rep=1
        if 'x' in tk: tk,rep=tk.split('x'); rep=int(rep)
        for _ in range(rep):
            mk=tk.startswith('@'); t=tk.lstrip('@')
            if t=='$': head=len(cells); continue
            if t.startswith('z'):
                if mk: head=len(cells)
                cells+=[0]*int(t[1:]); prev1=False
            else:
                if prev1: cells.append(0)
                if mk: head=len(cells)
                cells+=[1]*int(t); prev1=True
    return ''.join(map(str,cells)),head
def code(s):
    return ''.join(CODE.get(s[i:i+4],'['+s[i:i+4]+']') for i in range(0,len(s)//4*4,4))
def leftdigits(L):
    d=[];i=len(L)
    while i>=4:
        g=L[i-4:i]
        if g=='1111': d.append(1)
        elif g=='0101': d.append(0)
        else: break
        i-=4
    return d,L[:i]
def show(L,R):
    L=L.lstrip('0'); R=R.rstrip('0')
    d,rest=leftdigits(L)
    a=''.join(map(str,reversed(d)))
    return 'l=%d a=%s rest=%s | %s %s %s %s'%(len(d),a or '-',rest,R[:1],R[1:5],code(R[5:]),R[5+len(R[5:])//4*4:])
