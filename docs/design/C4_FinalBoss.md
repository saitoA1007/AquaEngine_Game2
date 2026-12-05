# C4 大ボス(フェーズ10)

設計確定: 2026-12-02(設計子final-boss。ユーザー「確定」)。実装: 2026-12-04(実装子1本でまとめて。ユーザー「1本でまとめて」)。
Debug x64のビルドまで確認。ゲームの起動と、見た目・動き・強さの確認は人間が行う。
中ボスの規則・レーザーと弾の仕組みは[C4_MidBoss.md](C4_MidBoss.md)、炎の敵のモデルの作り方は[A12_EnemyFlameModels.md](A12_EnemyFlameModels.md)。

## ユーザーの言葉(2026-12-02)

- 残りタスク「大ボスの作成」。
- 倒し方: 「中ボスと同じ1回」。
- 攻撃: 「攻撃を複数作って、その中から選出する。」→ 足す攻撃は「渦巻き弾,回転レーザー,突進」(既存の全方位とレーザー扇も残す。計5種)。選び方は「重みつきの抽選」。
- 撃破からクリア: 「勝利演出の構想としてはカメラの動き込みでボスが割れるのを派手にエフェクトとかも付けて見せれたらうれしい。勝利演出を付ける時でいいので今は今のままでいいかも」→ このときは変えなかった。2026-12-05にC9で撃破と登場の演出を入れた([C9_BossFinale.md](C9_BossFinale.md))。
- 見た目: 「専用モデルも一緒に作る」「3段の炎の冠」。
- 実装の分け方: 「1本でまとめて」。敵の表へのキーの追加: 「足してよい」。設計: 「確定」。
- コードの設計: 持ち方「種類の列挙で分ける」、最初の攻撃「全方位から」、値「攻撃ごとに分ける」、突進「フィールドの端まで」。
- 凍った雑魚の壁: 「凍った雑魚がボスの突進を止めるの？それはだめだな。ぜんぜんすり抜けるようにしちゃってください。」→ 範囲は「大ボスは常に」(突進も普段の移動も。中ボスは今のまま)。

## 確定した設計

### 変えないこと
- 倒し方は中ボスと同じ(分裂弾だけで凍りが進み、`iceThreshold`で凍り、1発で割れて撃破→クリア)。
- 撃破からクリアまで、`GameScene`、`PhaseDirector`、`BossLaserPool`、`BossBulletPool`は変えない(勝利の演出は後で。演出の設計子flow-directionの持ち分)。`EnemyManager`は凍った雑魚の壁の1か所だけ変える。
  - 2026-12-05: 撃破からクリアと登場の演出はC9で入れた([C9_BossFinale.md](C9_BossFinale.md))。`FinalBossEnemy`と`BossAttacks`はC9でも変えていない。
- 雑魚の出方(フェーズ表10行目)、中ボス(boss1〜9)の動きと値、`bossFinal`の既存の値(`iceThreshold` 300、`visualScale`・`radius` 1.6、既存の`extras`)は変えない。
- 自機を凍った敵が押し戻す処理(`ResolvePlayerContact`)、フィールドの端の制限(`ClampEnemiesToField`)は変えない。

### 凍った雑魚の壁を大ボスはすり抜ける
- `EnemyManager::ResolveWalls`で、種類が`BossFinal`の敵は壁の押し出しと横滑りを行わない(突進中だけでなく常に)。中ボス(`BossRadial`、`BossLaser`)と雑魚は今のまま。
- 種類の判定は`EnemyDefinitionIO::IsFinalBossKind`(新しく足した判定関数)で行う。

### 大ボスの流れ(`FinalBossEnemy`)
1. 休み: `attackRest`秒、自機へ`moveSpeed`でゆっくり迫る(全方位と同じ迫り方。撃たない)。
2. 抽選: 5種から重みで1つ選ぶ。重み0以下は選ばない。直前と同じ攻撃は除く(正の重みが1つだけならそれを続ける)。
3. 攻撃: 選んだ攻撃の`Update`だけを進め、trueが返ったら(1回の攻撃が終わったら)1へ。
- 出現の直後(`OnSpawn`)は休みを挟まず全方位から始める(全方位の重みが0なら抽選)。
- 凍ったら(`OnFrozen`)今の攻撃を取りやめる(`Reset`)。解放されたら(`OnReleased`)1の休みから。
- 乱数は`std::mt19937`、シード固定の定数`kRandomSeed`(`OnSpawn`で毎回同じシードで初期化。リトライでも同じ順になる)。
- 予告と発射の間・突進の間は、本体を攻撃の向きへ向ける(`SetFacingYaw`)。

### 攻撃5種
| 攻撃(重みのキー) | クラス | 動き |
| --- | --- | --- |
| 全方位(`weightRadial`) | `RadialBossAttack` | 今のまま。自機へ迫りながら`fireInterval`を待ち、1回撃ったら終わり |
| レーザー扇(`weightLaser`) | `LaserBossAttack` | 今のまま。回りながら`attackInterval`を待ち、1回の発射を撃ち終えたら終わり |
| 渦巻き弾(`weightSpiral`) | 新`SpiralBossAttack` | 止まる。`spiralFireInterval`秒ごとに`spiralArms`方向(一周に均等)へ1発ずつ撃ち、撃つ向きを`spiralTurnDeg`度/秒で回す。始めの向きの1本は自機の方向で、始めた瞬間に1回目を撃つ。`spiralTime`秒で終わり。弾は炎の弾(`BossBulletPool::Fire`、速さ`spiralBulletSpeed`)、体の縁から撃つ。炎の輪は出さない |
| 回転レーザー(`weightSweep`) | 新`SweepLaserBossAttack` | 止まる。`sweepCount`本を一周に均等に置き(1本は予告を始めたときの自機の方向)、`sweepChargeTime`秒予告→`sweepTurnDeg`度/秒で回しながら`sweepTime`秒撃つ。太さ`sweepWidth`、長さはフィールドの端まで。1回の発射で当たるのは1回だけ |
| 突進(`weightCharge`) | 新`ChargeBossAttack` | 止まる。予告を始めたときの自機の方向に固定し、`chargeWarnTime`秒、体の幅(当たりの半径×2)の床の帯をフィールドの端まで出す→その向きへ`chargeSpeed`でフィールドの端(`fieldRadius − radius`)まで進んだら終わり。ダメージは体当たり(`contactDamage`) |

- 回る向き(渦巻き・回転レーザー)は、XZ平面の角度`atan2(z, x)`が増える向きに固定(レーザーの中ボスが自機の周りを回る向きと同じ)。値を負にすると逆に回る。
- レーザーの予告で出るチャージの炎(`BossLaserCharge`)は、突進の予告でもそのまま出る(力をためる見た目として扱う)。

## 実装の構造

| 場所 | 内容 |
| --- | --- |
| `FinalBossEnemy`(作り直し) | 5つの攻撃をそれぞれのメンバで持ち、今の攻撃を`enum class AttackKind`で持って`switch`で呼ぶ(攻撃の共通の基底クラスは作らない。C4の決定どおり)。休み・抽選・攻撃の切り替え、休みと重みの読み込み(`LoadSettings`) |
| `BossAttacks.h/.cpp` | 新`SpiralBossAttack`、`SweepLaserBossAttack`、`ChargeBossAttack`を既存の2クラスと同じ形(`Load`、`Reset`、`Update`がtrueで1回の攻撃が終わり)で足した。向きを持つ攻撃は`IsAiming`、`GetAimYaw` |
| `RadialBossAttack::Approach`(新、static) | 自機へ迫る処理を`Update`から分けた(全方位の動きは変えない)。大ボスの休みでも同じ迫り方に使う |
| `LaserBossAttack::CalculateLengthToFieldEdge` | privateからpublicへ移した(計算は変えない)。回転レーザーと突進の帯・突進の止まる距離にも使う |
| `EnemyDefinitionIO` | `IsFinalBossKind`を追加。`BossFinal`の必須の追加の値に、休み・重み・3種の攻撃の値を足した。5つの重みがすべて0以下なら読み込みのエラー |
| `EnemyManager::ResolveWalls` | 大ボスは押し出しと横滑りをしない(1か所の`continue`) |

### 実装子が決めた所
- 渦巻き弾: 始めた瞬間(1本目が自機の方向のとき)に1回目を撃ち、その後は間隔ごと(1フレームに1回まで。溜まった分を一度に撃たない)。撃つ間隔の下限は全方位と同じ0.05秒。撃っている間は本体を今の1本目の向きへ向ける(回る向きが見える)。炎の輪は設計どおり出さない。
- 回転レーザーと突進は、予告を始めるときに自機と重なって向きが決まらなければ、その場で待ち、向きが決まった時に予告を始める(レーザー扇の`StartCharge`と同じ考え)。
- 突進の時間の上限: 予告を終えた時点の、端までの距離÷`chargeSpeed`に0.5秒(`kDashTimeMargin`)を足した時間。端に着くか、上限が来たら終わる。速さの下限は0.1(0で止まり続けないため)。突進の間は床の帯を出さない(予告の間だけ)。
- 回転レーザーの本数の上限は設けていない(`BossLaserPool`の1フレームの上限16本を超えた分は描かれず当たらない)。
- 抽選: 直前の攻撃を除いた正の重みの合計から一様に引き、引いた位置を含む攻撃を選ぶ。

## データ

### 敵一覧(`Resources/Json/EnemyData/EnemyList.json`の`bossFinal`の行)
- `modelName`を`enemyBossFinal.gltf`へ変えた。`extras`へ下のキーを足した(既存の値と、ほかの行はそのまま。キーの並びは保存の形と同じアルファベット順。数値は保存の形と同じfloatの表し方)。

| キー | 値 | 意味 |
| --- | --- | --- |
| `attackRest` | 1.0 | 攻撃の間の休み(秒) |
| `weightRadial` `weightLaser` `weightSpiral` `weightSweep` `weightCharge` | 1.0 | 選ばれやすさ。0で使わない |
| `spiralTime` | 4.0 | 渦巻き弾を撃ち続ける時間(秒) |
| `spiralFireInterval` | 0.12 | 撃つ間隔(秒。下限0.05) |
| `spiralArms` | 3 | 同時に撃つ方向の数 |
| `spiralTurnDeg` | 60 | 撃つ向きの回る速さ(度/秒) |
| `spiralBulletSpeed` | 6 | 弾の速さ |
| `sweepCount` | 4 | 回転レーザーの本数 |
| `sweepChargeTime` | 1.2 | 予告の時間(秒) |
| `sweepTime` | 4.0 | 回しながら撃つ時間(秒) |
| `sweepTurnDeg` | 30 | 回る速さ(度/秒) |
| `sweepWidth` | 1.0 | 太さ(予告の帯の幅=当たりの幅) |
| `chargeWarnTime` | 0.8 | 突進の予告の時間(秒) |
| `chargeSpeed` | 18 | 突進の速さ(ワールド単位/秒) |

- 編集画面(`EnemyListEditor`)は変えていない。種類を`BossFinal`へ変えると必須の名前から値を0で作るので、そのままでは重みがすべて0で保存の検証に通らない(重みを入れてから保存する)。

## モデル: 大ボス専用「3段の炎の冠」(`enemyBossFinal`)
- 置き場所: `Project/Resources/Models/Enemy/enemyBossFinal.gltf`、`.bin`(置く前に`Project/Resources`全体で同じ名前を含む素材がないことを確かめた)。
- 作り方は中ボス(`enemyBoss`、C4の段階3)と同じ: Blender 5.1.2をCLI(`--background --factory-startup`)で実行するスクリプト。白一色(材質`enemyWhite`)・テクスチャなし・1メッシュ・面は平ら・前はエンジンの+Z(Blenderの-Y)・全体が半径1の球に収まる・底(最下点)はy=-1。glTF 2.0の別ファイル形式。
- 形: 正二十面体の核+舌3段。内側5本(ほぼまっすぐ立ち、中ボスより長い。先は内へ反る)、中段7本(中ほどに倒す)、外側12本(大きく外へ倒し、先は上へ反り返る。中ボスの外側8本より多く細い)。縮める前の形で組み、底の点を中心に0.8746倍して半径1に収めた。三角形982。
- 上から見ると12本の星(中ボスは8本の星)。横から見ると中ボスより背が高い(上端 y=0.99。中ボスは0.74)。
- スクリプト・制作元・書き出し・ログ・プレビューはリポジトリの外(共有フォルダの`final-boss-models/`。`build_final_boss_model.py`)。プレビュー: 見下ろし60度、真上、真横、中ボスと並べた比較(大ボス1.6倍、中ボス1.0倍)。
- スクリプトの検査: メッシュ1・材質`enemyWhite`1、三角形のみ、半径1以内、最下点y=-1、3段の舌の先がそれぞれ等間隔で、内→中→外の順に外へ開き低くなること、glTFのノード名・材質・`.bin`・テクスチャなし・POSITIONの範囲。

## 確かめること(人間)
- 抽選の偏りと、同じ攻撃が続かないこと。最初が全方位から始まること。
- 各攻撃の読みやすさと難しさ: 渦巻きの密度、回転レーザーの回る向きと速さ(4秒撃つ間に見た目が細くなっていく。当たりの幅は変わらない)、突進の予告の帯と体の当たりの一致。
- 大ボスが凍った雑魚をすり抜けること(突進も普段の移動も)。中ボスは今までどおり凍った雑魚に止められること。
- 凍ったときに攻撃(予告・発射・突進)が止まること。解放されたら休みから始まること。
- 3段の冠の見え方と中ボスとの見分け。目印(中ボスの案内の`markerHeight`)の高さが冠に重ならないか。
- 倒したら撃破の演出の後にクリアになること(C9。[C9_BossFinale.md](C9_BossFinale.md))。

## 未確認のこと
- ゲームの起動と動作(実装子はDebug x64のビルドまで)。
- 回転レーザーは`BossLaserPool`の発射の見た目の太さの変化(経過の2乗で細くなる)をそのまま使うので、4秒撃つと後半は見た目が細く、当たりの幅(`sweepWidth`)のまま。見え方は人間が確かめる(`BossLaserPool`は変えない約束)。
- 突進でフィールドの端に着いた後、`ClampEnemiesToField`との間で位置がずれないか(端の手前で止まる計算にしている)。
