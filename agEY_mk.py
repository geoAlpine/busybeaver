# mk.py: regex -> minimal prefix DFA file (+ names = dead flag); dead state forced to be last.
import sys; sys.path.insert(0,'.'); from agEY_redfa import todfa, minimize, write
rx=sys.argv[1]; fn=sys.argv[2]
d,acc,dead=todfa(rx)
cls=[1 if x else 0 for x in dead]
nd,order,m,c=minimize(d,cls)
# move dead to last
deadc=[i for i,q in enumerate(order) if dead[q]]
n=len(nd)
if deadc:
    k=deadc[0]; perm=list(range(n)); perm.remove(k); perm.append(k); inv={o:i for i,o in enumerate(perm)}
    nd=[[inv[nd[o][0]],inv[nd[o][1]]] for o in perm]
    assert inv[0]==0
else:
    nd.append([n,n])
assert nd[0][0]==0, 'd(q0,0)!=q0'
write(fn,nd); print(len(nd),'states; dead =',len(nd)-1)
