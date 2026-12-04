# C4 中ボスとフェーズ進行

設計確定: 2026-12-02(設計子c4-midboss-design。ユーザー「確定」)。全段階を1本の実装子でまとめて実装: 2026-12-02(ユーザー「最終段階まで一気に実装したい。モデルもいるのでOpusで。」「開始して」)。
Debug x64のビルドまで確認。ゲームの起動と、見た目・動き・強さの確認は人間が行う。
進み方の構造は[ProgressionDesign.md](ProgressionDesign.md)、仕様の正本は[GameSpec.md](GameSpec.md)、炎の敵の作り方は[A12_EnemyFlameModels.md](A12_EnemyFlameModels.md)。

## ユーザーの言葉

- 依頼: 「今は、雑魚敵を倒すと内部的に経験値がたまってフェーズが進む仕組みになっているけど、これを、・フェーズごとに一発で凍らない中ボス的なのがいて、そいつを倒すとフェーズ進行 ・雑魚敵の分裂弾を利用してそのボスをうまく倒して最後のフェーズまで行く みたいな。中ボスは雑魚と違って攻撃をしてくるイメージ。動きは2,3種類くらい作ってパラメーターをフェーズごとに変えて使いまわすかな。」
- 「出来れば分裂弾でしか削れないようにしたいが、それをどう伝えるかが難しいのが問題です。」「中ボスが出るタイミングはフェーズの最初です。フェーズの数はそのまま。最後は大ボス。とりま中ボスと同じ挙動で仮置きしたい。」「レーザーの敵、拡散弾を撃ってくる敵などちょっと強めの攻撃を放ってくる敵にしたい。HPは表示したくない。炎の敵と見た目はそろえたい。」
- 凍り方: 「何発か当てると凍るという意味です」(凍った後はほかの敵と同じく1発で割れる)。
- 弾: 「拡散弾の弾は敵の弾を使わないで。…炎の弾みたいなイメージで新しいモデルを作りたい。扇形じゃなく全方位弾のイメージ。」レーザー: 「予告は細い線ではなくレーザーの太さに合わせて出したい。型3は後で決める」。
- 間隔: 「1フェーズ目だけ長くするとか必要ないから、共通値にして。」ボーナス: 「挙動的に敵が増えるだけだから通常として扱っていい。」
- コード設計: 「1 : 項目ごと消して 2 : 推奨通り」。確定: 「確定」。
- 2026-12-02の追加の決定: レーザーの割り当ては「交互」(奇数フェーズ=全方位、偶数フェーズ=レーザー、大ボスは両方を交互)。中ボスの形は「2段の炎の冠」。炎の弾は「火の玉+尾」。

## 確定した設計

- フェーズ(1〜10のまま)の始まりから`bossDelay`秒(全体で1つ、初期3)後に、そのフェーズの中ボスが出る。中ボスを倒すと次のフェーズへ進む。経験値の仕組みはなくした。
- フェーズ5と9(Bonus)も同じく中ボスが出る。違うのは雑魚の出方だけ。フェーズ10は大ボス(当面は中ボスの型を大きく固くした仮置き)。大ボスを倒したらクリア。
- 雑魚は中ボスがいる間もフェーズ表どおり出続ける(分裂弾の元)。フェーズが変わっても出ている雑魚は消さない。
- 中ボスを削れるのは分裂弾(段数1以上)だけ。自機の弾(段数0)は当たると小さく砕けて消える(弾かれる)。分裂弾が当たると本体が白く光り、氷が付く。
- 分裂弾を`iceThreshold`発当てると凍る。凍った後は自機の弾・分裂弾どちらでも1発で割れる。当てずにいても進み具合は戻らない。凍ったまま割れずに解けたら進み具合は0に戻る。凍っている時間はほかの敵と同じ。
- HPは出さない。氷の殻が進み具合に合わせて少しずつ育つことで見せる。
- 中ボスが割れたときもほかの敵と同じく分裂弾を出す(G4の閃光・振動も出る)。体当たりのダメージもほかの敵と同じ。
- 攻撃の型: 型1「全方位」(ゆっくり追いながら、間隔ごとに全方位へ弾を撃つ)、型2「レーザー」(距離を保って回り、レーザーと同じ太さの予告を出してから撃つ。初期 予告1秒・発射0.6秒)、型3は後で決める。
- 割り当て: 奇数フェーズ(boss1,3,5,7,9)は全方位、偶数フェーズ(boss2,4,6,8)はレーザー、大ボス`bossFinal`は両方を交互に使う。(2026-12-04: 大ボスの設計は[C4_FinalBoss.md](C4_FinalBoss.md)へ置き換えた)
- 中ボスの弾は雑魚の弾(`EnemyBulletPool`)を使わない。弾を撃つ雑魚の弾は変えない。
- 見た目: 色は敵と同じ朱色(新しい色を増やさない)。中ボスは炎の敵(A12)と作り方をそろえた「2段の炎の冠」。大ボスは同じモデルを大きくして使う。炎の弾は「火の玉+尾」。

## 実装の構造

方針: 中ボスは今の敵の仕組み(`EnemyManager`と`Enemy`の派生)に乗せた。別のボス管理クラスは作っていない。

### クラス

| 場所 | 内容 |
| --- | --- |
| 新`RadialBossEnemy`(種類`BossRadial`) | 型1。`RadialBossAttack`を1つ持つ |
| 新`LaserBossEnemy`(種類`BossLaser`) | 型2。`LaserBossAttack`を1つ持つ。予告と発射の間は本体をレーザーの向きへ向ける |
| 新`FinalBossEnemy`(種類`BossFinal`) | 大ボス。両方の型を持ち、全方位で1回撃ったらレーザーへ、レーザーを1回撃ち終えたら全方位へ切り替える。出現したときは全方位から。(2026-12-04: 大ボスの設計は[C4_FinalBoss.md](C4_FinalBoss.md)へ置き換えた) |
| 新`RadialBossAttack`、`LaserBossAttack`(`BossAttacks.h/.cpp`) | 型ごとの動きと攻撃。中ボス2種と大ボスで同じ処理を使うため、型ごとに1つのクラスへ分けた(派生クラスが持つ。将来用の共通の基底は作っていない) |
| 新`BossBulletPool` | 中ボスの弾。発射・移動・射程とフィールド外での消去・自機との当たり・描画。`bossBullet.gltf`を進む向きへ向けて描き、下に光の板を敷く。`EnemyManager`が`bulletPool_`と並べて所有する |
| 新`BossLaserPool` | 中ボスのレーザーと予告の当たりと描画(実装子が決めた持ち主。`EnemyManager`が所有)。中ボスが毎フレーム出したレーザーだけをそのフレームに描くので、凍った・消えた中ボスの予告と発射はその場で消える |
| `Enemy` | 凍りの進み具合(`iceProgress_`)を持つ。出現時と、凍ったまま解けたとき(`Release`)に0へ戻す。`AddIceProgress`、`GetIceProgress` |
| `EnemyContext` | `bossBulletPool`と`bossLaserPool`を足した |
| `EnemyIO.h` | `ShotHitResult`に`kDeflected`(弾かれた)と`kIceProgressed`(凍りが進んだ)を足した。`EnemyDefeatInfo`から`exp`を消し、`isBoss`を足した |
| `EnemyDefinition` | `exp`を消した。`iceThreshold`を「中ボスが凍るまでの分裂弾の数」に使う(切り上げ。1未満は1)。種類`BossRadial`、`BossLaser`、`BossFinal`と必須の追加の値、`IsBossKind`(種類名が`Boss`で始まるか)を足した |
| `EnemyManager` | `ApplyShotHit`に弾の段数を足した。`SpawnBoss`(IDで1体出す。出現位置は雑魚と同じ`DecideSpawnPosition`)、`RemoveBosses`(デバッグの飛び先用。通知も破片も出さない)。中ボスはランダムな出現の抽選から外す。殻の育ち、白く光る処理、中ボスの弾とレーザーの更新・描画 |
| `PlayerShotManager` | `ApplyShotHit`へ段数を渡す。「弾かれた」なら弾を消し、`ShatterEffectManager`で小さい破片を出す。分裂も命中の通知(振動)も出さない。「凍りが進んだ」は今の命中と同じく振動を出す |
| `PhaseDirector` | 経験値の処理を消した。`Update`で待ち時間を数え、中ボスを出す通知(`SetBossSpawnCallback`。IDを渡し、出せたらtrue)を1回出す。`OnBossDefeated`、`IsCleared`、`SetBossRemoveCallback`。`JumpToPhase`は出ている中ボスを消す通知を出してから飛び、待ち時間を数え直す。`SetBossStartCallback`は使う所がないので消した |
| `PhaseTable` | `expToNext`を消し、`bossId`を足した。検証を足した(下の「データ」) |
| `PhaseTableEditor` | 経験値の列と「ボスまでの経験値の合計」を外し、`bossId`の列(敵一覧の`Boss…`の行から選ぶ)を足した。重みの列から中ボスの行を外した。現在のフェーズの表示から経験値を外し、中ボスの状態(待ち中と残り秒・出現中・クリア)を出す |
| `EnemyListEditor` | `exp`の入力欄を消した |
| `GameScene` | 撃破の通知で`AddExp`をやめ、中ボスなら`OnBossDefeated`を呼ぶ。中ボスを出す・消す通知をつないだ。`CheckGameEnd`のクリア条件を「`IsBossPhase`」から「`IsCleared`」に変えた。`EnemyManager`へ白いテクスチャ、`PlayerShotManager`へ`ShatterEffectManager`を渡す |

### 当たりの判定の流れ(`EnemyManager::ApplyShotHit`)

1. 標的がもういなければ`kNone`。
2. 凍っていれば、中ボスも含めて割る(`kShattered`)。撃破の通知に`isBoss`を載せる。
3. 凍っていない中ボス: 段数0は`kDeflected`。段数1以上は進み具合+1、白く光らせ、閾値に届いたら凍らせて`kFrozen`、届かなければ`kIceProgressed`。
4. 中ボス以外は今と同じく1発で凍る(`kFrozen`)。

### 見せ方(`EnemyManager::Draw`、`UpdateHitFlash`)

- 殻: 凍る前で進み具合が0より大きい中ボスに、氷の殻を描く。大きさは「見た目の大きさ × `shellScale` × 倍率」。倍率は1発目で`shellGrowStart`、閾値(凍ったとき)で1になるよう、間を等しく分ける(`shellGrowStart + (1 − shellGrowStart) × (発数 − 1) / (閾値 − 1)`)。閾値が1なら1発で凍るので、育つ途中はない。
- 白く光る: 分裂弾が当たったら、その行の残り時間を`hitFlashTime`にする。残り時間はゲームの時間で減らし、残っている間はその行の種類のマテリアルの色を白にし、尽きたら行の色へ戻す(中ボスはプール1体なので、種類のマテリアルを変えてよい)。
- A12の回転・揺れの仕組み(`MakeBodyMatrix`、`UpdateMotions`)はそのまま。中ボスの行の初期値は種類で決め、Y軸まわりにゆっくり回す(`spinSpeed` 0.5)。

### 型の動き(実装子が決めた所を含む)

- 型1「全方位」: 自機へ`moveSpeed`で直進して迫る。`fireInterval`ごとに`bulletCount`発を一周に均等に撃つ。**1発目は自機の方向**(実装子の判断。止まっていると当たる)。弾は体の縁から出す。出現時と解放時は間隔を最初から数える。
- 型2「レーザー」: 保つ距離より遠ければ近づき近ければ離れる(1フレームの量は`moveSpeed`と差の小さい方)、同時に`orbitSpeed`(ラジアン/秒)で自機の周りを回る(回る向きは1つに固定)。`attackInterval`秒回ったら止まり、**予告を始めたときの自機の方向に向きを固定**して`chargeTime`秒予告し、同じ向きで`fireTime`秒撃つ(実装子の判断。予告の間も自機を追うと、発射の瞬間に必ず自機の上にあって避けられないため)。1回の発射で当たるのは1回だけ。予告中は当たらない。凍ったら予告・発射を取りやめ、解放されたら回るところから数え直す。
- レーザーの形: 根元は中ボスの中心、長さ`laserLength`、太さ`laserWidth`。当たりは、自機の円とレーザーの線分の距離が「自機の半径 + 太さの半分」以下。予告はレーザーと同じ太さ・長さの帯を薄く点滅させ、発射は濃い帯に細い芯を重ねる(どちらも加算の板。`planeXZ.obj`に白いテクスチャ)。
- 大ボス: 全方位の番は型1の動き、レーザーの番は型2の動き。切り替えると、次の型は間隔を最初から数える。

## データ

### 敵一覧(`Resources/Json/EnemyData/EnemyList.json`)

- 各行の`exp`キーだけを消した(ほかの値は変えていない)。中ボスの行を足した(仮の値。ユーザーが調整する)。
- 共通: `modelName` `enemyBoss.gltf`、`poolSize` 1、`contactDamage` 1、`moveSpeed` 1.5、色は既存の敵と同じ朱色、`iceShardCount`・`breakCount` 1。

| ID | kind | visualScale / radius | iceThreshold | 追加の値 |
| --- | --- | --- | --- | --- |
| boss1 | BossRadial | 1.0 | 8 | bulletCount 12、fireInterval 2.5、bulletSpeed 5 |
| boss2 | BossLaser | 1.0 | 8 | attackInterval 3.0 |
| boss3 | BossRadial | 1.0 | 9 | bulletCount 12、fireInterval 2.4、bulletSpeed 5 |
| boss4 | BossLaser | 1.0 | 10 | attackInterval 2.8 |
| boss5 | BossRadial | 1.0 | 10 | bulletCount 14、fireInterval 2.3、bulletSpeed 5.5 |
| boss6 | BossLaser | 1.0 | 11 | attackInterval 2.6 |
| boss7 | BossRadial | 1.0 | 12 | bulletCount 14、fireInterval 2.2、bulletSpeed 5.5 |
| boss8 | BossLaser | 1.0 | 13 | attackInterval 2.4 |
| boss9 | BossRadial | 1.0 | 14 | bulletCount 16、fireInterval 2.0、bulletSpeed 6 |
| bossFinal | BossFinal | 1.6 | 16 | 全方位はboss9、レーザーはboss8と同じ |

- 全方位の共通: `bulletRange` 16、`bulletDamage` 1。レーザーの共通: `keepDistance` 8、`orbitSpeed` 0.6、`chargeTime` 1.0、`fireTime` 0.6、`laserWidth` 0.8、`laserLength` 20、`laserDamage` 1。後のフェーズほど少しだけ強くした(間隔を短く、弾を多く)。
- 種類ごとの必須の追加の値: `BossRadial`は`fireInterval`、`bulletCount`、`bulletSpeed`、`bulletRange`、`bulletDamage`。`BossLaser`は`keepDistance`、`orbitSpeed`、`attackInterval`、`chargeTime`、`fireTime`、`laserWidth`、`laserLength`、`laserDamage`。`BossFinal`は両方。

### フェーズ表(`Resources/Json/PhaseData/PhaseTable.json`)

- 各行の`expToNext`を消して`bossId`を足しただけ(1〜9行目は`boss1`〜`boss9`、10行目は`bossFinal`)。`type`(Normal/Bonus/Boss)は残した。
- 検証: `bossId`が敵一覧にあり種類が`Boss…`であること。`Boss…`の行に正の重みが付いていたらエラー(重み0は許す)。

### 保存済みJSONと`JsonSerializer`の扱い(ソースで確かめた)

- `JsonSerializer::LoadFromFile`はファイルをJSONとして読むだけで、キーの過不足は見ない。キーの扱いは各読み込み関数が決める。
- `EnemyDefinitionIO::Load`と`PhaseTableIO::Load`は、必要なキーを`ReadRequired`で読み、**足りないキーがあると例外**を投げる(`EnemyManager`・`PhaseDirector`の作成で止まる。編集画面のReloadは例外を受けて「load failed」を出す)。**知らないキー(古い`exp`、`expToNext`など)は読まずに無視**する。保存(`Save`)は知っているキーだけを書くので、知らないキーは保存し直すと消える。`extras`は名前と数値の組をそのまま読み書きする。
- `DebugParameter`は、保存済みのJSONにキーがなければコードの初期値を使う(既存のコードのコメントと同じ扱い)。今回足した値はどれも保存済みの`Resources/Json/GameData/`のファイルにまだないので、コードの初期値で入る。`Enemy.json`と`GameData/`の保存値は変えていない。

## 調整値(`DebugParameter`)

| グループ / サブグループ | 名前 | 初期値 | 意味 |
| --- | --- | --- | --- |
| `Phase` / `Boss` | `bossDelay` | 3.0 | フェーズの始まりから中ボスが出るまで(秒。全フェーズ共通) |
| `Enemy` / `Boss` | `shellGrowStart` | 0.75 | 進み具合が1発目のときの殻の大きさ(凍ったときの殻に対する倍率) |
| `Enemy` / `Boss` | `hitFlashTime` | 0.08 | 分裂弾が当たったときに白く光る時間(秒) |
| `Enemy` / `Motion_<中ボスの行>` | `spinSpeed` | 0.5 | 中ボスのY軸まわりの回る速さ(ラジアン/秒)。ほかの動きは0 |
| `PlayerShot` / `Hit` | `deflectShardScale` | 0.3 | 自機の弾が弾かれたときの破片の大きさ(破片の殻の半径) |
| `BossBullet` / `View` | `modelScale` 0.35、`color` (1, 0.38, 0.1, 1)、`glowSize` 1.3、`glowColor` (1, 0.3, 0.08, 0.7)、`height` 0.5、`glowHeight` 0.1 | | 中ボスの弾の見た目(実装子が決めた初期値) |
| `BossBullet` / `Hit` | `hitRadius` | 0.25 | 中ボスの弾の当たりの半径 |
| `BossLaser` / `Warn` | `warnColor` (1, 0.3, 0.08, 0.35)、`warnBlinkRate` 6、`warnBlinkMin` 0.3 | | 予告の色(アルファは点滅の上限)、点滅の速さ(回/秒)、いちばん薄いときのアルファの倍率 |
| `BossLaser` / `Laser` | `laserColor` (1, 0.3, 0.08, 1)、`coreColor` (1, 0.55, 0.3, 1)、`coreWidthRatio` 0.4、`height` 0.3 | | 発射の帯と芯の色、芯の太さの倍率、帯を置く高さ |

- 色はどれも敵の朱色の系統(赤が1、緑と青が小さい)。新しい色の系統は足していない。

## 段階3 モデル

A12と同じ作り方(Blender 5.1.2をCLIで`--background --factory-startup`実行するスクリプト。MCPは使っていない)。共通: 白一色(材質`enemyWhite`)・テクスチャなし・1メッシュ・面は平ら・前はエンジンの+Z(Blenderの-Y)・全体が半径1の球に収まる。glTF 2.0の別ファイル形式。

| 項目 | 中ボス「2段の炎の冠」`enemyBoss` | 炎の弾「火の玉+尾」`bossBullet` |
| --- | --- | --- |
| ファイル | `Project/Resources/Models/Enemy/enemyBoss.gltf`、`.bin` | `Project/Resources/Models/Enemy/bossBullet.gltf`、`.bin` |
| 形 | 正二十面体の核(半径0.5、頂点を1つ真下)+内側の舌5本(5角の円錐、外へ0.32ラジアン倒し、先は内へ反る)+外側の舌8本(4角の円錐、外へ1.05ラジアン倒し、先は上へ反り返る。内側の舌の間に来るよう半歩ずらす) | 正二十面体の核(半径0.42、前寄り)+後ろ(-Z)へ伸びる舌3本(上の1本が長く、2本は前後の軸まわりに±2.2ラジアン。少し外へ開き、外へ反る) |
| 原点 | 球の中心。底(最下点)はy=-1 | 範囲の中心 |
| 縮めた倍率 | 0.953(底の点を中心に一様に縮めた) | 1.0 |
| 範囲(エンジンの座標) | x -0.885〜0.885、y -1.0〜0.735、z -0.885〜0.885 | x -0.456〜0.456、y -0.474〜0.474、z -0.868〜0.868(前の端が核、後ろの端が尾) |
| 三角形 | 564 | 134 |

- 上から見ると、中ボスは8角の大きな花(内側の5本は上へ盛り上がる)。迫る敵(5角の星)とは角の数と大きさで見分ける。
- 名前の重なり: 置く前に`Project/Resources`全体で`enemyBoss`・`bossBullet`を含む素材がないことを確かめた。
- スクリプトの検査(違えば止まる): メッシュ2つ・材質1つ・面がすべて三角形、全頂点が原点から1以内、中ボスの最下点がy=-1、内側5本・外側8本の舌の先がそれぞれ等間隔で、外側が内側より外、弾の前の端が核で後ろの端が尾。書き出したglTFでも、ノード名・メッシュ名、材質`enemyWhite`1つ、`.bin`の名前と存在、テクスチャなし、POSITIONの範囲がBlenderと同じことを確かめた。実行結果(2026-12-02): すべて通った。
- 中ボスの全行の`modelName`を`enemyBoss.gltf`にした(大ボスは`visualScale` 1.6で大きくする)。弾は`BossBulletPool`が`modelScale`(0.35)を掛け、進む向きへY軸まわりに回して描く。色はインスタンスごとの朱色で、光を使わない材質。

### 作り方と記録、プレビュー画像

共有フォルダ`C:\Users\syobo\AppData\Roaming\Claude\side-session-notes\local_fbf665ad-307c-4cf5-a48d-594c399ca3c5\c4-models\`(リポジトリの外)。

- スクリプト: `build_boss_models.py`。制作元: `sources/bossModels.blend`。書き出し: `exports/`。実行記録: `run_stdout.log`、`run_stderr.log`
- プレビュー(`preview/`。どれも前+Zを画面の右へ向けている): `boss_1_look_down60_studio.png`(見下ろし60度)、`boss_2_look_down60_unlit.png`、`boss_3_side_studio.png`(真横)、`boss_4_top_unlit.png`(真上)、`bullet_1〜4`(同じ4枚)、`compare_chase_boss_look_down60_studio.png`と`compare_chase_boss_top_unlit.png`(迫る敵0.4倍と中ボスを並べたもの。左が迫る)

## 確かめること(人間)

- 中ボスが各フェーズの始まりの3秒後に出るか。倒すとフェーズが進むか。大ボスを倒すとクリアになるか。
- 自機の弾が弾かれて分かるか(小さい破片)。分裂弾で白く光り、殻が育って「削れている」「あと少し」が分かるか。
- 発数(8〜16)、全方位の弾の数・間隔・速さの強さ。
- 凍ったまま解けたら進み具合が0に戻るか(殻が消える)。
- デバッグのフェーズの飛び先で中ボスが2体にならないか。リトライ・タイトルへ戻る後に正しく始まるか。
- 中ボスが割れたときの分裂・閃光・振動。
- レーザー: 予告で避けられるか、太さ(0.8)・長さ(20)・時間(予告1秒・発射0.6秒)。予告の点滅の見え方。
- 交互の割り当て(奇数=全方位、偶数=レーザー)。大ボスの攻撃の切り替え(全方位1回→レーザー1回→…)。
- モデルの見え方: 2段の冠が迫る敵と見分けられるか、大ボス(1.6倍)の大きさ、炎の弾の向き(尾が後ろ)と大きさ、光の板。
- 中ボスがゆっくり回る(0.5)見え方と、凍ったときの殻(1.4倍)から舌の先が出ないか。

## 未確認のこと

- ゲーム内での動き・見た目・強さはすべて未確認(Debug x64のビルドまで。ゲームは起動していない)。
- `bossBullet.gltf`と`enemyBoss.gltf`のエンジンでの読み込みは、A12と同じ書き出し形式であることまで。
- レーザーの帯と予告の加算の見え方、白いテクスチャでの帯の端、Y回転の符号(弾とレーザーの向き)はゲームで見ていない。
- `RemoveBosses`は中ボスを消すが、飛んでいる中ボスの弾は残す(実装子の判断。デバッグ用のため)。

## C4b 中ボスの見せ方・攻撃の見た目・値の整理

### 確定した設計(C4b)

- 凍っていない中ボスに段数0の自機の弾が当たったら、弾は消さずに「弾かれ状態」へ移る。当たった向きと逆へ飛びながら回って縮み、消える。この間は当たりを見ない。中ボスのまわりに朱色の加算の膜(球)が短く出て、当たった所に火花が出る。前の小さい破片(`ShatterEffectManager`)は使わない。
- 氷の殻は、凍っていない間は下を床に付けたまま縦につぶした形で描き、当たるたびに上へ伸びる。`iceThreshold`回目で凍ったときの殻と同じ形になる。1発目で全身を包まない。色・板・回転は変えていない。
- レーザーの予告は、発射と同じ幅の帯が`chargeTime`の間に根元から先へ満ちていく(点滅しない)。予告の間は中ボスに炎が集まるチャージが出る。発射は太く出て時間とともに細くなり、当たりの幅も見た目の幅に合わせて細くなる。帯に沿って火の粉、根元と先(フィールドの端)に炎が出る。
- 全方位の発射の瞬間に、中ボスから炎の輪が床に広がる。
- 炎の弾は1発ずつ火の粉の尾を引き、自機に当たったら小さく弾ける。弾は画面の外へ出たら消える(フィールドの端では消えない)。
- レーザーは自機の方向を中心に`laserAngleDeg`ずつ開いた`laserCount`本の扇。長さはフィールドの端まで。1回の発射で受けるダメージは何本当たっても1。

### 敵一覧の値(中ボスの行の`extras`)

| 型 | 値 |
| --- | --- |
| 全方位(`BossRadial`) | `fireInterval`、`bulletCount`、`bulletSpeed`、`moveSpeed`(届く範囲=画面の外まで、ダメージ=1で固定) |
| レーザー(`BossLaser`) | `attackInterval`、`chargeTime`、`fireTime`、`laserCount`、`laserAngleDeg`、`laserWidth`、`keepDistance`、`moveSpeed`(回る速さも`moveSpeed`。長さ=フィールドの端まで、ダメージ=1で固定) |
| 大ボス(`BossFinal`) | 両方 |

- 消した値: `bulletRange`、`bulletDamage`、`laserLength`、`laserDamage`、`orbitSpeed`。足した値: `laserCount`(1)、`laserAngleDeg`(30)。ほかの値は変えていない。
- 回る速さを`moveSpeed`へまとめたので、レーザーの中ボスが自機のまわりを回る速さは前(`orbitSpeed`)より遅くなる(実装子の確認事項)。

### 共通の関数

- 画面の外の判定は`Application/Game/Camera/ScreenUtility.h`の`ScreenUtility::WorldToScreen`と`ScreenUtility::IsOutsideScreen`。`PlayerShotManager`(自機の弾。`screenMargin`は前のまま)と`BossBulletPool`(中ボスの弾。`Screen/screenMargin`は別の値)が使う。
- `ComboPopupView::WorldToScreen`と`ItemView`の同じ計算は今回の範囲の外なので変えていない。

### エフェクト(エンジンのEffect。`Resources/Json/Effects/`と`Resources/Json/GameData/`に新しく足しただけ)

`Application/Game/Effect/EffectPool`がシーンの始まりに数を決めて作り、ゲームの時間で更新する。アセットがないときはログを1回出して何も出さない。色は朱色(1, 0.3, 0.08)・オレンジ(1, 0.55, 0.15)・白の芯(1, 0.95, 0.85)だけ。

| エフェクト | 粒子 | 使う所 | 用意する数 |
| --- | --- | --- | --- |
| `BossDeflectSpark` | `BossDeflectSparkDot` | 自機の弾が弾かれた所の火花 | 16 |
| `BossLaserCharge` | `BossLaserChargeDot` | 予告の間に中ボスへ集まる炎 | 6(中ボス4体分の枠) |
| `BossLaserEmbers` | `BossLaserEmberDot` | 発射の帯に沿った火の粉(出す点をコードが帯の上で動かす) | 24 |
| `BossLaserFlame` | `BossLaserFlameDot` | 発射の根元と先の炎 | 48 |
| `BossRadialRing` | `BossRadialRingWave`、`BossRadialRingSpark` | 全方位の発射の輪 | 4 |
| `BossBulletTrail` | `BossBulletTrailDot` | 炎の弾の尾 | 64 |
| `BossBulletPop` | `BossBulletPopFlash`、`BossBulletPopDot` | 炎の弾が自機に当たった所 | 16 |

- 弾かれたときの膜はエフェクトではなく、`EnemyManager`が球のモデルを加算で描く。
- 作れなかったエフェクトはない。ただし見た目はゲームで見ていない。
- 同じ粒子の名前を多くのエフェクトで使うので、ゲーム中にInspectorで変えた値は最初の1つにしか効かない(G4と同じ)。

### 調整値(`DebugParameter`、C4bで足した・変えたもの)

| 所 | 値(初期値) |
| --- | --- |
| `EnemyManager` Boss | `shellRiseStart`(0.3)、`shellRisePower`(1.0)、`shellRiseWidth`(1.0)、`deflectFilmTime`(0.15)、`deflectFilmScale`(1.2)、`deflectFilmColor`(1, 0.3, 0.08, 0.35)。`shellGrowStart`は消した |
| `PlayerShotManager` Deflect | `deflectTime`(0.35)、`deflectDistance`(1.2)、`deflectSpinSpeed`(20)。`deflectShardScale`は消した |
| `BossBulletPool` | `Screen/screenMargin`(60)、`Effect/ringHeight`(0.1) |
| `BossLaserPool` | `Warn/warnColor`、`Warn/warnBackColor`、`Laser/fireWidthStart`(1.4)、`Laser/fireWidthEnd`(0.2)、`Effect/chargeHeight`(0.8)。`warnBlinkRate`と`warnBlinkMin`は消した |

### 確かめること(C4b、人間)

- 弾かれと膜で「効いていない」が分かるか。弾かれの時間・距離・回転の量。
- 氷が下から積み上がって進み具合が分かるか。1発目で全身を包まないか。
- 予告の満ちていく帯が読めるか。発射の太さの変わり方。
- 複数のレーザーの扇(エディタで`laserCount`を増やす)。
- エフェクトの見た目と重さ(数が多いときのフレーム)。
- 中ボスの弾が画面の外で消えるか。自機の弾の消え方が前と同じか。
- エディタで値を上げて難しくできるか。

## C4c 弾かれたときの六角形の盾と、立体のビーム

設計: 2026-12-02(設計子c4-midboss-design。依頼文`c4c-barrier-beam-impl-brief.md`)。実装: 同日。Debug x64のビルドまで確認。ゲームは起動していない(見た目・動き・重さは人間が確かめる)。

### ユーザーの言葉(C4c)

- C4bを遊んで: 「通常の弾をボスに当てたときにバリアっぽいのが出てるけど、これが逆にダメージ通っているように見える」「ビームに立体感がないのがださい。せっかく3Dだから、立体感のあるビームにしたい。」
- 「膜自体は悪くないから、もっとバリアっぽい見た目にするとかでもいい。」→「案1で」(六角形の盾)。ビームは「A」(円柱を重ねる)。
- 分裂弾と通常弾の見分けは「ほかのセッションで進めてるからここでは変えない」(G4の範囲。自機の弾の見た目は変えていない)。

### 確定した設計(C4c)

- 自機の弾(段数0)が凍っていない中ボスに弾かれたら、当たった所に六角形の板を中心1枚+周り`ringCount`枚(初期6。蜂の巣の1周)浮かべて、水色で加算で短く光らせて消す。中ボスの本体は光らせない。
  - 板は中ボスを囲む見えない球(中心は体の中心=見た目の大きさの高さ、半径は見た目の大きさ×`radiusScale`)の表面に、当たった向きを中心に並べ、表面に沿う向きにする(板のモデルの+Yを球の外向きの法線へ)。
  - 当たった向きは、中ボスの中心から弾の位置へのXZの向き(弾は床と平行に飛ぶので、盾は体の中心の高さに出る。実装子の判断)。
  - 周りの板は`ringDelay`秒遅れて、`ringAlpha`倍の明るさで光る。光り始めは`growStart`倍の大きさで、`flashTime`秒で1倍へ広がりながら消える。
  - 光っている間は中ボスに付いて動く。中ボスが割れた・消えたらその場で消す。同時に出せる光は16(連射で重なったら古いものから置き換える)。
  - 大ボス(見た目の大きさ1.6)は、球・板・間隔とも見た目の大きさに比例して大きくなる。
- 中ボス全体を包む炎の膜(C4bの`deflectFilm`)と、弾かれの火花のエフェクト(`BossDeflectSpark`)はやめた。自機の弾の跳ね返り(`Deflect`、回りながら跳ね返って消える)はそのまま。分裂弾が当たったとき(本体が白く光り、氷が足元から伸びる)もそのまま。
- 発射中のレーザーは、床の板ではなく円柱を重ねた立体にした。
  - 外側: 朱色の半透明の円柱(加算)。直径は今までの帯の太さと同じ(敵一覧の`laserWidth`×発射の太さの倍率。当たりの太さと同じ)。表面に、根元から先端へ流れる模様を付ける(外側の材質の`SetUVMatrix`でUVを毎フレームずらす)。
  - 芯: 白く細い円柱(加算)。太さは外側の`coreWidthRatio`倍。
  - 円柱の軸の高さは`beamHeight`(初期1.0。中ボスの体の中心あたり)。根元と先端の炎、火の粉もこの高さに出す。太く出て細くなって消える太さの変化(C4b)はそのまま。
  - 予告は今のまま床の帯(根元から満ちる)。当たりも今のまま(見た目の太さ=外側の円柱の直径)。
- 円柱は両面を描く(加算のPSOは裏面を省かない)ので、外側は手前と奥の面が重なって見え、模様が2重に流れる。

### 実装の構造(C4c)

| 場所 | 内容 |
| --- | --- |
| 新`BossBarrierView`(`Application/Game/Enemy/`) | 六角形の盾の光。`EnemyManager`が所有する。`Play`(中ボスと弾の位置)、`Update`(ゲームの時間)、`Draw`(加算のインスタンス描画1回)。光ごとに中ボスのポインタと出現の連番を持ち、別の個体になったら消す |
| `EnemyManager` | 炎の膜(`deflectFilm…`の調整値、残り時間、`CreateDeflectFilm`、`UpdateDeflectFilm`、`BuildDeflectFilmInstances`、膜のインスタンス)を消し、`BossBarrierView`を持つ。`ApplyShotHit`と`ApplyBossIceHit`に当たった弾の位置`shotPosition`を足した。コンストラクタに模様のテクスチャ`beamFlowTextureHandle`を足し、盾と円柱のモデルを`ModelManager`から取る(なければ例外) |
| `BossLaserPool` | コンストラクタに円柱のモデルと模様のテクスチャを足した。予告は板(今のまま)、発射は芯と外側の円柱(それぞれ1回のインスタンス描画)。外側の材質のUVの行列を`flowRepeat`倍・`flowOffset`ずらしにする。`flowOffset`は`UpdateEffects`でゲームの時間で進める。根元・先端の炎と火の粉は`beamHeight`に出す |
| `PlayerShotManager` | 弾かれの火花(`sparkEffects_`、`kSparkCount`、`kSparkEffectName`)と、コンストラクタの`effectsManager`を消した。`ApplyShotHit`へ弾の位置を渡す。弾の見た目と跳ね返りの動きは変えていない |
| `GameScene` | `bossBeamFlow.png`を取って`EnemyManager`へ渡す。`PlayerShotManager`へ`effectsManager_`を渡すのをやめた |

### モデルと絵(C4c)

C4と同じ作り方(Blender 5.1.2をCLIで`--background --factory-startup`実行するスクリプト。MCPは使っていない)。白一色(材質`bossFxWhite`)・1メッシュ・glTF 2.0の別ファイル形式。形はエンジンの座標で組み、Blenderの(-x, -z, y)に置く。

| 項目 | 六角形の盾の板`bossBarrierHex` | ビームの円柱`bossBeamCylinder` | 模様`bossBeamFlow` |
| --- | --- | --- | --- |
| ファイル | `Project/Resources/Models/BossFx/bossBarrierHex.gltf`、`.bin` | `Project/Resources/Models/BossFx/bossBeamCylinder.gltf`、`.bin` | `Project/Resources/Textures/Boss/bossBeamFlow.png` |
| 形 | 縁が太い六角形の枠(中は抜け)。外接円の半径1、内側の頂点の半径0.68、厚み0.08(y -0.04〜0.04)。頂点は+Xから30+60k度で、平らな辺が±X(と60度おき)を向く(蜂の巣に並ぶ向き)。面は平ら。UVなし | 長さ1(+Z)、根元が原点、半径1、24角の側面だけ(両端なし)。UVはUが周(0〜1)、Vが長さ(エンジンで根元0→先端1) | 256×256。RGBは白、アルファに長さ方向へ伸びた18本の筋(地のアルファ0.35〜1)。縦横とも継ぎ目なく繰り返せる。乱数のシード固定 |
| 三角形 | 48 | 48 | |

- 円柱のVの向き: Blenderでは`v = 1 − z`を入れた。glTFの書き出しでVが反転し、assimpの読み込み(glTF→左下原点)と`aiProcess_FlipUVs`でさらに反転するので、エンジンでは`v = z`になる(ソースの読み込みの流れから求めた。ゲームでは見ていない。模様が逆に流れていたら`flowSpeed`を負にすれば直る)。
- 名前の重なり: 置く前に`Project/Resources`全体で`bossBarrier`・`bossBeam`・`BeamFlow`を含む素材がないことを確かめた。
- スクリプトの検査(違えば止まる): 材質1つ・面がすべて三角形、六角形の大きさと向き、円柱の範囲(長さ1・根元が原点・半径1)と外向きの法線、glTFのノード名・メッシュ名・材質・`.bin`・テクスチャなし・UVの有無・POSITIONの範囲、模様の端どうしの差が中の隣どうしの差以下(継ぎ目なし)。実行結果(2026-12-02): すべて通った。

#### 作り方と記録、プレビュー画像

共有フォルダ`C:\Users\syobo\AppData\Roaming\Claude\side-session-notes\local_fbf665ad-307c-4cf5-a48d-594c399ca3c5\c4c-models\`(リポジトリの外)。

- スクリプト: `build_c4c_models.py`。制作元: `sources/c4cModels.blend`。書き出し: `exports/`。実行記録: `run_stdout.log`、`run_stderr.log`
- プレビュー(`preview/`): `barrier_1_look_down60_studio.png`(中ボスに+X向きから当たったときの盾。見下ろし60度)、`barrier_2_front_flat.png`(当たった向きから見た盾。蜂の巣の並び)、`hex_1_top_flat.png`、`hex_2_look_down45_studio.png`(板1枚)、`cylinder_1_look_down45_studio.png`(円柱1本)、`beam_1_look_down60_xray.png`(中ボスと、外側と芯を重ねたビーム。半透明表示)、`flow_texture_on_black.png`(模様を黒地に朱色で加算したときの見え方)
- プレビューの色はBlenderの表示用で、ゲームの加算の見え方とは違う。

### 調整値(`DebugParameter`、C4cで足した・変えたもの)

| 所 | 値(初期値) | 意味 |
| --- | --- | --- |
| `BossBarrier` / `Shape` | `radiusScale`(1.25)、`hexSize`(0.3)、`hexSpacing`(0.56)、`ringCount`(6。0〜12) | 盾を並べる球の半径(見た目の大きさに対する倍率)、板の外接円の半径、中心と周りの板の間(表面に沿った距離)、周りの板の数。大きさと間隔は見た目の大きさ1のときの値 |
| `BossBarrier` / `Flash` | `color`(0.3, 0.7, 1.0, 0.9)、`flashTime`(0.25)、`ringDelay`(0.05)、`ringAlpha`(0.6)、`growStart`(0.85) | 板の色(自機の弾の光と同じ水色)、1枚が光って消えるまでの秒、周りの板の遅れ(秒)、周りの板の明るさの倍率、光り始めの大きさの倍率 |
| `BossLaser` / `Laser` | `beamHeight`(1.0)、`flowSpeed`(1.5)、`flowRepeat`(6) | 円柱の軸の高さ、模様の流れる速さ(1秒に模様何枚分。負で逆向き)、全長で模様を何回繰り返すか(全長で同じ回数なので、長いビームほど模様が伸びる) |
| `BossLaser` / `Laser`(意味を変えた) | `laserColor`(1, 0.3, 0.08, 0.6)、`coreColor`(1, 1, 1, 1)、`coreWidthRatio`(0.35) | 外側の円柱の色(アルファに模様のアルファが掛かる)、芯の円柱の色(白)、芯の太さ(外側に対する倍率)。初期値をC4bから変えた(`BossLaser`の保存済みのJSONはまだないので、初期値がそのまま入る) |
| `BossLaser` / `Laser`(意味を変えた) | `height`(0.3) | 予告の帯の高さだけに使う(発射は`beamHeight`) |

- 消した値: `Enemy` / `Boss`の`deflectFilmTime`、`deflectFilmScale`、`deflectFilmColor`。保存済みの`Resources/Json/GameData/Enemy.json`にこれらのキーがあっても、読まれないだけで害はない(保存し直すと消える)。`Enemy.json`など`GameData/`の既存の保存値は変えていない。

### 使わなくなったもの(C4c)

- エフェクト`BossDeflectSpark`(`Resources/Json/Effects/BossDeflectSpark.json`)と粒子`BossDeflectSparkDot`(`Resources/Json/GameData/BossDeflectSparkDot.json`)。コードからは使わなくなったが、ファイルは消さずに残した。
- 発射中のレーザーを床の板2枚(帯と芯)で描く処理。予告の板はそのまま使う。

### 確かめること(C4c、人間)

- 六角形の盾で「防がれた(効いていない)」と分かるか。分裂弾が当たったとき(本体が白く光り、氷が伸びる)との違いが分かるか。
- 盾の大きさ・数・光る時間(`BossBarrier`の値)。連射したときの重なり方。大ボスでの大きさ。
- ビームが立体に見えるか。模様が根元から先端へ流れているか(逆なら`flowSpeed`を負に)、流れる速さ、芯と外側の太さ、高さ。円柱の手前と奥の面が重なった見え方。
- 中ボスが多いとき・レーザーが多いときの重さ。

### 未確認のこと(C4c)

- ゲーム内での見た目・動き・重さはすべて未確認(Debug x64のビルドまで)。
- `bossBarrierHex.gltf`、`bossBeamCylinder.gltf`、`bossBeamFlow.png`のエンジンでの読み込みは、C4と同じ書き出し形式であることと、読み込みのソース(`ModelManager`・`TextureManager`はフォルダの中まで名前で探す)までの確認。
- 円柱のUVの向き(上の「Vの向き」)、加算の材質のUVの行列が外側の円柱にだけ効くこと(インスタンス描画に材質のバッファを渡すと、`Particle.PS`がその`uvTransform`を使うことはソースで確かめた)。


## C4e レーザーの予告と当たりの幅、拡散弾の消え方

### ユーザーの言葉(C4e)

- 「レーザーの敵について、実際の幅と予告の幅が合っていないように感じる」→ 「AとBの組み合わせで」。
- 「拡散弾のボスについて拡散弾はフィールドの端に着くまで消えないようにして、画面外で撃っていた弾も消えないようにしたい」
- 浮かせたビームの高さと順番は「推奨どおりで」。

### 原因(C4c時点)

- 予告の帯の幅は`laserWidth`の1倍。発射は1.4倍から0.2倍へ細くなり、当たりも見た目の太さと同じだったため、発射の始めは予告より4割太く当たっていた。

### 確定した設計(C4e)

- 発射の見た目の太さは予告の幅を超えない(始めは1倍。コードでも上限1倍に制限)。そこから細くなる。
- 当たりの幅は予告の幅(`laserWidth`)で固定。細くなるのは見た目だけ。判定は今までどおり地面(XZ)の線分と自機の円(自機の半径を足す)。
- 発射のビームの高さの初期値を自機の弾と同じ0.5にした(`beamHeight`)。
- 発射中も、予告と同じ幅の薄い帯を床に残す(`fireFloorColor`、朱色の系統)。予告の帯 = 当たる範囲 = 発射中の床の帯。複数本も本ごとに同じ。
- 拡散弾(`BossBulletPool`)は、フィールドの端(半径)に着いたら消す。画面の外では消さないので、画面外の中ボスが撃った弾も残る。

### 調整値(`DebugParameter`、C4eで足した・変えたもの)

| 所 | 値(初期値) | 意味 |
| --- | --- | --- |
| `BossLaser` / `Laser` | `fireFloorColor`(1, 0.3, 0.08, 0.25) | 発射中に床へ残す帯の色(アルファが濃さ) |
| `BossLaser` / `Laser`(初期値を変えた) | `fireWidthStart`(1.0)、`beamHeight`(0.5) | 発射の始めの見た目の太さ(1を超えても1に制限)、ビームの軸の高さ |

- 消した値: `BossBullet` / `Screen`の`screenMargin`。保存済みのJSONにあっても読まれないだけ。`GameData/`の既存の保存値は変えていない。
- 画面の外の判定(`ScreenUtility`)は自機の弾が使い続ける。

### 実装の構造(C4e)

- `BossBulletPool::Update(deltaTime, fieldRadius)`: 半径で消す。カメラは持たない。`EnemyManager`のコンストラクタの`camera`引数は使わなくなったが、`GameScene`の変更を避けるため引数だけ残した(整理は別の機会)。
- `BossLaserPool`: `Submit`の当たりは`beam.width`固定。`BuildWarnInstances`を`BuildFloorInstances`へ改名し、発射中の床の帯も並べる。

### 確かめること(C4e、人間)

- 予告の帯と当たる範囲が一致して感じるか。
- 発射中の床の帯の濃さ。
- 高さ0.5のビームが自機を貫いて見えるか。カメラの斜めでずれて見えないか。
- 拡散弾がフィールドの端まで飛ぶか。画面外から飛んでくる弾の量と難しさ。

### 未確認のこと(C4e)

- ゲーム内での見た目・動き・当たり・難しさはすべて未確認(Debug x64のビルドまで)。

## C4d 中ボスの案内と撃破の演出

2026-12-02にユーザーが確定。フェーズは中ボスを倒すと進むが、それが分かりにくかったので、中ボスの位置の案内と、倒したときの報酬・演出を足した。

### ユーザーの言葉(C4d)

- 「中ボスを倒すと次の段階に進めることがわかりずらいから、中ボスの上にアイコンとか出して、画面外に出ても位置がわかるようにする。中ボスを倒したときに何か報酬を与えるか、フェーズがすすんだことがわかるような演出を加える。」
- 目印: 「プレイヤーの形と同じアイコンをボスの上に出すみたいなのでいいんじゃない？色はいったん任せる」→「2Dの絵・水色」。画面外: 「画面の端に矢印」。
- 報酬: 「HP1回復とフェーズが進んだことの演出」。「HPの核が弾んで戻る。プレイヤー周りに回復したエフェクトを出す。」HPが最大のとき: 「何もしない」。
- フェーズの文字: 「『PHASE 3 / 10』、開始時も」。確定: 「確定」。

### 確定した設計(C4d)

- **目印(画面の中)**: 自機のつらら核(A10。前2.2、後ろ0.7、太さの半径0.55の4角の双角錐)を横から見た形を、先を下へ向けた2Dの絵にする。面は水色(0.4, 0.8, 1.0)、縁と真ん中の稜線は暗い紺(0.05, 0.08, 0.2)。中ボスの体の上端(見た目の大きさ`visualScale`の2倍の高さ。大ボスは大きいのでその分高くなる)から`markerHeight`上に置き、ゆっくり上下させる。中ボスが出たときに弾んで出る。中ボスがいなくなったら(倒した、`RemoveBosses`)消える。凍っている間も出す。
- **画面の外**: 目印を置く点が画面の外(`ScreenUtility::IsOutsideScreen`、余白`outsideMargin`)なら、同じ絵を画面の端に置き、先を中ボスの方へ向ける。置く所は、画面の中心と目印の点の画面の座標を結ぶ線が、画面の縁から`edgeMargin`内側の四角と交わる点。左上のHPと右下の操作のパネルの四角(矢印の大きさの半分だけ広げる)に入ったら、点が乗っている画面の縁に沿って、その四角の外の縁へ寄せる。距離による大きさの変化はしない。ゲームの終わり(`GameScene::EndGame`)では隠す。
- **フェーズの表示**: 画面の中央より少し上に「PHASE n / 10」(最後のフェーズは「FINAL PHASE」)を白い文字で出す。縁は紺、影つき(`OutlinedText`。源直ゴシック EMG 2 - Medium)。後ろにHIT表示と同じ水色の半透明の氷の破裂(`ComboBurst.png`)を、文字の幅に合わせて横長に置く。弾んで出る→とどまる(出てから1.5秒)→0.4秒で薄れて消える。分母はフェーズ表の行の数。出す時はゲームの始まり(待ちなし)と、中ボスを倒してフェーズが進んだとき(`bannerDelay` 0.3秒遅らせる)。大ボスを倒したときはクリアになるので出さない。デバッグの飛び先(`JumpToPhase`)では出さない(実装子の判断)。ゲームの終わりでは隠す。
- **撃破の報酬**: 中ボス(大ボスを除く)を倒したら、HPを1戻す(`Player::Heal`。最大を超えない)。HPが最大なら回復もエフェクトも出さず、フェーズの表示だけ出る。HPが戻ると、左上のHPアイコンで戻った核が空の枠に大きく弾んで戻り(0から1を越えて1へ。ease out back)、自機の周りに水色と白の粒が核の高さから上へ上がる。粒は自機に付いていく。アイテムの落ち方は今のまま。
- U3との分担: カメラの揺れ、時間の停止、画面全体の閃光、画面の縁の演出は使わない。回復の粒は核の高さ(自機の位置から0.6上)から上へ出し、丸影(地面)と層を分ける。

### 実装の構造(C4d)

| 所 | 内容 |
| --- | --- |
| `EnemyManager::TryGetBossPosition` | 出ている中ボス(種類が`Boss…`の使用中の個体。凍っている間も含む)の位置と見た目の大きさを返す |
| `PhaseDirector::GetPhaseCount` | フェーズ表の行の数を返す |
| `Player::Heal` | HPを戻す。最大を超えない。戻ったかを返す。無敵・点滅・`TakeDamage`は変えない |
| `HpHudView` | `SetHp`でHPが増えた核に`healTime`を付け、描くときに核の大きさへ弾みの倍率を掛ける(止まらない時間で進む) |
| 新`BossMarkerView`(`Application/Game/UI/`) | 目印と画面の端の矢印。`SetTarget`で毎フレーム中ボスの有無と位置を受け取る。時間(弾みと揺れ)は`Update`でゲームの時間で進め、置く位置は`Draw`の直前に最新のカメラで決める(カメラはシーンの更新の最後に動くため) |
| 新`PhaseBannerView`(`Application/Game/UI/`) | 「PHASE n / 10」。`Show(phase, phaseCount, delay)`。ゲームの時間で進む |
| 新`PlayerHealEffect`(`Application/Game/Effect/`) | 回復の粒。`EffectPool`(2つ)でエフェクト`PlayerHeal`を作る。アセットがなければログを1回出して何も出さない。粒は自機の位置への平行移動の行列を親にして付いていく(`EffectObject::SetParent`) |
| `GameScene` | 撃破の通知で中ボスなら`OnBossDefeated`の後に`PlayBossDefeatReward`(クリアなら何もしない。`Heal`が通れば粒、`Show`)。始まりに`Show(1, 10, 0)`。カメラの更新の後に`UpdateBossGuide`(中ボスの位置を目印へ、自機の位置を粒へ)。`EndGame`で目印とフェーズの表示を隠す |

- UIのクラスは`Player`、`EnemyManager`、`PhaseDirector`を知らない。`GameScene`が値を渡す。

### 画像とエフェクト(C4d)

- 画像(白一色、形はアルファ。色はプログラムで掛ける。128×128): `Resources/Textures/UI/BossMarker/BossMarkerFace.png`(面)、`BossMarkerRim.png`(縁の帯6pxと真ん中の稜線)。名前が`Project/Resources`全体で重ならないことを確かめた。
- 画像はBlender 5.1のCLI(`--background --factory-startup --python`)で作った。スクリプトとプレビュー画像は共有フォルダ(リポジトリの外)の`c4d-assets/`(`build_boss_marker.py`、`boss_marker_preview.png`)。スクリプトは形を計算で描くだけで、乱数は使わない。
- エフェクト(新しく足しただけ): `Resources/Json/Effects/PlayerHeal.json`(Burstのトラック2本。水色の粒20個を0秒、白い粒10個を0.12秒)、`Resources/Json/GameData/PlayerHealDot.json`(水色。0.6〜0.95秒、上へ1.0〜2.4)、`PlayerHealGlint.json`(白。0.45〜0.75秒、上へ1.6〜3.0)。どちらも半径0.45の円から出て、加算、薄れて縮む。

### 調整値(`DebugParameter`、C4dで足したもの)

| 所 | 値(初期値) | 意味 |
| --- | --- | --- |
| `BossMarkerView` / `Overhead` | `markerHeight`(0.8)、`iconSize`(56)、`bobAmount`(6)、`bobSpeed`(3)、`popTime`(0.35)、`popOvershoot`(3)、`faceColor`、`rimColor` | 体の上端からの高さ(ワールド)、絵の一辺(px)、揺れの幅(px)と速さ、出るときの弾み、色 |
| `BossMarkerView` / `Edge` | `outsideMargin`(-20)、`edgeMargin`(40)、`edgeIconSize`(56)、`hpAvoidMax`(224, 114)、`panelAvoidMin`(1028, 502) | 画面の外かの余白(負で内側)、端からの距離、端の矢印の一辺、避ける左上の四角の右下の角、避ける右下の四角の左上の角(どちらも仮。今のHPとパネルの表示に合わせた値) |
| `PhaseBannerView` / `Time` | `popTime`(0.3)、`popOvershoot`(2.5)、`holdTime`(1.5)、`fadeTime`(0.4) | 弾んで出る時間と大きさ、薄れ始めるまで、消えるまで |
| `PhaseBannerView` / `Look` | `center`(640, 250)、`fontSize`(72)、`burstSizeRatio`(1.3, 2.6)、`textColor`、`outlineColor`、`shadowColor`、`burstColor`、`outlineRatio`(0.06)、`shadowRatio`(0.06, 0.06) | 位置、文字の大きさ、破裂の大きさ(横は文字の幅、縦は文字の大きさに対する割合)、色 |
| `HpHudView` / `Heal` | `healBounceTime`(0.45)、`healOvershoot`(3) | 戻った核が弾んで戻る時間と大きさ |
| `PlayerHealEffect` | `height`(0.6) | 粒を出す高さ(自機の位置から) |
| `GameScene` / `BossDefeat` | `bannerDelay`(0.3) | 中ボスを倒してからフェーズの表示を出すまで(秒) |

- 回復量1は仕様で決めた値なので、調整値にせず`GameScene::kBossHealAmount`に置いた。`GameData/`の既存の保存値は変えていない。

### 確かめること(C4d、人間)

- 目印が中ボスの上で見やすいか(大きさ・高さ・揺れ)。大ボスで頭に重ならないか。
- 画面の外で端の矢印が中ボスの方を指すか(向きが左右逆になっていないか)。右下のパネルと左上のHPを避けるか。
- 「PHASE n / 10」の出るタイミング・位置・長さ。始まりの「PHASE 1 / 10」と、最後の「FINAL PHASE」。
- HPが減っているときに中ボスを倒すと、核が弾んで戻り、自機の周りに回復の粒が出るか。粒が自機に付いていくか。HPが最大のときは何も出ないか。
- U3の被弾の反応(揺れ、ヒットストップ、閃光、丸影)と重ならないか。
- 大ボスを倒したときに文字や回復が出ずにクリアになるか。

### 未確認のこと(C4d)

- ゲーム内での見た目・動き・タイミングはすべて未確認(Debug x64のビルドまで)。特に、スプライトの回転の向き(端の矢印の向き)はエンジンの行列から計算で決めただけで、画面では見ていない。
- 回復の粒の`Circle`の形が、どの面(XZかXY)に広がるかは確かめていない。

## C4d-2 フェーズの表示と中ボスの目印の見た目の作り直し

2026-12-02にユーザーが確定。C4dを遊んで、仕組み(出る時、案内の位置)はそのままにし、フェーズの表示と目印・端の矢印の見た目だけを作り直した。

### ユーザーの言葉(C4d-2)

- 「仕組み自体はよさそう。フェーズ表示の見た目と矢印の見た目が微妙すぎる」
- 「フェーズ表示の見た目は、出し方と見た目がダサいかな。エフェクト使って無理やりカッコよく見せるくらいで良い気がする。」
- 「矢印はちょっと見ずらいかな。小さいのが主な原因で、色が背景と似すぎなのもありそう。でもプレイヤー色に似せるのは正しいからあまり変えたくない。」
- 選んだ案: フェーズの表示は「氷が砕ける文字+足元の衝撃波」、目印は「太く大きく+白い縁+光の輪」。確定: 「確定」。

### 確定した設計(C4d-2)

- **フェーズの表示の組み方**: 1行をやめ、上に小さく「PHASE」、真ん中に大きく数字、数字の右下に小さく「/ 10」。最後のフェーズは、上に小さく「FINAL」、真ん中に大きく「PHASE」(分母は出さない)。文字は白、縁は紺(`OutlinedText`)。後ろの水色の破裂(`ComboBurst.png`)は残す。
- **出方**: 「PHASE」「FINAL」は字の間が広い状態から詰まりながら止まる(エンジンの`Text::SetLetterSpacing`を使い、1つの文字列のまま字の間を変える。詰まる間に薄い所から濃くなる)。大きな文字(数字、最後は「PHASE」)は大きく弾んで止まる(ease out back)。分母は大きな文字と一緒に弾む。最後のフェーズの大きな「PHASE」は、弾みと字の間の詰まりの両方を行う(実装子の判断)。
- **消え方**: とどまる時間(`holdTime`)を過ぎた瞬間に文字を消し、文字のあった範囲(上の小さな文字の上端から大きな文字の下端まで)のどこかから、氷のかけらの2Dの絵を範囲の中心から外へ飛ばす。かけらは回りながら、だんだん遅くなり(消えるときに速さ0)、縮みながら薄れる。色は水色と白を交互に。乱数はシード固定(`std::mt19937`、シード20261202)。後ろの破裂は割れたときの大きさのまま`fadeTime`で薄れる。
- **足元の衝撃波**: 文字が出た瞬間(待ち時間が過ぎたとき)に、`PhaseBannerView`が`GameScene`から渡された関数を呼び、自機の位置を中心に衝撃波のエフェクトを出す。水色の輪が床を広がり、少し遅れて白い細い輪が追い、水色〜白の粒と白い氷のかけらが舞い上がる。輪は床から`height`(0.05。U3の丸影の0.02より上)に出す。出した位置にとどまり、自機には付いていかない。
- **目印と端の矢印**: 絵を太くし(つらら核の太さの半径を絵の上で0.55→0.85。モデルは変えない)、縁の帯を6→11px、稜線を2.5→4pxにした(画像は名前のまま作り直した)。大きさは56→84px(約1.5倍)。面は水色のまま、縁を暗い紺から白へ。後ろに水色の半透明のぼやけた光の輪(`circle.png`。敵の光の板と同じ)を敷き、大きさと濃さを同じ周期でゆっくり変える。頭の上と画面の端の両方に出す。光の輪は丸いので回さない。2Dの`Sprite`は加算できないので通常の半透明。
- 変えないこと: 出る時(ゲームの始まり、中ボスを倒して進んだとき。大ボスと`JumpToPhase`では出さない)、`bannerDelay`、`holdTime`、ゲームの終わりに隠すこと、目印の位置・揺れ・避ける四角・弾んで出る動き。カメラの揺れ・ヒットストップは使わない(U3の持ち分)。

### 実装の構造(C4d-2)

| 所 | 内容 |
| --- | --- |
| `OutlinedText::SetLetterSpacing` | 影・縁・本体の`Text`へ字の間を渡す(足した) |
| `PhaseBannerView` | 文字を`label_`(上の小さな文字)、`big_`(大きな文字)、`total_`(分母)の3つの`OutlinedText`に分けた。かけらは最大32個の`Sprite`を先に作る。`SetAppearCallback`で文字が出た瞬間に呼ぶ関数を受け取る。コンストラクタでかけらの画像のハンドルを受け取る |
| 新`PhaseShockwaveEffect`(`Application/Game/Effect/`) | 足元の衝撃波。`EffectPool`(2つ)でエフェクト`PhaseShockwave`を作る。アセットがなければログを1回出して何も出さない。`Play(足元の位置)` |
| `BossMarkerView` | 光の輪の`Sprite`を足し、光の輪・面・縁の順に描く。コンストラクタで光の輪の画像(`circle.png`)のハンドルを受け取る |
| `GameScene` | かけらの画像4枚を取得して`PhaseBannerView`へ渡す。`PhaseShockwaveEffect`を作り、`Show`より先に`SetAppearCallback`で「自機の位置で衝撃波を出す」関数を渡す。目印へ`circle.png`を渡す |

### 画像とエフェクト(C4d-2)

- 目印の画像(作り直し。128×128): `Resources/Textures/UI/BossMarker/BossMarkerFace.png`、`BossMarkerRim.png`。共有フォルダの`c4d-assets/build_boss_marker_c4d2.py`で作った(C4dのスクリプトの太さ・縁・稜線の幅だけを変えた。プレビューは`boss_marker_c4d2_preview.png`。白い縁と光の輪を重ねた見本)。
- かけらの画像(新しく足した。白一色で形はアルファ。64×64): `Resources/Textures/UI/PhaseBanner/PhaseShard01.png`〜`PhaseShard04.png`。尖った凸多角形(細長い4角、3角、5角、4角)で、面は濃さ0.7、縁の帯3pxと1本の割れ筋は濃さ1。共有フォルダの`c4d-assets/build_phase_shards.py`(Blender 5.1のCLI。形は決め打ちの座標で、乱数は使わない)で作った。プレビューは`phase_shards_preview.png`。名前が`Project/Resources`全体で重ならないことを確かめた。
- エフェクト(新しく足しただけ。既存の`BossRadialRingWave`と`PlayerHealDot`を型にして、`c4d-assets/build_phase_shockwave_json.py`で作った):
  - `Resources/Json/Effects/PhaseShockwave.json`: Burstのトラック4本。水色の輪(0秒)、白い輪(0.06秒)、粒28個(0秒)、かけら10個(0.03秒)。
  - `Resources/Json/GameData/PhaseShockwaveRing.json`: 水色(0.4, 0.8, 1.0)の`Ring_01.png`を`planeXZ.obj`で床に寝かせ、大きさ0.6→7.0、0.6秒、加算、薄れる。
  - `PhaseShockwaveRingWhite.json`: 白の同じ輪、0.4→5.0、0.45秒。
  - `PhaseShockwaveGrain.json`: `circle.png`のビルボード。水色〜白、半径0.8の円周から、上へ2.0〜4.5、横へ±1.4、0.6〜1.0秒、加算、薄れて縮む。
  - `PhaseShockwaveFlake.json`: `PhaseShard01.png`のビルボード。白→水色、大きさ0.3、上へ2.5〜5.0、横へ±1.0、0.7〜1.1秒。
  - 回転の放出(`RotateEmit`)は既存のアセットに書式の例がなかったので使っていない。

### 調整値(`DebugParameter`、C4d-2で足した・変えたもの)

| 所 | 値(初期値) | 意味 |
| --- | --- | --- |
| `PhaseBannerView` / `Time` | `popTime`(0.35)、`popOvershoot`(2.5)、`spreadTime`(0.45)、`holdTime`(1.5)、`fadeTime`(0.4) | 大きな文字が弾む時間と大きさ、字の間が詰まるまで、割れるまで、割れた後に破裂が消えるまで |
| `PhaseBannerView` / `Layout` | `center`(640, 250)、`numberFontSize`(128)、`finalFontSize`(100)、`labelFontSize`(34)、`totalFontSize`(40)、`labelOffsetRatio`(0.62)、`totalOffsetRatio`(0.06, 0.26)、`letterSpacing`(0.25)、`spreadSpacing`(1.4) | 大きな文字の中心、各文字の大きさ(px)、上の文字の高さと分母のずれ(大きな文字の大きさに対する割合)、止まったときの字の間と出始めに足す字の間(em) |
| `PhaseBannerView` / `Look` | `burstSizeRatio`(1.5, 2.2)、`textColor`、`outlineColor`、`shadowColor`、`burstColor`、`outlineRatio`(0.06)、`shadowRatio`(0.06, 0.06) | 破裂の大きさ(横は大きな文字と分母の幅、縦は大きな文字の大きさに対する割合)、色 |
| `PhaseBannerView` / `Shard` | `shardCount`(14)、`shardSpeed`(280, 620)、`shardSize`(26, 54)、`shardSpin`(9)、`shardLifeTime`(0.75)、`shardEndScale`(0.5)、`shardColorA`(水色)、`shardColorB`(白) | かけらの数(最大32)、飛び始めの速さ(px/秒)、一辺(px)、回る速さの最大(ラジアン/秒)、消えるまで、消えるときの大きさの倍率、色 |
| `PhaseShockwaveEffect` | `height`(0.05) | 輪を出す高さ(床から) |
| `BossMarkerView` / `Overhead` | `iconSize`(56→84)、`rimColor`(紺→白) | 初期値を変えた |
| `BossMarkerView` / `Edge` | `edgeIconSize`(56→84) | 初期値を変えた |
| `BossMarkerView` / `Glow` | `glowSizeRatio`(1.5)、`glowPulseScale`(0.15)、`glowPulseAlpha`(0.15)、`glowPulseSpeed`(3.5)、`glowColor`(0.4, 0.8, 1.0, 0.45) | 光の輪の直径(絵の一辺に対する割合)、脈で変わる大きさの幅と濃さの幅、脈の速さ(ラジアン/秒)、色 |

- `PhaseBannerView`の`Look`にあった`center`と`fontSize`は`Layout`へ移し、`fontSize`は`numberFontSize`などに分けた。`PhaseBannerView`と`BossMarkerView`の保存済みのJSONはまだないので、新しい初期値がそのまま使われる。`GameData/`の既存の保存値は変えていない。

### 回復の粒を大きく、多く、長くした(C4d-2の追加)

- ユーザーの言葉: 「プレイヤーの回復にいま演出がなくて、回復していることが伝わりません。あまり重要な情報じゃないので強調しすぎる必要はありませんが、何かしらリアクションは出したいです」「HP+1とは出したくないんだよね。粒を大きくしていったん対処しよう。」
- コードは変えず、C4dで足した`PlayerHeal`のアセットの値だけを変えた。色(水色と白)、加算、ビルボードは変えていない。

| 値 | 前 | 後 |
| --- | --- | --- |
| `PlayerHealDot`の大きさ(`Scale`) | 0.16 | 0.35 |
| `PlayerHealDot`の数(`SpawnMaxCount`、`PlayerHeal.json`のTrack0の`MaxNum`) | 20 | 32 |
| `PlayerHealDot`の出る範囲の半径(`ShapeEmit`の`_radius`) | 0.45 | 0.8 |
| `PlayerHealDot`の昇る速さ(`VelocityEmit`のy) | 1.0〜2.4 | 0.6〜1.6(xとzは±0.35のまま) |
| `PlayerHealDot`の消えるまで(`LifeTime`、`MinLifeTime`〜`MaxLifeTime`) | 0.6〜0.95 | 1.0〜1.6 |
| `PlayerHealGlint`の大きさ | 0.11 | 0.22 |
| `PlayerHealGlint`の消えるまで | 0.45〜0.75 | 0.75〜1.25(水色の粒と同じ約1.68倍) |

- トラックの`Duration`(1秒)は変えていない。エンジンの`EffectObject`は、発生が終わって粒がすべて消えるまで再生を続けるので、長く残る粒が途中で切れることはない(`EffectObject::Update`で確かめた)。

### 確かめること(C4d-2、人間)

- フェーズの文字の組み方と大きさ。字の間が詰まる出方と、数字の弾み。
- 消えるときのかけらの飛び散り方(数、速さ、回り方、色)。
- 足元の衝撃波と粒の見え方・大きさ・高さ。丸影と重ならないか。
- 「FINAL PHASE」の見え方。
- 目印と端の矢印が見やすくなったか(大きさ、白い縁、光の輪の脈打ち)。
- 多数の敵がいるときの重さ。
- HPが減っているときに中ボスを倒して、回復の粒に気付けるか。

### 未確認のこと(C4d-2)

- ゲーム内での見た目・動き・タイミングはすべて未確認(Debug x64のビルドまで)。特に、フォントの字の高さに対する文字の箱(行の高さ)の位置関係を見ていないので、上の小さな文字と分母の位置は画面で合わせる必要がある。
- 衝撃波の輪の大きさ(`planeXZ.obj`の板の大きさに対する倍率)と、かけらの画像がエフェクトのテクスチャとして名前で引けるかは、画面で見ていない。
