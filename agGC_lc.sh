#!/bin/bash
# agGC_lc.sh (agent GC): one epoch of F06's epoch map on each input word (accelerated simulator agGC_seg = agFZ_seg copy).
# usage: agGC_lc.sh infile > outfile ; infile lines: "<nz> <tok> <tok> ..." (tokens left to right, e.g. 4L 6H)
# output per line: "R <idx> nz=<nz'> curk=[..] esbad hv | <W_{a+1} tokens>"   (the whole file is meant to run inside ONE runc.sh)
cd /tmp/claude-1000/s/446330069410/scratchpad/gc
ulimit -v 1000000; ulimit -s unlimited
i=0
while read -r nz rest; do
  i=$((i+1)); echo "$rest" > in_lc.txt
  FVW=1 FVMUT=in_lc.txt FVMUTK=$nz timeout 600 ./seg 14 4000000000 0 0 0 x_lc.bin s14.bin > o_lc.txt 2>&1
  line=$(grep -a "^FVW a=15 " o_lc.txt | head -1)
  curk=$(grep -a '^FR EPOCH' o_lc.txt | head -1 | sed 's/.*curk://')
  hv=$(grep -ac 'HPRIME\|HALT\|VISIT-NOT\|BADCALL\|BADRET\|FR CONTENT' o_lc.txt)
  es=$(grep -a '^EPOCH a=15' o_lc.txt | sed 's/.*esbad=\([0-9]*\).*/\1/')
  nzo=$(echo "$line" | sed 's/.* nz=\([0-9]*\) .*/\1/')
  echo "R $i nz=$nzo curk=[$curk] esbad=$es hv=$hv | $(echo "$line" | cut -d: -f2)"
done < "$1"
rm -f x_lc.bin in_lc.txt o_lc.txt
