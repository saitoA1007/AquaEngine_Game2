# R1 読みやすさの直し(攻撃予告の帯、回復したHPの核)

設計確定: 2026-12-05(設計子readability-fixとの相談で、ユーザーが「この設計で確定」)。実装: 2026-12-05(Debug x64のビルドまで。ゲームでの確認はまだ)。
決めた数値はすべて仮で、ゲームで見て`DebugParameter`で詰める。

## ユーザーの言葉(2026-12-04)

- 「攻撃予告が、埋まる前が薄すぎて見えずらい」
- 「フェーズ回復が回復したかどうかがわからない。」
- 選択: 予告は「濃さ+両端の線」、回復は「HPの核を光らせる」。

## 1. 攻撃予告の帯

対象は`BossLaserPool`の床の帯を使う3つ: 中ボスのレーザー扇、大ボスの回転レーザー、大ボスの突進の帯([C4_MidBoss.md](C4_MidBoss.md)、[C4_FinalBoss.md](C4_FinalBoss.md))。攻撃側(`BossAttacks`など)は変えない。

- 満ちる前の全長の薄い帯(`warnBackColor`)の濃さを0.12→0.25にする。色は朱色(1.0, 0.3, 0.08)のまま。
- 予告の間だけ、帯の左右の縁に全長の細い線を2本重ねる(`warnEdgeColor`、`warnEdgeWidth`)。
  - 線は帯の内側に収める(線の外側の縁＝帯の外側の縁)。線の幅が帯の幅の半分を超えるときは半分に抑える。
  - 線は薄い帯と満ちる帯より上に、`kLayerLift`ずつ浮かせて重ねる(ちらつき防止)。加算・同じ板(`planeXZ.obj`)・同じパス。
  - 中心線から横へずらす向きは、帯の向きに直交するXZの向き。
- 予告1本の板は4枚(薄い帯、満ちる帯、左右の線)。発射中は今のとおり1枚(`fireFloorColor`)。
- 当たりの幅(`beam.width`)、満ちる帯(`warnColor`)、発射中の床の帯、発射のビーム、エフェクトは変えない。

## 2. 回復したHPの核

- HPが戻った核を、戻った瞬間は`healFlashColor`(白)で描き、`healFlashTime`(0.6秒)かけて線形に`coreColor`へ戻す。
- 核が戻ってからの時間(`healTime`)は、弾み(`healBounceTime`)と光(`healFlashTime`)の長い方が終わるまで数える。
- 弾みを少し大きく長くする: `healBounceTime` 0.45→0.6秒、`healOvershoot` 3→4(最大およそ1.25倍→1.38倍)。保存済みの`HpHudView.json`に`Heal`グループはないので、初期値がそのまま効く。
- 失った核の色、欠片の色、回復の粒(`PlayerHealEffect`)、回復のタイミングは変えない。

## 変えたファイル

- `Project/Application/Game/Enemy/BossLaserPool.h/.cpp`
- `Project/Application/Game/UI/HpHudView.h/.cpp`
- `docs/design/R1_Readability.md`(この文書)

保存済みのJSON、EngineSource、共通シェーダーは変えていない。`BossLaser`の保存済みJSONはないので、コードの初期値が効く。

## 調整値

| 名前 | 初期値 | 意味 | エディタの場所 |
| --- | --- | --- | --- |
| `warnBackColor` | (1.0, 0.3, 0.08, 0.25) | 満ちる前の全長の薄い帯の色(アルファが濃さ)。0.12から上げた | `BossLaser` > `Warn` |
| `warnEdgeColor` | (1.0, 0.3, 0.08, 0.6) | 予告の帯の左右の縁の線の色 | `BossLaser` > `Warn` |
| `warnEdgeWidth` | 0.08 | 縁の線の幅(ワールド単位。帯の幅の半分まで) | `BossLaser` > `Warn` |
| `healBounceTime` | 0.6 | 戻った核が弾んで戻るまでの時間(秒)。0.45から延ばした | `HpHudView` > `Heal` |
| `healOvershoot` | 4 | 弾む大きさ(ease out backの強さ)。3から上げた | `HpHudView` > `Heal` |
| `healFlashColor` | (1, 1, 1, 1) | 戻った瞬間の核の色 | `HpHudView` > `Heal` |
| `healFlashTime` | 0.6 | 光る色から核の色へ戻るまでの時間(秒) | `HpHudView` > `Heal` |

## 確かめてほしいこと

- 中ボスのレーザー、回転レーザー、突進の予告で、満ちる前から帯の範囲(とくに縁)が見えるか。濃すぎないか。満ちる帯との区別が付くか。
- 突進の帯(体の幅で太い)と、レーザーの帯(細い)で線の太さが釣り合うか。
- HPが減っているときに中ボスを倒して、左上の戻った核が白く光って弾むのに気付けるか。強調しすぎていないか。

## 未確認のこと

- ゲームを起動しての見た目の確認はしていない(Debug x64のビルドまで)。
- 線の幅は全種類で同じ値(0.08)。突進の太い帯で細すぎる場合の扱いは、見てから決める。
