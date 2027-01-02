#!/bin/bash
# agHR_iter.sh K E wordfile nz a0 tag : truncated iteration (AGFV/AGFZ) with agHR_seg (HR lines), over the epoch-14 state s14.bin.
# Each epoch: cut to the last K tokens, write over the L-word of s14 with tail S_nz, run one epoch. Outputs: it_<tag>_<a>.txt.gz
# (full output of the epoch that starts with W_a), w_<tag>.txt (a, nz, word of W_{a+1}). Run it inside ONE runc.sh slot.
cd /tmp/claude-1000/s/446330069410/scratchpad/hr
K=$1; E=$2; w=$3; nz=$4; a=$5; tag=$6; cp $w cur_${tag}.txt
ulimit -v 1000000; ulimit -s unlimited
for e in $(seq 1 $E); do
  awk -v K=$K '{s=NF-K+1; if(s<1)s=1; for(i=s;i<=NF;i++) printf "%s ",$i; print ""}' cur_${tag}.txt > in_${tag}.txt
  HRWIDE=1 HR=1 HRSTEP=${HRSTEP:-10} FVW=1 FVMUT=in_${tag}.txt FVMUTK=$nz timeout 300 ./seg3 14 4000000000 0 0 0 x_${tag}.bin s14.bin > it_${tag}_$a.txt 2>&1
  line=$(grep -a "^FVW a=15 " it_${tag}_$a.txt)
  [ -z "$line" ] && { echo "a=$a NO-WORD"; break; }
  nz=$(echo "$line" | sed 's/.* nz=\([0-9]*\) .*/\1/'); echo "$line" | cut -d: -f2 > cur_${tag}.txt
  cp in_${tag}.txt in_${tag}_$a.txt
  echo "a=$((a+1)) nz=$nz $(cat cur_${tag}.txt)" >> w_${tag}.txt
  echo "$tag a=$a -> nz=$nz n=$(awk '{print NF}' cur_${tag}.txt) $(grep -a '^EPOCH' it_${tag}_$a.txt | grep -o 'cpu=[0-9.]*')"
  gzip -f it_${tag}_$a.txt
  a=$((a+1))
done
rm -f x_${tag}.bin
