#!/bin/bash
# agIC_build.sh (agent IC): rebuilds agIC_reader.rule and agIC_visits.rule from the traces (e_*.txt U-cut, c_*.txt cluster-cut) in this dir.
set -e
python3 agIC_fam1.py c_O?q.txt c_E?q.txt c_O?j.txt c_O?c.txt; ./vis < q1.txt > r1.txt; python3 agIC_fam2.py; python3 agIC_fam3.py
{ echo "# agIC_reader.rule (agent IC, 2027-01-02): agFR_tail.rule (agent FR, 26 rules ZC0_0..ZC12_1) verbatim below this header, then the IC additions";
  echo "# (FAM*, OUT*, M*, CH1, CH0, K*, BW, KC, MKC*, FAMH*, UR*, MU*). See AGIC_2027-01-02.md."; cat ~/busybeaver/agFR_tail.rule; grep -v "^SPEC" agIC_fam.rule; } > agIC_reader.rule
python3 agIC_fam4.py
python3 agIC_famH1.py e_R?.txt e_O?q.txt e_O?j.txt e_O?c.txt e_E?q.txt; ./vis < qH.txt > rH.txt; python3 agIC_famH2.py; ./vis < qH2.txt > rH2.txt; python3 agIC_famH3.py
python3 agIC_genv.py agIC_visits.rule e_O?q.txt e_E?q.txt e_O?j.txt e_O?c.txt e_*f?.txt e_R?.txt
