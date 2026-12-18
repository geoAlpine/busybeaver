#!/usr/bin/env python3
"""agD_regex.py (agent D): the whole-tape regex with head tokens for candidate 4, built from named pieces.
Only strings are assembled here; tape_regex.py --cert turns the result into a certificate DFA.
    python3 agD_regex.py > REGEX.txt
"""
Z = "(1|01)*"                       # a stretch with no 00, ending in 1 (or empty)
Rn = "(0000(00000)*1)*"             # R zone, all gaps = 4 mod 5
Rd = Rn + "(000(00000)*1)?" + Rn    # at most one defect gap = 3 mod 5


def gap(res, minimum=0):
    """zeros whose count is = res (mod 5), at least `minimum`"""
    n = res
    while n < minimum: n += 5
    return "0" * n + "(00000)*"


# what may follow the zeros that are left in the current gap: a 1 then the R zone, or nothing (blank)
def tail(normal_res, defect_res):
    """remaining zeros = normal_res (mod 5) followed by 1 Rd, or = defect_res followed by 1 Rn, or blank"""
    return f"({gap(normal_res)}1{Rd}|{gap(defect_res)}1{Rn}|)"


def ones(minimum, parity):
    """1^n with n >= minimum and n = parity (mod 2)"""
    n = minimum + ((parity - minimum) % 2)
    return "1" * n + "(11)*"


def walk(head, parity, minimum):
    """1^i <head> 1^k with i + 1 + k = parity (mod 2) and >= minimum"""
    alts = []
    for i in range(minimum):
        alts.append("1" * i + head + ones(max(0, minimum - 1 - i), (parity - 1 - i) % 2))
    alts.append(ones(minimum, 0) + "(1)?" .replace("(1)?", "") + head)  # placeholder, replaced below
    alts.pop()
    for ip in (0, 1):   # i >= minimum with parity ip
        alts.append(ones(minimum, ip) + head + ones(0, (parity - 1 - ip) % 2))
    return "(" + "|".join(alts) + ")"


TC = f"({gap(0, 5)}1{Rd}|{gap(4)}1{Rn}|)"      # the run in front ends with C:  gap = 0 (or 4: creates the defect)
TE = f"({gap(4)}1{Rd}|{gap(3)}1{Rn}|)"         # the run in front ends with E:  gap = 4 (or 3: meets the defect)
TCn = f"({gap(0, 5)}1{Rn}|{gap(4)}1{Rn}|)"
TEn = f"({gap(4)}1{Rn}|{gap(3)}1{Rn}|)"

ODD = "1(11)*"
AP = f"({Z}0{ODD}|)"                 # what is left of a separator: an odd L-zone run (or the blank left end)
TR = None

parts = []
E = "((11)+)?"                        # the even leftmost run (or the blank left end) right of which the head works
AOF = f"(11)+(01(11)*)+0{ODD}"       # an odd L-zone run a' with at least one more run between it and the leftmost run
AON = f"(11)+0{ODD}"                  # an odd run a' right after the leftmost run (near the overflow: no defect)


def tails(R):
    TCx = f"({gap(0, 5)}1{R}|{gap(4)}1{Rn}|)"
    TEx = f"({gap(4)}1{R}|{gap(3)}1{Rn}|)"
    tlx = lambda nr, dr: f"({gap(nr)}1{R}|{gap(dr)}1{Rn}|)"
    return TCx, TEx, tlx


# forms whose separator has an odd run a' on its left
for AP, R in ((AOF, Rd), (AON, Rn)):
    TCx, TEx, tlx = tails(R)
    L = f"{AP}0"
    parts += [f"{L}(11)*<B1>1(11)*{TCx}", f"{L}1(11)*<B1>(11)*{TCx}",
              f"{L}(11)+<B1>(11)*{TEx}", f"{L}<B1>(11)+{TEx}", f"{L}1(11)*<B1>1(11)*{TEx}"]
    parts += [f"{AP}<B0>(11)+{TCx}", f"{AP}<B0>1(11)+{TEx}"]
    parts += [f"{AP}1<C1>1(11)*{TCx}", f"{AP}1<C1>(11)+{TEx}"]
    parts += [f"{AP}11(01)*<E1>1(11)*{TEx}", f"{AP}11(01)*<E1>(11)*{TCx}"]
    parts += [f"{AP}11(01)*0<C1>1(11)*{TCx}", f"{AP}11(01)*0<C1>(11)*{TEx}"]
    parts += [f"{AP}11(01)*0<C0>{tlx(4, 3)}", f"{AP}11(01)*<D0>1{tlx(4, 3)}"]

# forms at the even leftmost run (or the blank left end): no defect; sweeps of 2 or of >= 5 cells
TCx, TEx, tlx = tails(Rn)
parts += [f"{E}0{walk('<B1>', 0, 6)}{TCx}", f"{E}0{walk('<B1>', 1, 5)}{TEx}", f"(11)+0(<B1>1|1<B1>){gap(0, 5)}1{Rn}"]
parts += [f"{E}<B0>{ones(6, 0)}{TCx}", f"{E}<B0>{ones(5, 1)}{TEx}", f"(11)+<B0>11{gap(0, 5)}1{Rn}"]
parts += [f"{E}1<C1>{ones(5, 1)}{TCx}", f"{E}1<C1>{ones(4, 0)}{TEx}", f"(11)+1<C1>1{gap(0, 5)}1{Rn}"]
parts += [f"{E}11<E1>{ones(3, 1)}{TEx}", f"{E}11<E1>{ones(4, 0)}{TCx}", f"(11)+11<E1>{gap(0, 5)}1{Rn}",
          f"{E}1101<E1>{ones(1, 1)}{TEx}", f"{E}1101<E1>{ones(2, 0)}{TCx}",
          f"{E}11(01)(01)+<E1>1(11)*{TEx}", f"{E}11(01)(01)+<E1>(11)*{TCx}"]
parts += [f"{E}110<C1>{ones(3, 1)}{TCx}", f"{E}110<C1>{ones(2, 0)}{TEx}",
          f"{E}11(01)+0<C1>1(11)*{TCx}", f"{E}11(01)+0<C1>(11)*{TEx}"]
parts += [f"{E}11(01)(01)+0<C0>{tlx(4, 3)}", f"{E}11(01)(01)+<D0>1{tlx(4, 3)}",
          f"(11)+110<C0>{gap(4)}1{Rn}", f"(11)+11<D0>1{gap(4)}1{Rn}"]

# E chain, D erasing, D on the separator (block after the separator; a' odd on its left)
for AOX, RX in ((f"({AOF}|(11)+0{ones(5, 1)})", Rd), ("(11)+01", Rn), (f"(11)+0{ones(5, 1)}", Rn)):
    TCx, TEx, tlx = tails(RX)
    Y = lambda res, plus=False: f"{AOX}0(11111){'+' if plus else '*'}" + "1" * res
    parts += [f"{Y(1)}<E0>{tlx(3, 2)}", f"{Y(2)}<F0>{tlx(2, 1)}", f"{Y(3)}<A0>{tlx(1, 0)}", f"{Y(4)}<B0>{tlx(0, 4)}"]
    parts += [f"{Y(0, True)}<C1>{TEx}", f"{Y(0, True)}<C0>{tlx(4, 3)}"]
    for x in range(5):
        y = (4 - x) % 5
        parts.append(f"{AOX}0(11111)*{'1' * x}<D1>{'0' * y}(00000)*1{RX}")
    parts.append(f"{AOX}<D0>{gap(0, 5)}1{RX}")
print("|".join(f"({p})" for p in parts))
