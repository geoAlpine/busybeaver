#!/bin/bash
# agIF_blk.sh (agent IF): the failure epoch (U O_1, d = 2) and the two block epochs after it (B1, B2) on the plain TM, visits of
# the U cut summarised per epoch (awk on agIC_trace output; no TM loop outside C).  B3 (1.4e13 steps) is out of reach.
S=/tmp/claude-1000/s/446330069410/scratchpad
cd $S/if
(ulimit -v 2000000; ulimit -s unlimited; FVW=1 FVDUMP=1 FVMUT=wb.txt FVMUTK=7 timeout 500 $S/runc.sh $S/ic/seg 17 4000000000 0 0 0 x_b.bin $S/ic/s14.bin > o_blk.txt 2>&1); rm -f x_b.bin
grep -a "^MUT" o_blk.txt > m_blk.txt
t0=$(sed 's/MUT t=\([0-9]*\) .*/\1/' m_blk.txt)
for a in 15 16 17 18; do grep -a "^EPOCH a=$a " o_blk.txt | sed 's/.* t=\([0-9]*\) .*/\1/'; done > tb.txt
len=$(python3 -c "import sys; t=[int(x) for x in open('tb.txt')]; print(t[2]-$t0)")
python3 -c "t=[int(x) for x in open('tb.txt')]; print(' '.join(str(x-$t0) for x in t))" > tb_rel.txt
all=$(awk '{s=0; for(i=1;i<=NF;i++) s+=int($i); print s}' wb.txt); u=$(( -1031 + all - 28 ))
echo "len=$len u=$u epochs(rel)=$(cat tb_rel.txt)"
EXT=1 timeout 590 $S/runc.sh ./tr $len $u < m_blk.txt | awk -v T="$(cat tb_rel.txt)" 'BEGIN{n=split(T,b," ")}
 /^SEG/{ split($4,x,"="); tin=x[2]+0; e=1; while(e<n && tin>=b[e]) e++; k=substr($5,4)">"substr($7,4); cnt[e" "k]++; split($3,y,"="); if(y[2]+0>mx[e]) mx[e]=y[2]+0; tot[e]++;
   if(substr($5,4)!="E" || substr($7,4)!="D") { if(ns[e]<40) { ns[e]++; lst[e]=lst[e]" "k"("y[2]")"} } }
 /^END/{print "END", $0 > "/dev/stderr"}
 END{ for(e=1;e<=n;e++){ printf "epoch %d: visits %d, max ext %d;", e, tot[e], mx[e]; for(q in cnt){ split(q,z," "); if(z[1]==e) printf " %s:%d", z[2], cnt[q]} printf "\n   non-E>D in order: %s\n", lst[e] } }'
