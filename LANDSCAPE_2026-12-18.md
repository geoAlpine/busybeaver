# BB(6) — 止まっていた 5 か月の間に地形が変わった（2026-12-18、bear で再開）

研究は 2026-07-28 の STOCKTAKE で止まり、2026-12-18 に bear（Ubuntu 22.04・Lean v4.31.0・Python 3.10）で再開した。
再開してまず、コミュニティの holdout リストを取り直した。**前提が大きく変わっていた。**

**No machine decided by this document. No label upgraded.**

---

## §0 再開の確認

| | |
|---|---|
| `lake build`（lean/） | **EXIT=0・95 jobs**（4 コア・nice -n 19 で約 62 分）。`sorryAx` 0・`Classical.choice` 0 |
| 標準でない公理に頼る定理 | `Completion.lean` の義務だけ（`o4_nonhalt_of_ledger` → `o4_ledger`・`antihydra_nonhalt` → `NormalityPQ`, `seed`・`o7_nonhalt` → `o7orbit`）。前から置いてある未解決の義務 |
| `X2.x2_nonhalt` | `[propext, Quot.sound]` だけ — **無条件のまま** |
| `verify_all.py --quick` | 7/7 PASS（Python 3.10.12） |
| `atoms_flex_scan.py`（1104） | 18 / 1104・5/6 は 0 — **7/27 の結果をそのまま再現** |

データ（`_bbdata/`、gitignore）は Mac にしか無かったので、bbchallenge wiki の Holdouts_lists から取り直した。
`BB6_holdouts_1094.txt` の sha256 は `PAPER_TWO_HOLDOUTS_DECIDED.md` §2 の記録（`976415e0…dbdd4`）と一致。
取ったリストの sha256 は `_bbdata/SHA256SUMS`。
13 本の計器がデータの場所を Mac の絶対パスで持っていたので、リポジトリからの相対パスに直した。
`atoms_island_scan.LISTS` は環境変数 `BB6_LIST` で別のリストを先頭に足せる。

---

## §1 コミュニティのリストの推移 `[OBSERVED]`

wiki の BB(6) holdout リスト（すべて @mxdys 共有）を全部取り、`bb6_holdouts.canonical`（TNF + 左右反転の最小）で照合した。

| 日付 | 台数 |
|---|---:|
| 2026-04-29 | 1104 |
| 2026-06-29 | 1094 |
| 2026-07-28 | 1064 |
| 2026-08-15 | 1016 |
| 2026-08-30 | 1003 |
| 2026-09-08 | 964 |
| **2026-09-16** | **855**（−109。wiki の注記: "Most holdouts solved between holdout lists since November 28, 2025"） |
| 2026-09-24 → 10-30 | 815 → 797 → 778 → 740 → 698 → 663 → 623 → 608 |
| **2026-11-29** | **515**（最新） |

* 515 の 515 クラスはすべて 1094 に含まれる（新しく足された機械は 0）。
* **x2・C は 964（9/8）まで載っていて、855（9/16）で消えた。** 島の候補 D・E・H も同じ回で消えた。F は 515 にまだある（G・I は 1094 で既に無い）。
* **`lean/IslandTiles.lean` の 18 台も、全部 964 まで載っていて、855 で消えた。**
* 名前の付いた cryptid（Antihydra・Space Needle・o2〜o18 の 15 台・Lucy's Moonlight）は **515 にすべて残っている**。

誰のどの判定器で消えたかは、wiki の BB(6) のページ（Individual formal proofs）にも書かれていない。ここでは「9/8 と 9/16 の間に外された」ことだけを言う。

### 新規性の主張について

`PAPER_TWO_HOLDOUTS_DECIDED.md`（Zenodo 2026-07-28）の「x2・C は公開リストでまだ open」は、**出した時点（1094 のリスト、7/28 に再読）で正しかった**。
外されたのは 9 月の半ば。論文の主張は変える必要がない。
ただし今後「まだ open」と書くときは、必ず最新のリストで照合し直すこと。

---

## §2 515 への Atoms 走査 — 0 台 `[OBSERVED]`

`BB6_LIST=_bbdata/BB6_holdouts_515.txt python3 atoms_flex_scan.py`:

| | 1104（7/27 の再現） | 515 |
|---|---:|---:|
| 6/6 | 18 | **0** |
| 5/6 | 0 | 0 |
| 4/6 | 4 | 2 |
| 3/6 | 36 | 25 |
| 2/6 | 401 | 142 |
| 1/6 | 645 | 346 |

rung タイルの機構を持つ機械は、もう残りに無い（全部コミュニティが外した）。

---

## §3 STOCKTAKE の計画への影響

STOCKTAKE §6 の 1・2（機構のインタフェースで残りを厳密に走査する・原子の自動発見器）は、
「**残りの何割が機械的に決着できるのか**」を知るための手だった。その数字の一部は、コミュニティが実測で出してしまった:

> 1104 のうち 589 台（53%）が 7 か月で外された。残りは 515 台。

* 島ルート（テンプレート機械の機械的決着）で、**私たちが手で解いた / タイルを付けた機械は、全部コミュニティの判定器の範囲に入っていた**。
  島ルートを続けても、コミュニティの後を追うだけになる見込みが高い。
* 515 に残る機械の中で、**島の機構を持つものは見つからない**（§2）。残りがどの程度 (K) なのかは、まだ測っていない。
* STOCKTAKE §7 の総括（完全証明は (K) の壁で現行数学では届かない・防御できる成果は構造限界定理）は、**この地形の変化で弱まっていない**。名前の付いた cryptid は 1 台も外されていない。

### 次の候補（代表に相談する）

1. **515 の組成を測る** — 既存の厳密分類（`RungCalc.Atoms` 以外の機構も含め）と growth の census を 515 に掛け直し、
   「(K) 型が何台、機構が見えないものが何台」を出す。計器は揃っている（§0 でパスを直した）。低コスト。
2. **x2 の機構（cascade doubler）のインタフェースを 515 に掛ける**（STOCKTAKE §6 の 1）。x2 自身は消えたが、
   同じ機構の別の機械が残っているかは分からない。中コスト。
3. **成果をまとめ直す** — 構造限界定理（result B）と Lean の機械独立層を、現在の 515 の地形に合わせて書き直す。
   cryptid は 1 台も解かずに成り立つ成果なので、地形の変化に強い。

**No machine decided by this document. No label upgraded. `D` and the residual remain `[OPEN]`.**
