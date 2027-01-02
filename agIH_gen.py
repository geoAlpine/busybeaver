# text only: writes agIC_visit queries (stage q) and, from agIC_visit's answers, the IH rule families (stage r).
# Families (all INDUCTION n): a single call (E onto u, left cell 1) through n copies of a block of 1-digits, into an absorbing 0-digit.
#   digits: 4H = 0101 (free), the pair 6H.4H = 010111 0101 (the 6 free, its right 4 shielded).  0-digits: 4L = 0111, 6L = 011111.
import sys
H4,L4,H6,L6='0101','0111','010111','011111'
blocks={  # name: (block in its carry state = all digits 1, the block after the call = all digits 0)
 'D4':(H4,L4),                       # a run of free 4H
 'D6':(H6+H4,L6+H4),                 # a run of 6H 4H pairs
 'U0':(H4+H4+H6+H4,L4+L4+L6+H4),     # the L-unit U_m = 4H 4L 6H 4H 4L^m in carry state 4H 4H 6H 4H 4H^m
 'U1':(H4+H4+H6+H4+H4,L4+L4+L6+H4+L4),
 'U2':(H4+H4+H6+H4+H4*2,L4+L4+L6+H4+L4*2),
 'U3':(H4+H4+H6+H4+H4*3,L4+L4+L6+H4+L4*3),
}
tails={'a4':(L4,H4),'a6':(L6,H6)}   # absorbing 0-digit and what it becomes
if sys.argv[1]=='q':
    for b,(B,_) in blocks.items():
        for t,(T,_) in tails.items():
            print('%s_%s_0 E 1 %s 0'%(b,t,T)); print('%s_%s_1 E 1 %s %d'%(b,t,B+T,len(B))); print('%s_%s_2 E 1 %s %d'%(b,t,B+B+T,len(B)))
    # L-state absorption: a call into the L-word U_m U_m' ... is absorbed by its 2nd token (rest unread)
    print('LA E 1 %s 0'%(H4+L4))
else:
    ans={}
    for l in open(sys.argv[2]):
        p=l.split(); d={k:v for k,v in (x.split('=') for x in p[1:])}; ans[p[0]]=d
    out=[]
    def sp(w): return ' '.join(w)
    for b,(B,B2) in blocks.items():
        for t,(T,T2) in tails.items():
            a0,a1,a2=ans[b+'_'+t+'_0'],ans[b+'_'+t+'_1'],ans[b+'_'+t+'_2']
            for a in (a0,a1,a2): assert a['exit']=='D', (b,t,a)
            s0=int(a0['steps']); s1=int(a1['steps']); tx=int(a1['tx']); ty=int(a1['ty'])
            assert a1['sx']=='E' and a1['sy']=='D' and ty-tx==s0
            assert a0['out']==T2 and a1['out']==B2+T2 and a2['out']==B2+B2+T2, (b,t,a0['out'],a1['out'])
            assert int(a2['steps'])==2*(s1-s0)+s0
            out.append('RULE IH%s_%s INDUCTION n\nP E 1 | %s^n %s\nQ D | 1 %s^n %s\nBASE\nSTEP %d\nINDSTEP\nSTEP %d\nAPPLY IH%s_%s\nSTEP %d\nEND'%(
                b,t,B,sp(T),B2,sp(T2),s0,tx,b,t,s1-ty))
    a=ans['LA']; assert a['exit']=='D'
    out.append('RULE IHLA DIRECT\nP E 1 | %s\nQ D | 1 %s\nSTEP %s\nEND'%(sp(H4+L4),sp(a['out']),a['steps']))
    print('\n'.join(out))
