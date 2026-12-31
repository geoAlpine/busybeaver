# text only: for REPORT lines with exit=X (upper left exit in A), emit the 15 left-merge continuations as keys
import sys
RN=["1011","101100","101111","10110000","10110011","10111100","10111111","1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"]
seen=set()
for l in open(sys.argv[1]):
    if 'exit=X' not in l: continue
    k=l.split('| ')[1].split()
    assert k[0]=='U'
    for r in RN:
        key=(k[0],k[1],str(int(k[2])+len(r)),r+k[3],k[4])
        if key in seen: continue
        seen.add(key); print(*key,'?','0')
