# text only (agent IC): from famH.json (agIC_famH1.py) keeps the U-prefix families with >= 2 run lengths and writes queries for agIC_visit (qH2.txt).
import json,collections
J=json.load(open('famH.json')); d=collections.defaultdict(list)
for m in J['members']: d[(m['X'],m['A'])].append(m)
multi=[(k,v) for k,v in d.items() if len(set(m['k'] for m in v))>1 and k[1]]
q=open('qH2.txt','w')
for i,((X,A),v) in enumerate(multi):
    q.write('t%d E 1 %s 0\nu%d E 1 0101%s 4\n'%(i,X,i,X))
    for j,m in enumerate(v): q.write('w%d_%d E 1 %s %d\n'%(i,j,m['IN'],len(A)))
json.dump([[X,A,[m for m in v]] for (X,A),v in multi],open('famH2.json','w'))
