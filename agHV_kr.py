# agHV_kr.py (agent HV, 2027-01-02): joins agHV_trace U lines (root-level exits) with agGD_trace E lines (FY-1 error of
# every birth: root, sign, eb, 2nu', ..., sh).  Text only.  Reports
#  (a) K_r(obs) = m' - (2nu' - eb): how far above relative depth m' the exit's own error sits (AGHP HP-5 item 3);
#  (b) the GD-4 upper proxy Delta4_t = max_k (eb_(t-k-1) + 1 - sigma_(t,k) + k) + 12 (AGGD §4.2), the fossil-zone
#      classification t >= Delta4 with it, and the (Sep) gaps.
# usage: python3 agHV_kr.py UFILE TRACEFILE FROMROOT LAMSTAR
import sys, math, collections
U = [list(map(int, l.split()[1:12])) for l in open(sys.argv[1]) if l.startswith('U ')]
E = []
for l in open(sys.argv[2]):
    if l.startswith('E '):
        f = l.split(); E.append((int(f[1]), int(f[3]), int(f[4]), int(f[9])))
idx = {r: i for i, (r, _, _, _) in enumerate(E)}
r0 = int(sys.argv[3]); lam = int(sys.argv[4]); sep = math.ceil(lam / 3)
kr = []; nzero = [0]; nf = 0; last = None; gaps = []; n = 0; mind = None; tds = []
for seq, root, nb, eV, nu, A, kap, H, t, g, mp in U:
    if root < r0 or root not in idx: continue
    i = idx[root]; _, eb, nu2x2, sh = E[i]
    if eb > 0: kr.append((mp - (nu2x2 - eb), root, mp, eb, nu2x2))
    else: nzero[0] += 1
    best = -10**9; sig = 0
    for k in range(0, min(i, 400)):
        u = i - k - 1; best = max(best, E[u][1] + 1 - sig + k); sig += E[u][3]
    D4 = best + 12; n += 1; d = eV - max(D4, A + kap)
    if mind is None or d < mind[0]: mind = (d, root, D4, eV)
    if t < 0 or t >= D4:
        nf += 1; tds.append(t - D4)
        if last is not None: gaps.append((nb - last[0], root, last[1]))
        last = (nb, root)
kr.sort()
print(f"root exits {n} (E = 0 at {nzero[0]}); K_r(obs) = m' - (2nu' - eb): max {kr[-1]}, min {kr[0][0]}, quantiles 50/90/99/99.9%: {[kr[int(q*(len(kr)-1))][0] for q in (0.5,0.9,0.99,0.999)]}; top 5 {kr[-5:]}")
print(f"GD-4 proxy: fossil-zone exits {nf}; min delta4 {mind}; max (t - Delta4) at fossil exits {max(tds) if tds else None}")
if gaps: print(f"(Sep) with Lambda*={lam} under Delta4: need >= {sep}; min gap {min(gaps)}; gaps < {sep}: {sum(1 for x in gaps if x[0] < sep)} of {len(gaps)}")
