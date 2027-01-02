# text only: settled depth vs first local defect on the real words and on the K300 control
import sys; sys.path.insert(0,'.'); sys.path.insert(0,'/home/bear/busybeaver')
from agID_an import analyse
from agHZ_load import w300,it300,real
from collections import Counter
w=w300(); it,E=it300(); r=real()
for lab,S in (('real',{a:r[a] for a in r if a>=12}),('K300',{a:(it[a][0],w[a]) for a in w if a in it})):
    for J in (3,6):
        R=analyse(S,J=J); c=Counter(); mins=[]
        for a,nz,D,F,Sd,sd in R:
            if Sd is None: continue
            c[max(-9,min(9,Sd-F))]+=1; mins.append(F)
        print(lab,'J',J,'S-F hist',sorted(c.items()),'min F',min(mins),'settled defects',sum(1 for x in R if x[5]))
