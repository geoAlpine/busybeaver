# agID_mk.py (agent ID, 2027-01-02) text only: builds the intervention words from c230.txt (W_230 of the K = 300 run) in the current dir
# text only: build adversarial variants of W_230 (K300 run); positions p counted from the right (p=0 last token)
import random
W=open('c230.txt').read().split(); n=len(W)
def setp(T,p,tok): T[n-1-p]=tok
def put(T,p_hi,toks):   # write toks left-to-right starting at position p_hi going right
    for i,t in enumerate(toks): setp(T,p_hi-i,t)
V={}
for s in (1,2,3,4,5,6):
    T=W[:]; rnd=random.Random(s)
    for p in range(200,n):
        w=rnd.choices([4,6,8,10,12,16],[60,25,8,3,2,2])[0]; setp(T,p,'%d%s'%(w,rnd.choice('HL')))
    V['rnd%d'%s]=T
T=W[:]; [setp(T,p,'4H') for p in range(200,n)]; V['allH']=T
T=W[:]; [setp(T,p,'4L') for p in range(200,n)]; V['allL']=T
T=W[:]; [setp(T,p,'6H') for p in range(200,n)]; V['all6H']=T
T=W[:]; [setp(T,p,('20H' if p%2 else '4L')) for p in range(200,n)]; V['wide']=T
# bad shapes just left of the settled depth (185) : positions 199..186
bad={'e6noHL':'4L 4L 4L 6H 4H 4L 4L 4L 4L 6H 4H 4L 4L 4L','e6L':'4H 4L 6L 4H 4L 4L 4L 4H 4L 6L 4H 4L 4L 4L',
     'egap3':'4H 4L 6H 4H 4L 6H 4H 4L 6H 4H 4L 4L 4L 4L','e8':'4H 4L 8L 4H 4L 4L 4L 4H 4L 8H 4H 4L 4L 4L',
     'e4HH':'4H 4H 4H 4H 4H 6H 4H 4H 4H 4H 4H 4H 6H 4H','ewide':'4L 4L 30H 4L 4L 4L 4L 22L 4L 4L 4L 4L 4L 4L'}
for k,s in bad.items():
    T=W[:]; put(T,199,s.split()); V[k]=T
# bad shapes inside the zone (positions 110..97): transported to the reader?
ZP=52
for k in ("e6noHL","e6L","egap3","e8"):
    T=W[:]; put(T,ZP,bad[k].split()); V["z"+k[1:]]=T
# random content from position q to the left end of the cut (the zone cut short)
for q in (40,70,100,140):
    T=W[:]; rnd=random.Random(100+q)
    for p in range(q,n):
        w=rnd.choices([4,6,8,10,12,16],[60,25,8,3,2,2])[0]; T[n-1-p]='%d%s'%(w,rnd.choice('HL'))
    V['q%d'%q]=T
for k,T in V.items(): open('v_%s.txt'%k,'w').write(' '.join(T)+'\n')
print(' '.join(V))
