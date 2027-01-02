# text only (agent IC): appends BW/KC (post-front B-visit of the collapse epoch, every k >= 2) and their instances MKC* to agIC_reader.rule.
A='10101010101011'; C='11101110101010'; T='1110111011'; A2='10111011101111'; C3='11101110101011'; C2='11101110111011'; T2='1110111010'
sp=lambda w:' '.join(w)
r='# BW / KC: the post-front visit (entry state B) of the collapse epoch O_k -> K_k, for every k >= 2 (n = k-2): a B-walk right over the\n# created blocks 11101110101010 (22 steps each), the tail, and a D-return (14 steps each).\n'
r+='RULE BW INDUCTION n\nP B 1 | %s^n %s\nQ D | 1 %s^n %s\nBASE\nSTEP 27\nINDSTEP\nSTEP 22\nAPPLY BW\nSTEP 14\nEND\n'%(C,sp(T),C2,sp(T2))
r+='RULE KC DIRECT\nP B 1 | %s %s %s^n %s\nQ D | 1 %s %s %s^n %s\nSTEP 36\nAPPLY BW n:=n\nSTEP 56\nEND\n'%(sp(A),sp(C),C,sp(T),sp(A2),sp(C3),C2,sp(T2))
for f in ['c_O2c.txt','c_O3c.txt','c_O4c.txt']:
    for l in open(f):
        x=l.split()
        if l.startswith('SEG') and x[4]=='st=B' and len(x[10])>20:
            k=int(f[3]); r+='RULE MKC%d DIRECT\nP B 1 | %s\nQ D | 1 %s\nAPPLY KC n:=%d\nEND\n'%(k,sp(x[10].ljust(len(x[12]),'0')),sp(x[12]),k-2)
open('agIC_reader.rule','a').write(r)
