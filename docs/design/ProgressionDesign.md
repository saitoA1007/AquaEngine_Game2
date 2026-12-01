# C2 成長と進行の設計(フェーズ)

確定: 2026-11-08(人間が「確定、起動して」と回答)。2026-11-13に強化をなくした(G1。[GameSpec.md](GameSpec.md)の「置き換えた判断」)。2026-12-02に、経験値で進む仕組みを中ボスを倒して進む仕組みへ置き換えた(C4。[C4_MidBoss.md](C4_MidBoss.md))。仕様の正本は[GameSpec.md](GameSpec.md)、構造の正本は[Architecture.md](Architecture.md)。

- 人間が採用した内容だけを書く。数値(出現数など)は仮で、人間が触って調整する。
- 対象外: 中ボスの中身(C4。[C4_MidBoss.md](C4_MidBoss.md))、無限モード、常時表示のUI(C3)、ゲームオーバー(C3)、タイトルとリザルト(C5)、BGMの実装、後半用の強い敵の追加。

### 置き換えた判断(2026-12-02、C4)

- 前: 雑魚を倒すと経験値(敵一覧の`exp`)がたまり、フェーズ表の`expToNext`を超えるとその場でフェーズが進む。フェーズ10(ボス)に入ったら仮のクリア。
- 今: フェーズの始まりから`bossDelay`秒(全体で1つ、初期3)後に、そのフェーズの中ボス(フェーズ表の`bossId`)が出る。中ボスを倒すと次のフェーズへ進む。フェーズ10の中ボス(大ボス)を倒したらクリア。経験値は項目ごと消した(`EnemyDefinition::exp`、`PhaseRow::expToNext`、`PhaseDirector::AddExp`・`GetExpRatio`、`EnemyDefeatInfo::exp`)。
- 人間の判断: 「フェーズごとに一発で凍らない中ボス的なのがいて、そいつを倒すとフェーズ進行」「確定」。
- 強化(範囲、威力、移動速度の選択)はなくした。範囲、威力、移動速度は固定の値で、`Player`の`DebugParameter`と`PlayerStats::moveSpeed`で人間が調整する。「レベル」という言葉も使わず、フェーズだけで数える。

## 1. クラスと責務

| クラス | 種類 | 責務 |
| --- | --- | --- |
| `PhaseDirector` | `IGameObject`(`GameObjectManager`で生成) | フェーズと中ボスの出現の管理。フェーズ表を持つ。`Update`でフェーズの始まりからの待ち時間をゲームの時間で数え、`bossDelay`に届いたら中ボスを出す通知(`SetBossSpawnCallback`)を1回出す。中ボスが倒されたら(`OnBossDefeated`)次のフェーズへ進め、最後のフェーズならクリアの状態にする(`IsCleared`)。`DebugUpdate`でImGuiの編集画面を出す |
| `PhaseTable` / `PhaseTableIO` | 構造体と読み書き | フェーズ表のJSONの読み込み、検証、保存。`EnemyDefinitionIO`と同じ形で、`JsonSerializer`を使う |
| `PhaseTableEditor` | `USE_IMGUI`のときだけ | フェーズ表の表示、編集、保存。`EnemyListEditor`と同じ位置づけ |
| `PlayerStats` | 既存の構造体 | `moveSpeed`だけを持つ。範囲と威力は`Player`の調整値 |

依存の向き:

- `PhaseDirector`は`PlayerStats`を知らない。
- `EnemyManager`は`PhaseDirector`を知らない。`GameScene`がフェーズ変更のときに`EnemyManager::SetSpawnRule(...)`で出現ルールを渡す。

## 2. フェーズ

- フェーズは1から10。フェーズ5と9はボーナス、10はボス(大ボス)。どのフェーズも中ボスを倒すと進む。ボーナスの違いは雑魚の出方(フェーズ表の値)だけ。中ボスの中身はC4。

## 3. 更新の流れ

1. `PhaseDirector::Update`が、フェーズの始まりからの時間をゲームの時間(`FpsCounter::GetGameDeltaTime`。ゲームオーバー中は止まる)で数え、`bossDelay`に届いたら中ボスを出す通知に今のフェーズの`bossId`を渡す。`GameScene`が`EnemyManager::SpawnBoss`を呼ぶ。出せなかったら次のフレームにまた呼ぶ。
2. `EnemyManager`は撃破の通知`EnemyDefeatInfo`に「中ボスか」(`isBoss`)を載せる。`GameScene`の撃破のラムダが、中ボスなら`PhaseDirector::OnBossDefeated`を呼ぶ。
3. `OnBossDefeated`は、中ボスが出ている間だけ受け付ける。最後のフェーズならクリアの状態にし、そうでなければフェーズを1つ進めて出現ルールの変更の通知(`SetRuleChangedCallback`。`GameScene`が`ApplySpawnRule`を呼び、新しい出現ルールを`EnemyManager`へ渡す)を出し、待ち時間を数え直す。ゲームは止まらない。
4. `GameScene::CheckGameEnd`は、`PhaseDirector::IsCleared`ならクリアにする。
5. ゲームの世界を止めるのはゲームオーバーのときだけ(`GameScene::IsGameStopped`、`UpdateTimeScale`、`Player::SetInputEnabled(false)`、`PadVibration::Stop()`)。
6. `GameScene::Initialize`では、タイムスケールを1に戻し、フェーズを1から始める(`PhaseDirector`を作り直すので、中ボスの待ち時間も0から)。エンジンのリセットで`Initialize`がもう一度呼ばれる既存の仕組みに注意する。

## 4. 止め方

- ゲームオーバー中だけ、`FpsCounter::SetTimeScale(0)`で、ゲームの世界(敵、氷塊、プレイヤーの移動、破片、氷霧のパーティクル)を止める。`ShatterEffectManager`は今のまま、ゲーム用の時間を使う。
- 表示の動きは`FpsCounter::GetDeltaTime()`(止まらない時間)で進める。BGMは止まらない(BGMの実装は範囲外)。
- `FpsCounter::SetTimeScale`を呼ぶのは`GameScene::UpdateTimeScale()`の1か所だけにする。

## 5. 出現(`EnemyManager`)

- 全体共通の調整値`spawnInterval`と`spawnPerInterval`をなくし、フェーズ表の値を使う。`spawnDistanceRange`、凍結の値、敵一覧の値は全体共通のまま。
- 出現ルール: 間隔、1回に出す数、フェーズ全体の最大数`maxEnemies`、種類ごとの重み。重みは敵のIDで受け取り、`SetSpawnRule`の中で種類の番号に変換する。
- 間隔ごとに、`spawnPerInterval`体を出そうとする。1フレームに溜まった分を一度に出さない既存の制限は残す。
- 使用中の敵の総数が`maxEnemies`に達していたら出さない。「最大数」はフェーズ全体で同時に存在する数で、種類ごとの最大数は持たない。プールの上限は敵一覧の`poolSize`のまま。
- 種類は重みで抽選する。重みが0の種類と、プールに空きがない種類は外す。候補がなければ出さない。種類名が`Boss`で始まる行(中ボス)は抽選から外し、`SpawnBoss`でだけ出す。
- 出現位置は、自機からランダムな向きに、`spawnDistanceRange`(最小と最大、初期値8と15)の間のランダムな距離だけ離れた点。フィールドの外(`fieldRadius − 敵の半径`より外)になったら、縁へ押し戻さずに向きと距離を選び直す(上限はコードの定数)。最小と最大が逆なら入れ替えて扱う。上限まで収まらなければ、フィールド内で自機からいちばん遠い点に出す(2026-12-01)。
- フェーズが変わっても、出ている敵は消さない。
- ボーナス専用の凍結処理は作らない。ボーナスは、一発で凍る設定の敵を多く出すことで表す。敵の調整は人間が敵一覧で行う。
- 敵一覧(`EnemyDefinition`の配列)を読む`const`の関数(`GetDefinitions`)を持つ。フェーズ表の検証と編集画面で敵のIDを使うため。

## 6. フェーズ表

- 保存先は`Resources/Json/PhaseData/PhaseTable.json`。`Resources/Json/EnemyData/`と`Resources/Json/GameData/`は使わない。
- 形:

```json
{ "phases": [
  { "type": "Normal", "bossId": "boss1", "spawnInterval": 1.0, "spawnPerInterval": 3, "maxEnemies": 60,
    "weights": { "chase": 3.0, "fast": 1.0 } }
] }
```

- 10行にする。5行目と9行目は`"Bonus"`、10行目は`"Boss"`。`bossId`は1〜9行目が`boss1`〜`boss9`、10行目が`bossFinal`。
- 検証の内容:
    - 10行あること
    - `type`が3種類のどれかであること
    - 重みのIDが敵一覧に存在すること
    - 重み、1回に出す数、最大数が0以上であること
    - 種類が`Boss…`の行に正の重みが付いていないこと
    - `bossId`が敵一覧に存在し、種類が`Boss…`であること
    - 間隔が正の値であること
- 検証に失敗したら、敵一覧と同じく例外を出す。敵一覧にあっても重みに書いていない種類は、重み0として扱う。Release構成では読み込みだけ。
- 初期の中身は仮。間隔1.0秒、1回3体(元の保存値)をもとにし、敵`chase`と`fast`の重みを置く。ボーナスは1回に出す数と最大数を大きめにする。数値は人間が調整する。
- 編集画面で行うこと(2026-12-01に変更、2026-12-02にC4で経験値を外した):
    - 全10行を1つの表で編集する。重みは敵一覧の中ボス以外の全種類を列に並べる。中ボスは行ごとに、敵一覧の種類が`Boss…`の行から選ぶ(`bossId`の列)。今のフェーズの行は背景色で目立たせる
    - `Apply`(検証して、保存せずに今のゲームへ反映)、`Save`(検証して保存し、反映)、`Reload`(読み直して反映)。`Apply`した値は、保存しなければシーンをやり直すとJSONの値に戻る
    - 目安の数字: 各行の毎秒の数(`spawnPerInterval`÷`spawnInterval`)、今いる敵の数(`GameScene`が`PhaseDirector`へ毎フレーム渡す)
    - 現在のフェーズと、中ボスの状態(待ち中と出るまでの残り秒、出現中、クリア)の表示
    - 行ごとの、そのフェーズへ飛ぶボタン(デバッグ用。反映済みの表の行へ移る。出ている中ボスを消してから飛び、待ち時間を数え直す)

## 7. C3との境界

- C3の受け持ち: ゲームオーバーの条件、HPやフェーズの常時表示(HUD。フェーズの表示は2026-12-01になくした)、`EnemyDefeatInfo.chainId`。経験値玉は作らないまま、経験値ごとなくした(2026-12-02、C4)。
- 先に実装した側が作るもの: `Player::SetInputEnabled(bool)`、`GameScene::UpdateTimeScale()`。
- C3が読む関数: `int32_t GetPhase() const`、`bool IsBonusPhase() const`、`bool IsBossPhase() const`。`float GetExpRatio() const`と`void AddExp(int32_t amount)`は経験値とともになくした(2026-12-02、C4)。(`GetLevel`は強化とともになくした。)
