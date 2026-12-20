# agent DC 2026-12-20: templates for agDC_gen (F08 zigzag + epoch end). DFA: states 2..8 = left context read leftward: L digits (1111|1010)* then the marker 1011 (state 8 = past the marker, anything); states 9..15 = right context read rightward: R digits (1101|1111)* then 010 then blank (state 1).
SPEC 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB
DFA 16
0 0 0
1 1 0
0 0 3
0 6 4
0 0 5
0 0 2
0 0 7
0 2 8
1 8 8
0 14 10
0 0 11
0 12 12
0 0 9
0 0 0
0 0 15
0 1 0
STOPSET L 8

T K
F C @2 | 0 1111 @9
T CHL
F B @2 | 1 0101 0101^n @9
T AL
F A @2 1111 0101 0101^n | @9
T RZT
F F @2 1111 0101^n 0 1 1111^m 0 1 0 | @9
INIT K START 1999284 AT
