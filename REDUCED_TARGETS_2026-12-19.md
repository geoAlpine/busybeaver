# 縮約済み 459 台から「数が素直に動く」機械を選ぶ（2026-12-19、エージェント AB）

DeepMind の Lean リポジトリ（`google-deepmind/cryptids`、commit `b4d84c3`、Apache-2.0、読むだけ）は 515 台の holdout のうち
459 台を**縮約したが決めていない**（`TARGETS_2026-12-19.md` §1）。その 459 台を族と向こうのデータで分類し、
縮約の写像を読んで、止まる条件が「単純な不等式・偶奇・禁じられた短い語」で、写像がそれを保ちそうな機械を約 10 台並べた。

**No machine decided by this document. No label upgraded.** 縮約は決定ではない。下の不変量はどれも候補で `[OPEN]`。

---

## §0 入力と道具

入力（信用しないデータとして読んだ。ビルド・スクリプトは流していない。中の証明は検査していない）:

* 縮約の Lean ファイル: `BusyBeaver/BB6/Accelerations/{FixedArity,Odometer,Stack,Segmented,OneSidedWordStack,WordRun,Transducer}Reduction/`
  （各 `README.md` の表、`M_*.lean` と `M_*/Proof.lean` の定理の文）
* 決めた機械: `BusyBeaver/BB6/NonHalt/`・`BusyBeaver/BB6/Halt/` のファイル名と、各 README の「Lifts」表
* 難しさの記録: `BusyBeaver/BB6/Hardness.lean`（向こうの「core」30 類と BMO 11 の族）
* ブログのデータ: `BusyBeaver/BB6/blog/data/bb6_frontier.json`（族の名前・`collatz` 印・`log10Cum`）
* 族の定義: `BusyBeaver/Defs/Odometer.lean`（`HasOdometerReduction`）
* 515 台の表: `TARGETS_2026-12-19_515.tsv`（エージェント W）

道具（すべて C、`_build/` に置く。`nice -n 19`、2 コアまで）:

| ファイル | すること |
|---|---|
| `agAB_haltwin.c` | 止まる状態 X に入るたびに、ヘッドの左右 K マスの窓を集め、窓の種類と最後に新しい窓が出た歩を出す（459 台に 3·10⁸ 歩、K=5） |
| `agAB_rawchk.c` / `agAB_rawchk2.c` | 縮約の写像が出す配置の列が、実機の空白テープからの動きの部分列になっているかを確かめる（`rawchk2` は配置を生のテープで渡す一般版） |
| `agAB_seg1.c` | 縮約 T1（2 モード、§2.1）を彼らの定理の文から打ち直したもの。種 1・5 |
| `agAB_seg3.c` | 縮約 T3（3 モード、§2.2）。種 6・2・9。長い数え下げは一度に進める |
| `agAB_b4odo.c` | 縮約 B4（5 モードの 2 本のスタック、§2.3） |
| `agAB_odo.c` | 縮約 O（odometer と語、§2.4）。種 3・4・7・8 |
| `agAB_factor.c` | テープ全体の短い語の数を 1 歩ごとに数える（T1 で「111 はテープ全体では一時的に現れる」ことを見ただけ） |

集計は Python（C の出力と向こうの表を読むだけ。歩を回すループは無い）。459 台の表: `REDUCED_TARGETS_2026-12-19_459.tsv`。

---

## §1 459 台の分類 `[OBSERVED]`（ファイルと表を数えただけ）

### 1.1 縮約の族とブログの印

| 縮約（ディレクトリ） | 台数 | ブログの `collatz` 印 | README が「Potential cryptid」 | README が `IsValidAcceleration`（数の写像つき） | `Hardness.lean` に名前 |
|---|---:|---:|---:|---:|---:|
| Segmented | 182 | 16 | 76 | 0 | 0 |
| Stack | 140 | 14 | 0 | 7 | 22 |
| FixedArity | 48 | **48** | 0 | 47 | 17 |
| OneSidedWordStack | 32 | 6 | 29 | 0 | 0 |
| Odometer | 22 | 5 | 0 | 8 | 4 |
| WordRun | 22 | 0 | 22 | 0 | 0 |
| Transducer | 12 | 0 | 0 | 0 | 0 |
| Segmented+WordRun | 1 | 0 | 1 | 0 | 0 |
| **計** | **459** | **89** | **128** | **62** | **43** |

* Segmented のうち 106 台は README の表に行が無い（表は 100 行、ファイルは 182 台）。
* ブログの族: Segmented Multi-Region Half-Tape 231（Segmented 181・Stack 50）、Bidirectional Multi-Bit Word-Stack Transducer 67
  （OneSided 32・WordRun 22・Transducer 12・Seg+WR 1）、Interleaved Multi-Separator Pair-Stack 39、Unary-Binary Bounded Stack Counter 31
  （Stack 24・Odometer 6・FixedArity 1）、Single-Base Exponential Cascade 15、Mixed-Radix & Base-2 Odometer-Word 15、Halving Tower 14、
  ほか（Space Needle 8、Tetrational Hydra-Reset 8、Quadratic/Exponential Stack-Ladder 8、Hydra/Antihydra 7、Lucy's Moonlight 6、
  2nd-Order Stride-k 6、Counter6 3）。
* **FixedArity の 48 台はすべてブログで Collatz 印**。README の例（Antihydra、Space Needle、`1RB0LE_0RC1RC_...` の 3 進の評価 `A(a,3j+r,m)`）も
  剰余で枝分かれする写像で、指示の「Collatz 的」に当たる。向こうの `Hardness.lean` は FixedArity の 17 台を「core」とし、
  「shield full」は `1RB0LE_0RC1RC_0RD1LA_1LD0LA_1LF1LC_---0LA` の 1 台だけ（756/756 回の観測で奇数、証明は無い。双子 `..._---1LC` は
  「proof work continues」と書かれ、向こうが作業中）。
* Odometer の 15 台は BMO 11 と同じ型の混合基数 odometer で、そのうち 12 類は `Hardness.lean` が「同じ odometer」として hard に数えている。

### 1.2 決めた「兄弟」との距離（遷移の数、状態の付け替えと左右反転を許す）

向こうが決めた 277 台（NonHalt 210・Halt 67。`NonHalt/`・`Halt/` のファイルと README の Lifts）のうち最も近いものとの距離:

| 縮約 | 距離 1 で非停止が証明済み | 距離 1 で停止 | 距離 2 で停止 | 距離 2 で非停止 | 距離 3 | 4 以上 |
|---|---:|---:|---:|---:|---:|---:|
| Segmented | **5** | 3 | 8 | 0 | 1 | 165 |
| Odometer | **4** | 1 | 1 | 0 | 1 | 15 |
| Stack | 0 | 2 | 5 | 0 | 4 | 129 |
| WordRun | 0 | 0 | 0 | 1（有望 3 の兄弟、除外） | 1 | 20 |
| その他 | 0 | 0 | 0 | 0 | 0 | 92 |

距離 1 の非停止の兄弟は、**遷移 1 つだけ違う機械について向こうが Lean で非停止を閉じた**ということで、同じ型の不変量が届く見込みの印として使った。

### 1.3 止まる状態に入るときの窓（`agAB_haltwin`、3·10⁸ 歩、K=5）

| 縮約 | 窓が 0.1% の時刻までに出尽くす | 10% までに出尽くす | 増え続ける |
|---|---:|---:|---:|
| FixedArity | 44 | 1 | 3 |
| Stack | 81 | 37 | 22 |
| Segmented | 90 | 58 | 34 |
| OneSidedWordStack | 11 | 12 | 9 |
| Odometer | 6 | 6 | 10 |
| WordRun | 7 | 11 | 4 |
| Transducer | 12 | 0 | 0 |
| Seg+WR | 1 | 0 | 0 |

459 台とも 3·10⁸ 歩で止まらず・あふれず。窓が早く出尽くすのは局所的な不変量の手掛かりにすぎない（FixedArity の Collatz 型でもほとんど出尽くす）ので、
並べ替えの主な根拠にはしなかった。

---

## §2 読んだ縮約の写像

選び方: (a) §1.2 で距離 1 に非停止の兄弟がある 9 台（有望 3 の兄弟は除く）と、(b) Stack の「Unary-Binary Bounded Stack Counter」のうち
止まる腕を向こうがすでに 1 本まで減らしている双子 2 台。FixedArity と BMO 型の odometer は §1.1 の理由で Collatz 的として下げた。
**9 台は実は 3 種類の写像にまとまる**: 向こうのファイルの定理の文を、機械の名前を消して突き合わせると、同じ文が別の種（出発点）・別の状態の名前で書かれている。

写像は彼らの定理の文から C に打ち直し、実機と照合した（「照合」= 写像の出す配置の列が、実機の空白テープからの動きの部分列であること）。

### 2.1 T1（2 モード、片側が任意の語）— 種 1・5

出典: `SegmentedReduction/M_1RB0LC_1RC0RC_1LD0RB_1LA0LE_1LD1LF_1LDHHH/Proof.lean`（種 1）、
`SegmentedReduction/M_1RB0RE_1LC0RD_1LD0LD_1RA0LC_1RA1RF_1RAHHH/Proof.lean`（種 5、左右を反転した同じ文）。

左の数 z は `0^z 1`（ヘッドから外へ。つまり左は任意の 2 進語）、右の数 c は `(10)^c 1`。モード CR（右を読む）と DL（左を読む）。

```
CR(L, [])        -> DL(L, [0])          CR(L, [0])         -> DL(L, [1])
CR(L, 0::c::R)   -> CR(↑↑(1^c L), R)    CR(L, (d+1)::R)    -> CR(0 :: ↑L, d::R)      (↑ = 先頭の数に +1, 1^c = 1 を c 個積む)
DL([], R)        -> CR([1], R)          DL((z+2)::L, R)    -> CR(1::z::L, R)
DL([0], R) -> DL([], R+)   DL([0,0], R) -> DL([], 0::R+)   DL(0::0::(z+1)::L, R) -> DL(z::L, 0::R+)   DL(0::(z+1)::L, R) -> DL(z::L, R+)
DL([1], R) -> DL([], 1::R)  DL(1::0::L, []) -> DL(0::↑L, [1])  DL(1::0::L, c::R) -> CR(↑↑(1^c (0::↑L)), R)  DL(1::(z+1)::L, R) -> DL(z::L, 1::R)
止まる: DL(0::0::0::_, R)        出発: 種 1 = CR([0,0], [])、種 5 = CR([1], [])（R+ = 右の先頭に +1、空なら [0]）
```

照合: 種 1 は 3000 配置（実機 10,630 歩まで）、種 5 は 3000 配置（10,509 歩まで）、**食い違い 0** `[OBSERVED]`。

### 2.2 T3（3 モード、片側が任意の語）— 種 6・2・9

出典: `SegmentedReduction/M_1RB0RE_1LC1RA_1LD0LC_0RE0LA_1RA1RF_0RAHHH.lean`（種 6）、
`SegmentedReduction/M_1RB0RA_0LC0RE_1LE1LD_0LEHHH_1LF0LC_1RA1LE.lean`（種 2、左右反転）、
`SegmentedReduction/M_1RB1RF_1RC0RA_1LD1RB_1LE0LD_0RA0LB_0RBHHH.lean`（種 9）。3 ファイルの `step_mCL_*`・`step_mAR_*`・`step_mA0_*` の文は同一。

左の項 (d,f) は `1^(d+1) 0`、(k,t) は `1^(2k+1) 00`。右の数 z は `0^z 1`（右は任意の 2 進語）。モード CL・AR・A0（A0 は左にもう 1 つ 0）。

```
CL: L=[] と R=0::_ -> 止まる;  (d+1,f)::L -> (d,f)::L と R の先頭 +1;  (k+1,t)::L -> (k,t)::L と R の先頭 +2;
    (0,f)::(0,f)::L -> CL(L, 1::0::R+);  (0,f)::(0,t)::L -> CL((0,f)::L, 0::0::R+);  (0,f)::(d+2,f) / (0,f)::(k+1,t) / (0,f)::(1,f) -> AR(...);
    (0,t)::L -> A0((0,f)::L, R);  [(0,f)] -> A0;  [] で R=[] / R=(z+1)::_ -> A0([(0,f)], ...)
AR: R=1::R' -> AR(↑↑L, R');  R=(z+2)::R' -> CL(L, 1::z::R');  R=0::(z+1)::R' -> AR((0,f)::L, z::R');  R=0::0::(z+1)::R' -> A0((0,f)::L, z::R');  R=[] -> CL(L,[1])
A0: AR と同じ形で (0,f) の代わりに (0,t) を積む;  R=1::R' -> AR((1,f)::L, R');  R=(z+2)::R' -> CL((0,f)::L, 0::z::R')
止まる: AR か A0 で R=0::0::0::_（右の語が 111 で始まる）、または CL で L=[] かつ R の先頭が 0
出発: 種 6 = CL([(0,f)], [0])、種 2 = CL([(0,f),(0,f)], [0])、種 9 = AR([(0,f)], [])
```

照合: 種 6・2・9 とも 3000 配置、**食い違い 0**（種 6 は数え下げを一度に進める版でも 3000 配置、食い違い 0）`[OBSERVED]`。

### 2.3 B4（5 モード、2 本の数のスタック）— Base-4 Separator Odometer の双子

出典: `StackReduction/M_1RB1LF_0RC1RC_1LD0RD_0LE0LA_1RA0LB_HHH1LD.lean`（双子 `M_1RB1LE_1RC1LF_0RD1RD_1LE0RE_0LA0LB_HHH1LE.lean`）。
数 x は `1^(x+1)`、区切りは 0 が 1 つ。`rule_A_*`〜`rule_E_*` の 30 本（例: `C(3k+2::L, R) -> D(L, 1^(k+1) ++ R+)`、`D(3k::L, d::R) -> D(L, 1^k ++ 0::d::R)`）。
向こうの `Inv0`（1 歩で閉じる、証明つき）が C と E の止まる腕と 11 本の空の枝を消し、**残る止まる腕は `rule_D_mod2`: D で L の先頭 ≡ 2 (mod 3) かつ R が空でない**だけ。
ファイル頭の文書は「4^(m+1) 回の掃引の era 写像 `[a_0,...,a_m] -> [a_0-9, a_1-24, ..., a_m-6·4^m, 6·4^(m+1)+3]`（`odom_full_cycle_buffered`）」と書くが、
**その名前の定理はファイルに無い**（文書の中だけ）。

照合: 30,000 配置（実機 232,865 歩まで）、**食い違い 0** `[OBSERVED]`。双子は実機の窓（§1.3）だけで、写像の照合はしていない。

### 2.4 O（odometer と語）— 種 3・4・7・8。**縮約が軌道を覆っていない**

出典: `OdometerReduction/M_1RB0RA_1RC0RC_1LD0LE_1RA1LC_1LC0LF_0LCHHH/Proof.lean`（種 3）、`.../M_1RB0RB_1LC0LE_1RD1LB_1RA0RD_1LB0LF_0LBHHH/Proof.lean`（種 4）、
`.../M_1RB0RE_1LC1RA_1LD0LC_1LA0LA_1RA0RF_0RAHHH/Proof.lean`（種 7）、`.../M_1RB0RF_1RC0RA_1LD1RB_1LE0LD_1LB0LB_0RBHHH/Proof.lean`（種 8）。4 ファイルの規則の文は同一。

```
記号 L0 = 1011, L1 = 1010, L2 = 11（cap: L0 -> 2c+1, L1 -> 2c, L2 -> ⌊c/2⌋）
R(l, 0w) -> L(l, 1w)    R(l, 10w) -> R(L2·l, w)    R(l, 1100w) -> R(L0·l, w)
L(L0·l, w) -> R(L1·l, w)    L(L1·l, w) -> L(l, 1100w)    L(L2·l, w) -> L(l, 00w)    L([], w) -> R([], 110w)
```

`HasOdometerReduction`（`BusyBeaver/Defs/Odometer.lean`）の閉包の条項は、語 w が「`w.head = 0` または（`w[1] = 0` かつ（`w[2] = 0` または `w[3] = 0`））」を満たすときだけを言う。
`11` で始まる語（`1100` は push の規則で別に扱う）は族の外。

**観察 `[OBSERVED]`:** 実機の軌道はこの条件を破る。種 4・7 は**向こうが書いた出発の配置そのもの**が w = `11010001`（`1101` で始まる）、
種 3 は 34 番目（odometer が空になって `110` を前に足した直後）、種 8 は 23 番目に w が `1101` で始まり、その後も実機は止まらない
（照合: 種 3 は 34 配置、種 8 は 23 配置まで食い違い 0、その次は写像の外）。
つまり**この 4 台の odometer 縮約は条件つきの主張で、軌道全体を縮約していない**。ここでは兄弟の証明（距離 1、遷移 1 つ違い）だけを手掛かりとして残した。

---

## §3 候補の並び（11 台）

並びは見立て。どれも `[OPEN]`。「C での確かめ」はすべて `[OBSERVED]`（その長さの軌道で成り立っただけで、証明ではない）。

| 順 | 機械 | 族 | 写像（1 行） | 止まる条件 | 候補の不変量 | C での確かめ |
|---:|---|---|---|---|---|---|
| 1 | `1RB0LC_1RC0RC_1LD0RB_1LA0LE_1LD1LF_1LD---` | Segmented（T1 種 1） | 左 = 任意の語（数 z ↔ `0^z 1`）、右 = `(10)^c 1` の数。CR が右の数を 1 ずつ左へ `01` として運び、DL が左を読み戻して右を増やす（§2.1） | DL で左の 3 桁が 0,0,0（左の語がヘッドの隣で `111`） | **左のスタックに 0 の桁が 3 つ続かない**（左の語に `111` が無い）。0 の桁を積む規則は CR(d+1) と DL(1::0) だけで、どちらも積む前に下の桁を ↑ する | 2·10⁹ マクロ歩・DL 1.25·10⁹ 回: 先頭の 0 の連なりは最大 2（2 は 115,129 回、3 は 0 回）。2²⁰ 歩ごと 1908 回の全体の検査で最長 2。照合 3000 配置・食い違い 0。兄弟 `NonHalt/M_1RB0LE_1RC0RC_1LD0RB_1LA0LE_1LD1LF_1LDHHH.lean`（A1 が 0LE、`Counter.does_not_halt_of_conj_stem` で別の機械の証明へ写す） |
| 2 | `1RB0RE_1LC0RD_1LD0LD_1RA0LC_1RA1RF_1RA---` | Segmented（T1 種 5） | 1 と同じ写像を左右反転、出発 CR([1],[]) | 1 と同じ（反転） | 1 と同じ | 2·10⁹ マクロ歩・DL 1.25·10⁹ 回: 先頭の連なり最大 2（116,805 回）、全体では最長 1。照合 3000・食い違い 0。兄弟 `NonHalt/M_1RB0RE_1LC0RE_1LD0LD_1RA0LC_1RA1RF_1RAHHH.lean`（B1 が 0RE） |
| 3 | `1RB0RE_1LC1RA_1LD0LC_0RE0LA_1RA1RF_0RA---` | Segmented（T3 種 6） | 右 = 任意の語（z ↔ `0^z 1`）、左 = `1^(d+1)0` と `1^(2k+1)00` の項。CL が左の項を数え下げて右の先頭へ足し、AR/A0 が右の語を読んで左へ積む（§2.2） | (i) AR/A0 で右の語が `111` で始まる、(ii) CL で左が空かつ右の先頭の数が 0 | (a) **右の語は先頭以外に 0 の桁を 2 つ続けない**、(b) **CL で左が空になるとき右の先頭の数は 1** | 10⁹ マクロ歩・AR/A0 6.0·10⁸ 回: 先頭の 0 の連なり ≤ 2（2 は 206 回）。全体の検査で最長 1。CL で左が空: 10 回、10 回とも右の先頭 = 1。照合 3000・食い違い 0。兄弟 `NonHalt/M_1RB0RE_1LC1RA_1LD0LC_1LA0LA_1RA1RF_0RAHHH.lean`（D0 が 1LA、271 行） |
| 4 | `1RB0RA_0LC0RE_1LE1LD_0LE---_1LF0LC_1RA1LE` | Segmented（T3 種 2、反転） | 3 と同じ写像、出発 CL([(0,f),(0,f)],[0]) | 3 と同じ | 3 と同じ | 10⁹ マクロ歩: 先頭 ≤ 2（153 回）、全体で最長 1、CL で左が空 6 回とも右の先頭 = 1。照合 3000・食い違い 0。兄弟 `NonHalt/M_1RB0RA_1RC0RD_1LD1LE_1LF0LC_0LDHHH_1RA1LD.lean`（273 行） |
| 5 | `1RB1RF_1RC0RA_1LD1RB_1LE0LD_0RA0LB_0RB---` | Segmented（T3 種 9） | 3 と同じ写像、出発 AR([(0,f)],[]) | 3 と同じ | 3 と同じ | 10⁹ マクロ歩: 先頭 ≤ 2（214 回）、全体で最長 1、CL で左が空 8 回とも右の先頭 = 1。照合 3000・食い違い 0。兄弟 `NonHalt/M_1RB1RF_1RC0RA_1LD1RB_1LE0LD_1RB0LB_0RBHHH.lean`（E0 が 1RB、937 行） |
| 6 | `1RB1LF_0RC1RC_1LD0RD_0LE0LA_1RA0LB_---1LD` | Stack（B4） | 5 モード・2 本の数のスタック。右は 1 の並びを区切り {0, 2, 0 2, 3} で分けた数え上げ（§2.3） | D で左の先頭 ≡ 2 (mod 3) かつ右が空でない（向こうの `Inv0` で残る唯一の腕） | **D（右が空でない）で左の先頭 a は a mod 3 ∈ {0,1}、左の残りはすべて 3 の倍数**（向こうの `NoZeroZero` を D まで延ばした形） | 5·10⁹ マクロ歩: D（左右とも空でない）で先頭の剰余 0 が 121,277 回、1 が 113 回、**2 が 0 回**。照合 30,000・食い違い 0。ただし右の数え上げの列は不規則（例 `1^7683 0 1^6626 2 1^291 2 …`）で、era 写像は文書だけ |
| 7 | `1RB1LE_1RC1LF_0RD1RD_1LE0RE_0LA0LB_---1LE` | Stack（B4 の双子） | 6 と同じと向こうは書く（「Mirrored twin」）。純粋な反転ではなく遷移 1 つ違い（我々の計算） | 6 と同じ | 6 と同じ | 写像は照合していない。窓: 止まる状態 F に 3.7·10⁷ 回入り、窓 22 種、最後の新しい窓は 1.9·10⁶ 歩（6 は 20 種、2.0·10⁶ 歩） |
| 8 | `1RB0RA_1RC0RC_1LD0LE_1RA1LC_1LC0LF_0LC---` | Odometer（O 種 3） | §2.4 の 7 本。ただし w が `1101` で始まる枝は写像に無い | 写像の外（実機で F が 1 を読む） | 語 w の言語（`1100`・`00`・`110`・`1` から作られる語）を `1101` 枝も含めて閉じること。まず縮約を完成させる必要がある | 写像は 34 配置まで食い違い 0、34 番目で写像の外へ。窓 7 種、F に 57 回入る。兄弟 `NonHalt/M_1RB0RA_1RC0RC_1LD0LE_1RA1LC_1LC1LF_0LCHHH.lean`（E1 が 1LF、1599 行） |
| 9 | `1RB0RF_1RC0RA_1LD1RB_1LE0LD_1LB0LB_0RB---` | Odometer（O 種 8） | 8 と同じ写像（反転） | 8 と同じ | 8 と同じ | 23 配置まで食い違い 0。兄弟 `NonHalt/M_1RB1RF_1RC0RA_1LD1RB_1LE0LD_1LB0LB_0RBHHH.lean`（A1 が 1RF、920 行。5 番の兄弟とも距離 1） |
| 10 | `1RB0RE_1LC1RA_1LD0LC_1LA0LA_1RA0RF_0RA---` | Odometer（O 種 7） | 8 と同じ写像（反転） | 8 と同じ | 8 と同じ | 出発の配置から写像の外。兄弟は 3 番と同じ `NonHalt/M_1RB0RE_1LC1RA_1LD0LC_1LA0LA_1RA1RF_0RAHHH.lean`（E1 が 1RF） |
| 11 | `1RB0RB_1LC0LE_1RD1LB_1RA0RD_1LB0LF_0LB---` | Odometer（O 種 4） | 8 と同じ写像 | 8 と同じ | 8 と同じ | 出発の配置から写像の外。兄弟 `NonHalt/M_1RB0RB_1LC0LE_1RD1LB_1RA0RD_1LB1LF_0LBHHH.lean`（E1 が 1LF、271 行） |

どの機械も、向こうの `Hardness.lean` の core と BMO 11 の族に入っていない。我々のリポジトリの文書にも出てこない（grep）。
C1・C3・C4・有望 5・`TARGETS_2026-12-19.md` の 1〜11 は含まない（1〜11 はすべて縮約の無い 41 台の側）。

### 3.1 なぜ証明が届きそうか（見立て）

* **T1・T3（1〜5 番）**: 止まる条件が「任意の語の側に短い語 `111` が現れる」（と T3 では「左が空のとき右の先頭が 0」）という**局所的な形**で、
  写像は語の側を数個の決まった語（`01`、`1`、`0`）でしか書き足さない。候補の不変量は「その側の語の言語」で、正規言語の形で書ける見込みがある。
  10⁹ マクロ歩で、連なりは先頭でも 2 を越えず、全体では 1〜2。T3 の境界の出来事は 24 回すべて右の先頭が 1 で、剰余の当たり外れではなく**決まった値**に見える。
  さらに、遷移 1 つ違いの兄弟を向こうが Lean で閉じている（ただし兄弟の証明は自動生成の語の計算で、不変量を読み取るのは簡単ではない）。
* **B4（6・7 番）**: 止まる腕は 1 本で、条件は mod 3 の剰余。写像の引き算（-9, -24, …, -6·4^m）と新しい数（6·4^(m+1)+3）はすべて 3 の倍数なので、
  era 写像が本当なら剰余は保たれる。ただし era 写像は向こうのファイルで証明されておらず、右の区切りの列は我々の 5·10⁹ マクロ歩では規則的に見えない。
* **O（8〜11 番）**: 縮約が軌道を覆っていないので、写像だけからは何も言えない。兄弟の証明が距離 1 にある、ということだけが根拠。

### 3.2 下げたもの

* FixedArity 48 台: 全台ブログの Collatz 印、写像は剰余で枝分かれ（§1.1）。唯一の「shield full」の 1 台は向こうが作業中と書いている。
* BMO 11 型の odometer と Halving Tower: `Hardness.lean` の core（POW・RES の引き金）。
* WordRun 22 台: 有望 1・3・4 と同じ「自分の桁を読む桁の列」（`DEEPMIND_COMPARE_2026-12-19.md`）。
* OneSidedWordStack 29 台・Segmented の 76 台は README が「Potential cryptid」と書く。上の 1〜5 番のうち T3 の 3 台（3〜5 番）もその表で「Potential cryptid（≤ 3-region segmented tape schema）」と書かれている。T1 の 2 台（1・2 番）は表に行が無い。

---

## §4 確かでないこと `[OPEN]`

* 写像は向こうの**定理の文**を打ち直したもので、Lean の証明は検査していない。照合は最初の 3000（B4 は 30,000）配置だけ。
* 候補の不変量は帰納的な形になっていない。T1 では「0 の桁が 2 つ続く」配置が実際に現れる（DL の先頭で 115,129 回）ので、
  「3 つ続かない」を閉じるには、2 つ続くときにその下の桁が正であることを言う強めの形が要る。T3 の (b) は 24 回の観測だけ。
* T3 の 10⁹ マクロ歩は、右の `1` の桁を 1 つずつ処理するので、左が空になる出来事は種 6 では 435,931 マクロ歩より後に一度も起きていない。
  先へ進むには右の連なりを一度に処理する加速が要る。
* T1・T3 の機械のシートの型は「Skelet 1-like Class 2」「Shift-overflow counter」。後者は C1・C3・C4 と同じ型名で、W は flat の shift-overflow counter を下げている。
  我々の写像の上では語の側の連なりが短いままだが、数の側が「自分の桁を読む列」になっていないかはまだ見ていない。
* O の 4 台について、`HasOdometerReduction` の条件が軌道で破れるという観察は、我々の打ち直しと照合による。向こうの別の補題がその枝を扱っている可能性は、
  ファイルの定理の一覧（`step_R_*`・`step_L_*`・`step_R_partition`・`step_R_closed`）を見た範囲では無い。
* §1.2 の距離は遷移表の上の数。距離 1 の兄弟は軌道がまったく違うことがある（違う遷移が使われる限り）。
* §1.3 の窓は K=5 の局所の窓で、Collatz 型でも出尽くす。分類の補助にしかならない。

No machine decided
