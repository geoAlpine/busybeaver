# google-deepmind/cryptids と有望 1・3・4 の突き合わせ（2026-12-19）

**No machine decided by this document. No label upgraded.** 有望 1・3・4 はどれも `[OPEN]` のまま。

## 0. 出典と読み方

* リポジトリ: `https://github.com/google-deepmind/cryptids`、浅い clone の HEAD
  `b4d84c3c5a9561a5b5eaac611262014a367e8446`（2026-12-13）。
* ライセンス: **Apache License 2.0**（`LICENSE`。各ファイルの頭に `Copyright (c) 2026 Google LLC ... Released under Apache 2.0`）。
  ここでは短い定理の文と定義の名前だけを引く。コードの写しはしない。
* 読んだだけで、ビルド・スクリプトは流していない（Lean の検査が通るかは我々は確かめていない）。
  彼らの CI は `comparator/busy_beaver.json` に 3 台の `has_word_run_reduction` を載せている（許す公理は
  `propext`・`Classical.choice`・`Quot.sound`。README の「Classical」の段）。3 台のファイルに `sorry`・`axiom`・`admit`・
  `native_decide` は無い（grep で確かめた）。`BusyBeaverChallenge.lean` にある `:= by sorry` は「問いの文」の置き場で、
  証明は下の各ファイル。
* 3 台とも README（`BusyBeaver/BB6/Accelerations/WordRunReduction/README.md`）の表で
  **「Potential cryptid」・Proved Properties = `HasWordRunReduction`** で、`IsNotHalt` も `IsHalt` も無い。
  **向こうも決めていない。** `IsWordRunCryptid` は `BusyBeaver.lean` の文書の列挙に名前があるだけで、定義・使用は見当たらない。

| 我々 | 機械 | 向こうのファイル（`BusyBeaver/BB6/Accelerations/WordRunReduction/`） |
|---|---|---|
| 有望 1 | `1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---` | `M_..._1RCHHH.lean`（7190 行）。仲間 `_0LCHHH.lean`（6253 行）・`_0RBHHH.lean`（7190 行）も同じ証明 |
| 有望 3 | `1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB` | `M_1RB1LC_0RC0RB_1LD0LA_1LEHHH_1LF0LA_1LA0LB.lean`（3864 行） |
| 有望 4 | `1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---` | `M_1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RAHHH.lean`（4183 行） |

共通の定義は `BusyBeaver/Defs/WordRun.lean`、共通の補題は `WordRunReduction/Common.lean`。

## 1. `HasWordRunReduction` が言うこと（3 台に共通）

`theorem has_word_run_reduction : HasWordRunReduction target`。中身（`Defs/WordRun.lean` の `def HasWordRunReduction`）は、
ある有限の Mode・左右の語の集合（各 ≤ 8 個・語長 ≤ 8）・`ValidState`・`evalCfg`・計算できる `stepMacro : S → Option S` があって:

1. **閉じている:** `ValidState s` で `stepMacro s = some s'` なら `ValidState s'` で、機械は `evalCfg s` から `evalCfg s'` へ
   n ≥ 1 歩で着く（`ReachesIn M n`）。
2. **止まる所:** `ValidState s` で `stepMacro s = none` なら、機械は 1〜32 歩で止まる。
3. **入口:** 空白テープから `evalCfg s₀` に着き、`ValidState s₀`。
4. そのほか「ずるくない」ための条件: 左右の半テープの族が prefix 位相で nowhere dense（`IsNowhereDenseFamily`）、
   各 Mode・語が実際の軌道で 2048 マクロ歩以内に現れる、軌道で長い run が丸ごと消費される、など。

**帰結:** 機械が止まる ⇔ `s₀` からの `stepMacro` の軌道が `none` に当たる。**非停止はどこにも主張していない。**
これは「機械を忘れて、語の run の 2 本のスタックの書き換え系だけ見ればよい」という完全な還元で、
**軌道のどの時刻も（溢れ・組み替え・ずれの最中も）族の外に出ない**ことが Lean で示されている。

## 2. 有望 4（`1RB0RF_1RC1LB_...`）

**向こう。** Mode 5 個（`A0, C, DL, BL, C1`）、左の語 `10, 11, 11111, 010, 011`、右の語 `00000, 10000, 11, 0000`。
左は `bit b = if b then 11 else 10` の 2 進（`data`）、右は `rblock b = 10000 / 00000` の 2 進（`rdata`）。
ファイルの §1 は「Binary Counter Primitives」で、`valB`（値）・`remB`（2^len − 1 − 値、つまり残りの増やし数）・`incB`・`iterInc`。
`ValidState` は Mode ごとの存在命題で、**算術の不等式**を含む。例:
* `DL`: `valB z + remB w < 2 ^ (w.length + 1)`
* `C`（ずれの枠と読める枝）: `z.length + 1 ≤ w.length ∧ 2 ^ z.length ≤ remB w`
* `C1`: `ValidC1Tail`（`2 ^ (d+1) − 2 ≤ rem_w` などの段ごとの見積もり）

`stepMacro` は `iterInc (2 ^ (k+1) − 1) w` のような**閉じた式の跳び**を持ち、乱れの連なりを `resolveA1`・`resolvePad3`・
`resolveC1R0`（燃料つきの再帰）で一度に解く。`resolveC1R0` には「`z3` が空・`w` が全部 0・`d = w.length`」という特別の枝があり、
`A0` の Mode で右が `(R2, _) :: _` なら `none`（= 止まる）。

**我々（`CAND4_REDUCTION_2026-12-18.md`）。** 周の規則 5+5 本（rule_check、RULES OK 16）、命題 A（N/S の形の網羅）・B（T −1 / U +1）、
epoch の写像、(I) bitlen(U_s) ≤ bitlen(T_s) から d ≤ j−1、そして
**定理（条件つき）: 1305 歩のあと、どの epoch でも U_end に偶数の桁があれば止まらない。**

**比べ。**
* **(I) と彼らの不等式は同じ種類の不変量。** 我々の T（残りの周の数）は彼らの `remB w`、U は `valB z` に当たり、
  `valB z + remB w < 2^(len+1)` は我々の「U_end = U_s + T_s < 2^j」とほぼ同じ形。**向こうはこれを Lean で、すべての場合について示している**
  （我々は命題 A・B と §4 を手の論証＋査読 L、規則は rule_check）。
* **向こうのほうが完全。** 我々の (x1)（ずれの溢れ）と (x2)（乱れが右端から出る）は「模型の外」で、§5 では合成テープで
  止まる例（D=(3)）と止まらない例（D=(1)）があり `[OPEN]` だった。向こうの族は閉じているので、**すべて奇数の桁の後の動き
  （2 重のずれを含む）も `stepMacro` の中に式で入っている**はず（Mode `A0` と `resolveA1`、`resolveC1R0` の特別の枝がそれに当たると
  読めるが、我々の N/S との対応は **推測で、まだ確かめていない**）。
* **我々の定理は彼らの結果からは「出せる」が、彼らは書いていない。** 我々の条件つき定理は、彼らの還元に我々の epoch の算術を
  重ねれば導けるはずの主張で、彼らの定理と同値ではなく、**被覆では弱い（条件つき）・表現では強い（ただ 1 つの数の性質
  「U_end に偶数の桁がある」に絞っている）**。逆に彼らの「止まる ⇔ 軌道が `A0` の `R2` に当たる」は我々には無い。
* 向こうに無くて我々にあるもの: epoch の写像（U_s' = (U_end >> (t+1)) + 1、T の式）を 1 本の 2 進の写像として書いたこと、
  「偶数の桁」という一点への絞り込み、桁の列（digit queue, AGR）による 10⁸ 回の溢れの観測（すべて奇数は一度も来ない）、
  すべて奇数の合成テープでの実機の振る舞い（止まる・止まらないの両方）。
* frontier の表（`BusyBeaver/BB6/blog/data/bb6_frontier.json`、2026-12-07）の `log10Cum` は 998.66。意味は文書に無い
  （累積でシミュレートした歩数の log10 と思われる）。我々の agI_epoch の 20,000 回の溢れ（j ≤ 171,458）は、それより遥かに先まで行っている
  と見積もれるが、同じ量か分からないので比べない。

**判定: 完全さと形式の検証では向こうが先。数の言葉への絞り込み（偶数の桁の一点）は我々が先。結果は相補的。**

## 3. 有望 3（`1RB1LC_0RC0RB_...`）

**向こう。** Mode 3 個（`B0, CL, FL`）。左の語 `00000, 00001, 01`、右の語 `01, 11, 11111`（右の底 `1`）。
我々の X（語 `v0000`）・Y（対 `v1`）と**同じ座標**。`ValidState` は例えば
`B0`: `valB z + remB w.tail < 2 ^ w.length`（X の値 + Y の残りの増やし数 < 2^W）。
`stepMacro` の `B0` は `steps := 2 ^ a − 1`（a = X の下の 0 の桁の数）を `rem`（Y が満ちるまでの数）と比べて、
足りれば X・Y を一度に進め、`rem = 0` なら **`resolveOverflow`** に渡す。`resolveOverflow`・`resolveP13`・`resolveP4Top` は
**Y のあふれを X の下の桁・`w0`・N（= Y の桁の数）から閉じた式で解く**関数で、その中に止まる枝がはっきりある:
`w0 = false`・`a + 1 = N`・N 偶数 のとき `CL` の `[(L01, 0)]` に行き、次の `stepMacro` が `none`（= 止まる）。
（止まる枝はこれだけとは限らない。`stepMacro` の他の `none` も含めて、止まる ⇔ 軌道がそこに当たる。）

**我々（`CAND3_REDUCTION_2026-12-18.md`、`AGH_2026-12-18.md` 5〜8 回目、`601b98f` の AGQ）。** 普段の枠の 1 周 CYC（rule_check、X+1・Y+1、
34+10n+8m 歩）、'01' の枠の LAP7・LAP2（AGQ、RULES OK 14）、W=32 でのあふれの表（G = "1", "11", "01", "011"）、
あふれ 1〜3 回目が止まらないこと（模型）、4 回目は「表のどの枠にも落ち着かない新しい枠」 `[OPEN]`。
あふれの写像の式は `[OPEN]`。

**比べ。**
* **向こうが明らかに先。** 我々が `[OPEN]` にしている「あふれの写像の式」と「止まる出来事の条件」を、向こうは `resolveOverflow` 系で
  閉じた式にし、族が閉じていることまで Lean で示している。我々の 4 回目の「新しい枠」も、向こうの閉じた族の中にあるはず。
* 我々の CYC・LAP は、向こうの `B0` の跳び（2^a − 1 周を一度に）の部分にあたる。向こうの不変量の不等式は、我々の「Y − X 一定」
  （AGH 7 回目）を族全体に広げた形と読める。
* 我々にあって向こうに無いもの: 実機の時刻との歩数の一致（34+10·t1(X)+8·t1(Y) が 2.23·10¹¹ 歩まで 1 歩も違わない）と、
  1 回目のあふれ（223,131,087,283 歩）の升ごとの一致。どちらも向こうの主張の範囲外の、観測の確かめ。
* frontier の `log10Cum` は 10286.11（意味は上と同じく未記載）。我々はあふれ 3 回までしか進めていない。

**判定: 向こうが先。** 次の一手として、`resolveOverflow` の**式を読んで我々の C で書き直し**（彼らのコードは流さない）、
我々の模型（agH_ychain・agQ_chain）と升ごとに突き合わせ、止まる枝の条件（`w0`・a+1 = N・N の偶奇）を X・Y の言葉に直すのがよい。

## 4. 有望 1（`1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---`）

**向こう。** README がこの機械を手本にして説明している。README の B/E の規則（`B(L, 1^(2q) R) → B(L (10)^q, R)`、
`E(L, (001)^c R) → E(L 1^(3c), R)`、`E(L, 011 R) → halt` など 11 本）は簡略版で、Lean では Mode 4 個（`BR, CL, ER, FR`）、
左の語 `1, 01`、右の語 `001, 00, 01, 011, 0011`。`ValidState` は計算できる真偽値 `validStateBool`（`okEr`・`okClXs`・`compSl` など、
左の並びの「補数」の値と右の並びの見積もり）。止まる所は `ER` で右の頭が `011`（`D011`）。
**Lean の主張は語の run の階層で、2 進のカウンタの階層ではない。** README は「左の run を 2 ビットずつまとめると 2 進カウンタが見え、
カウンタの跳びで 10^8300 倍以上速い」と書くが、その加速は Lean の主張に入っていない。frontier の `log10Cum` は 8367.75。

**我々（`AGK_2026-12-18.md`、`AGP_2026-12-19.md`）。** home での X・Y（左 2 升の桁、右 3 升の桁）、1 周 CYC0・CYC1・CYC1Z
（rule_check、X+1・Y+1、30+8n+6m 歩）、溢れの周 OVF0・OVF1（rule_check、RULES OK 10）、溢れのときの止まる条件
（z=0 で Y₀−X₀ ≡ 3·2^N mod 2^(N+2)、z=1 で ≡ 0 mod 2^(N+1)、`[PROVEN?]`）、速い模型 agK_acc は止まらずに T ≈ 10^325064 歩・
N ≈ 1.08·10⁶ まで `[OBSERVED]`。組み替え（溢れから次のきれいな home まで）の式と R101・R110 の事件は `[OPEN]`。

**比べ。**
* **結果が違う（相補的）。** 向こうは「どの時刻も族の中」という完全さを Lean で持つが、階層は細かい（語の run）。我々は粗い階層
  （X・Y の 2 進と 1 周の規則）で、止まる条件を X・Y の合同式にまで下ろしているが、組み替えの写像は未完成。
* 我々の 1 周の規則（X+1・Y+1）は向こうの `stepMacro` の何回分かの合成にあたるはずだが、向こうはそれを主張していない
  （`stepMacro` は 6 回までのまとめ打ちだけ）。我々の止まる条件（合同式）も向こうに無い。
* 向こうの「止まるのは `ER` が `011` を読むときだけ」は、我々の「止まる候補は R101・R110・z=0 偶数の溢れの中の F の 1 升」（AGP §3、観測）
  よりも強く、しかも証明つき。我々の §3 の観測を証明に上げるのに使える情報。
* 到達の深さ: 我々の T ≈ 10^325064 は向こうの `log10Cum` 8367.75 より桁違いに先（量の意味が同じなら）。
* 仲間の `_0LC---`・`_0RB---` と `1RB1RF_..._1RA/1RC/1RE---` も向こうに同じ型の還元がある。我々は `_1RC---` だけを扱った。

**判定: 完全さ・形式では向こうが先、カウンタの算術と止まる条件は我々が先。結果は違う階層の、相補的なもの。**

## 5. 「ずれの溢れ」のカウンタに使える非停止の道具（`BusyBeaver/BB6/NonHalt/`）

* `BusyBeaver/Calculi/Counter.lean` の `does_not_halt_of_invariant`: `Inv` が初めに成り立ち、`Inv c → ∃ c', c ⊢⁺ c' ∧ Inv c'` なら止まらない。
  一般の閉じた不変量の枠で、中身（不変量）は自分で作る。
* **有望 3 の兄弟** `1RB1LC_0RC0RB_1LD0LA_1LE---_1LF1RA_1LA1LC`（A〜D の行が有望 3 と同じ、E1 と F が違う）は `IsNotHalt` が証明済み
  （`BB6/NonHalt/M_1RB1LC_0RC0RB_1LD0LA_1LEHHH_1LF1RA_1LA1LC.lean`、7811 行）。左の補数の 2 進の減らし（`BinDec`）と右の 2 進の増やし（`BinInc`）、
  `WallInvariant`（例 `bs.length + 2 ≤ n`: カウンタの桁の数が壁の長さを越えない）、`OddRecursion`・`OddFuel` などの段で組んでいる。
  **有望 3 の雛形として最初に読むべきもの。**
* 3 台に入っている `WordRunReduction` からの「持ち上げ」は 1 台だけ（`1RB0LE_1RC---_1RD1RE_1LA0RF_0RC0LA_0LC0RB`、`IsNotHalt`、busycoq #44 由来）。
* 見立て: 「壁」型の不変量は、溢れが害にならないこと（桁の数・長さの不等式）で止まらなさを言う道具。我々の有望 4 の (I) はまさにその型で、
  向こうの `ValidState` の不等式とも同じ型。しかし**残る問い（有望 4 の偶数の桁、有望 1 の Y₀−X₀ の合同式）は不等式ではなく
  軌道の数の性質**なので、壁型の道具だけでは閉じない。閉じた (X, Y) の剰余の集合が見つかったときに、その入れ物として使える。

## 6. まとめ

| 機械 | 向こうの主張（Lean、sorry なし） | 我々 | 判定 |
|---|---|---|---|
| 有望 1 | 語の run の閉じた還元。止まる ⇔ `ER` が `011` | X・Y の 1 周と溢れの周（rule_check）、止まる合同式（PROVEN?）、組み替えは OPEN | 相補的（完全さは向こう、算術は我々） |
| 有望 3 | X・Y と同じ座標の閉じた還元。あふれを `resolveOverflow` で閉じた式に、止まる枝つき | 1 周の規則と表・観測。あふれの写像は OPEN | **向こうが先** |
| 有望 4 | 2 進カウンタの閉じた還元（不変量の不等式つき）。すべて奇数の後も族の中 | 条件つき非停止定理（偶数の桁）、epoch の写像 | 相補的（完全さは向こう、一点への絞り込みは我々） |

どちらの側も 3 台のどれも決めていない。向こうの言い方でも 3 台は「potential cryptid」。

No machine decided
