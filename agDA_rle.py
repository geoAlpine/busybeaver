# agent DA 2026-12-20: summarises agDA_sim output only (no machine steps): time, state, head index, width, 1-run lengths between 0s
import sys,re
for line in sys.stdin:
    p=line.split()
    if len(p)<3: print(line.strip()); continue
    t=p[2]; h=t.index('['); s=t.replace('[','').replace(']','')
    # runs of 1 separated by 0
    runs=[len(x) for x in s.split('0')]
    # head position: count 
    print(p[0],p[1],h,len(s),' '.join(map(str,runs)))
