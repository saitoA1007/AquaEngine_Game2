# C7 シーンの演出(氷の幕・開始のワンクッション・敗北・タイトル)

確定日: 2026-12-04。仕様の正本は[GameSpec.md](GameSpec.md)。この文書は、C7の確定設計の全文と実装の記録。

設計子flow-direction(2026-12-02〜04)。ユーザーの言葉: 方向の選択のあと「設計は確定」。実装方針(ファイル名込み)は「この方針で決める」。
数値はすべて仮。ゲームで見て`DebugParameter`で詰める。保存済みJSONの値は書き換えない。

## ユーザーの言葉と選択
- 残りタスク:「タイトル画面の見た目作成」「敗北演出の作成」「開始時のワンクッション作成」(勝利の演出は大ボスの後)。
- C7(オリジナルのシーン遷移): 「一緒に作る」。幕は「霜が張って割れる」。
- 敗北:「スローで核が砕けて、凍り付く演出を入れる。GAME OVERの文字の色とかもしっかり世界観に合わせたい」。文字は「凍った文字」。
- 開始:「カメラが降りて核が現れる」。
- タイトル: 「3Dのフィールドを背景に」。構図は「A 中央構図」。作品名は「仮のまま作る」「凍りながら現れる」。決定は「核が弾んでから閉じる」。飾りは「エフェクトとかパーティクルで少し飾りはしたい」→「核から昇る冷気の粒」「フィールドに舞う氷の粒」。
- 段階: 「3段階に分ける」(①幕と開始 → ②敗北 → ③タイトル)。

## 大ボス(final-boss)との約束
- 2026-12-05: この節の撃破からクリアと「FINAL PHASE」の出し方は、C9の大ボスの登場・撃破の演出に置き換えた([C9_BossFinale.md](C9_BossFinale.md))。以下はC7の時点の約束。
- 大ボスを倒した瞬間に`IsCleared`→`EndGame(kClear)`(今のまま。`clearDelay`は入れない)。大ボスの実装は`GameScene`、`PhaseDirector`、`CheckGameEnd`を触らない。
- `EndGame`より後(終わりの演出→選択肢)はflow-directionの持ち分。`kClear`は当面すぐに選択肢を出す。
- 「FINAL PHASE」の文字は`PhaseBannerView`のまま。大ボスの前触れは作らない。
- あとで作るもの(勝利の演出)のユーザーの構想:「カメラの動き込みでボスが割れるのを派手にエフェクトとかも付けて見せれたらうれしい」。「終わりの演出→選択肢」の枠に入れる。

## エンジンの制約(調べて分かったこと)
- 遷移の絵は描かれない(`SceneManager::Draw`の`sceneTransition_->Draw()`がコメントアウト、`Fade`の中身もコメントアウト)。遷移の間(`Fade::GetMaxTime` 0.5秒)はシーンの`Update`だけ止まり、オブジェクトの更新と描画は続く。切り替えは「前のシーンの破棄→生成→`Initialize`→`Update`1回」。
- **幕は文字を隠せない**: 2Dは`SceneRenderManager::Draw2dExecute`で`DefaultPass`の中を、PSOの種類(`DefaultSprite`、`Text`)ごとにまとめて描く。A11eの`SpriteOrderAnchor`で「全部の絵→全部の文字」に固定されている。パスの順は`{"ShadowPass","DefaultPass"}`だけで、2Dを`DefaultPass`より後に送る方法はない。→ アプリ側の代わり(ユーザー採用): 幕が閉じ始めたら、各シーンの文字を幕の閉じに合わせて薄めて消し、開き終わるまで文字を出さない。
- `SubmitSprite`は常に`Draw2dType::Normal`(2Dの加算はない)。絵どうしは送った順(作った順)に描く。幕は各シーンで最後に作る。

## 1. 氷の幕(C7)
- 閉じる: 四辺から霜が中央へ伸び、0.5秒(`closeTime`)で全面を覆う。覆い切った幕は暗い紺の地(0.03, 0.06, 0.14)に、淡い水色の霜の模様。
- 開く: 水色の割れ目が走り(短い時間)、幕が消えると同時に大きな氷のかけらが画面の外へ飛び散る(0.6秒、`openTime`)。
- 使う所: タイトル→ゲーム、やり直し(ゲーム→ゲーム)、タイトルへ(ゲーム→タイトル)。起動直後のタイトルには幕を出さない。
- 仕組み: 各シーンが`SceneCurtainView`を1つ、最後に作る。出ていくシーンは幕が閉じ切ってから`isFinished_`を立てる。「閉じたまま切り替わったか」は静的なメンバで持つ(`InputDeviceTracker`と同じ)。入ってくるシーンは閉じた幕から始めて開く。時間は止まらない時間(`FpsCounter::GetDeltaTime`)。`Fade`は変えない(0.5秒の間、幕は閉じたまま描かれる)。
- 画像(白一色・形はアルファ、色はプログラム): `Resources/Textures/UI/Curtain/`の`CurtainFrostEdge.png`(一辺の霜。4辺で回して使う)、`CurtainFrostFace.png`(全面の霜の模様)、`CurtainCrack.png`(割れ目)。かけらは`PhaseShard01〜04.png`を大きくして流用。

## 2. 開始時のワンクッション(約1.6秒)
- 幕が開くのと同時に、カメラが高い所(距離60、`introDistance`)から今の距離(25)へ降りる(ease out、`introTime` 1.6秒)。
- その間に自機のつらら核が0から弾んで現れ、枠2つは速く回ってから落ち着く。
- 降り切った瞬間に「PHASE 1 / 10」と足元の衝撃波(今あるもの)を出し、操作できるようにする。
- クッションの間: 雑魚は出ない、中ボスまでの3秒は数えない、移動も撃つこともできない。操作パネルは幕が開き切ってから出す。
- タイトルから入るときも、やり直しのときも同じ。

## 3. 敗北の演出
1. 最後の被弾: 閃光・欠片・揺れ・ヒットストップは今のまま。入力はここで切る。
2. スロー: 世界を0.25倍(`defeatSlowScale`)で1.2秒(`defeatSlowTime`、止まらない時間)。その間にカメラが自機へ寄る(距離25→15、止まらない時間で)。
3. スローに入った瞬間、冷気の核が大きく砕けて自機が消える(欠片は普段より大きい`defeatShardRadius`)。丸影も一緒に消す(U3の「終わりでも消さない」の例外)。
4. 凍り付き: スローが終わったら世界を止め、0.8秒で画面の端から霜が張る(幕を途中まで閉じる)。画面全体に淡い水色を薄く重ねて、色が抜けたように見せる(グレースケールのポストエフェクトは切り替えしかなく、共有のポストエフェクトの設定も変えないため)。
5. 「GAME OVER」: 霜の白に近い淡い水色(0.85, 0.95, 1.0)、縁は暗い紺(`OutlinedText`)。少し大きい所から縮みながら現れる。後ろの黒い板は暗い紺の半透明に。
   - 2026-12-06: 確定設計の「0.3秒後に文字へ割れ目が入る」は取りやめた。代わりの「後ろに割れた氷の板」(C7b)も作らない(「実装の記録」の「設計から変えた所・作らなかった所」)。
6. 選択肢: 1秒後に「やり直す/タイトルへ」。後ろに操作パネルと同じ砕けた氷の板。選んでいる項目は白+水色の印(六角キーの絵)、選んでいない項目は灰青。
7. 決定で、画面に張った霜からそのまま幕が閉じる(文字は薄れて消える)。
- CLEAR: 今はすぐに選択肢を出したまま。文字だけ同じ縁取りにそろえる(水色、割れ目なし)。
  - 2026-12-05: クリアの画面はC9で「氷の世界が輝く」に作り込んだ(撃破の演出の後に開く。選択肢と幕は今のまま)。[C9_BossFinale.md](C9_BossFinale.md)。

## 4. タイトル
- 構図A: カメラは斜め上からフィールドの中心のまわりをゆっくり回る(1周40秒)。上に作品名、中央に自機の核と枠(ゆっくり上下・回転)、下に「Spaceでスタート」(入力で切り替えはA11のまま)。
- 背景はゲームと同じフィールドと結晶、空、ライト。フォグを切る処理はやめる。
- 作品名(仮の文字のまま): 字の間が広い所から詰まりながら濃くなって現れる。その後、後ろの氷の破裂(`ComboBurst.png`)がゆっくり脈打つ。淡い氷色、縁は紺。
- 案内はゆっくり明滅(周期1.6秒)。
- 飾り: 核から水色と白の小さな粒がゆっくり昇り続ける。フィールド全体に小さな氷の粒が漂い、ときどき光る(どちらもエンジンのエフェクト、色は水色と白)。
- 決定: 核が一瞬大きくなり白く光る(`PlayerView::PlayPulse`/`PlayFlash`)、案内が速く点滅し、約0.3秒後に幕が閉じる。閉じる間に文字は薄れて消える。

## 実装方針(段階とファイル)
段階①〜③は、ユーザーの「段階1から3まですべて一気にやっていいよ。」で1本のパッチにまとめて作った。パスは`Project/Application/`から。

### 段階① 氷の幕と開始のワンクッション
- 新: `Game/UI/SceneCurtainView.h/.cpp`(`IGameObject`。`Open()`、`Close()`、`IsClosed()`、`IsOpened()`、静的な「閉じたまま切り替わった」)。画像3枚(`Resources/Textures/UI/Curtain/`)。
- `TitleScene`: 決定で`Close()`→閉じ切って`isFinished_`。起動直後は幕なし。
- `TitleView`: `SetTextAlpha(float)`(幕に合わせて文字を薄める)。
- `GameScene`: `UpdateIntro`。始まりに`Open()`、`SetInputEnabled(false)`、`player_->PlayAppear()`、`gameCamera_->StartIntro()`、`phaseDirector_->SetPaused(true)`。降り切ったら最初の`ApplySpawnRule()`(今は呼ぶまで雑魚が出ない作り)、`SetPaused(false)`、`Show(1, n, 0)`、入力を有効に。操作パネルは幕が開き切ってから。やり直し/タイトルへは`Close()`し、文字を出す部品(連鎖数、アイテムの文字、終わりの表示)を薄めるか隠して、閉じ切ってから`isFinished_`。
- `GameCamera`: `StartIntro()`、`IsIntroFinished()`。
- `Player`: 入力を切っている間は移動もしない。`PlayAppear()`を`PlayerView`へ渡す。
- `PlayerView`: `PlayAppear()`(核の大きさを0から弾ませ、枠を速く回して落ち着かせる)。
- `PhaseDirector`: `SetPaused(bool)`(止めている間は中ボスまでの時間を数えない)。
- `ItemManager`: `SetLabelVisible(bool)`。
- 文書: 新`docs/design/C7_SceneDirection.md`(この設計の正本)、`GameSpec.md`(流れと変更履歴)、`C5_SceneFlow.md`(4節のC7)。`.vcxproj`/`.filters`に登録。

### 段階② 敗北の演出
- 新: `Scene/DefeatSequence.h/.cpp`(普通のクラス、`GameScene`が持つ。止まらない時間で「スロー→凍り付き→終わり」、`GetTimeScale()`、`IsFinished()`)。画像`Resources/Textures/UI/GameOver/GameOverCrack.png`。
- `GameScene`: `EndGame(kGameOver)`でシーケンス開始(すぐ`Open`しない)。スローの入りで`player_->Shatter()`、大きな欠片、`gameCamera_->StartDefeatZoom()`。凍り付きの入りで`curtain_->CloseTo(defeatFrostProgress)`と`gameOverView_->PlayFreeze()`。終わったら`Open(kGameOver)`。`UpdateTimeScale`はヒットストップ(0)>スロー(0.25)>終わり(0)の順。`kClear`はすぐ`Open`。
- `SceneCurtainView`: `CloseTo(progress, time)`。やり直しはその途中から`Close()`。
- `Player`: `Shatter()`(核・枠・丸影を描かない)。`U3_PlayerShadowDamage.md`に例外を書く。
- `GameCamera`: `StartDefeatZoom()`。
- `GameOverView`: 作り直し(`OutlinedText`、凍った「GAME OVER」(割れ目は取りやめ)、紺の板、`ControlGuidePanelFace/Edge.png`の板、六角キーの印、`PlayFreeze()`、`FadeOutTexts(time)`)。

### 段階③ タイトル
- 新: `Game/Camera/TitleCamera.h/.cpp`、`Game/UI/TitleCoreView.h/.cpp`(`PlayerView`を持つ。`PlayDecide()`)、`Game/Effect/TitleAmbientEffect.h/.cpp`(`PlayerHealEffect`にそろえる。アセットがなければ何も出さない)、`Resources/Json/Effects/TitleCoreAura.json`、`TitleIceDust.json`、`Game/Field/FieldAssetNames.h`(フィールドの素材名を`GameScene.h`から移して共有)。
- `TitleScene`: 空・ライト・`Field`・`FieldScenery`・`TitleCamera`・`TitleCoreView`・`TitleAmbientEffect`・`TitleView`・`SceneCurtainView`。フォグを切る処理を消す。決定は「反応→幕→終わり」。
- `TitleView`: 背景の板をやめる。作品名の出方、破裂の脈、案内の明滅、決定時の速い点滅、文字を薄める。
- `GameScene.h`: 素材名を`FieldAssetNames.h`から読む。

## 実装の記録(2026-12-04)

段階①→②→③の順に作り、各段階の終わりでDebug x64のビルドが通ることを確かめた。ゲームの起動と操作の確認はしていない(人間が触って確かめる)。数値はすべて仮で、保存済みのJSONはない(コードの初期値が効く)。

### 設計から変えた所・作らなかった所
- **「GAME OVER」の割れ目は作らなかった**: 割れ目は文字の上に描く絵だが、2Dは「全部の絵→全部の文字」の順に描かれ、絵を文字の上に重ねられない(「エンジンの制約」の「幕は文字を隠せない」と同じ理由)。回避策は作らず、画像`GameOverCrack.png`もパッチに入れていない。
  - 人間の判断: 代わりの案から「後ろに割れた氷の板(推奨)」を選んだ(C7b。文字の後ろにひびの入った氷の板を絵として置き、0.3秒後にひびが走る)。その後、2026-12-06に「C7bはいらない」として取りやめた。「GAME OVER」は割れ目も板もない今の形で確定。
- 調整値の名前: スローは`DebugParameter`「DefeatSequence」の`slowScale`/`slowTime`/`freezeTime`(設計の`defeatSlowScale`/`defeatSlowTime`)。
- ゲームオーバーの演出のスローの間は、敵が砕けた核に当たっても被弾にしない(HP0のまま閃光・欠片・ヒットストップが重ならないように)。残った弾で中ボスを倒しても、回復とフェーズの表示は出さない。
- タイトルの2Dの描画順を固定するため、`TitleScene`でも`SpriteOrderAnchor`を最初に作る(作品名の後ろに破裂の絵を置いたため)。
- タイトルのライトはゲームと同じ値を`DebugParameter`「TitleScene」の`Light`に別に持つ。

### 段階① 氷の幕と開始のワンクッション
- `Game/UI/SceneCurtainView`: 状態は開いている/閉じる途中/途中まで閉じて止まっている/閉じ切った/開く途中。`Close()`、`CloseTo(progress, time)`、`Open()`、`IsClosed()`、`IsOpened()`、`GetRemainingCloseTime()`、`GetTextAlpha()`(開いているとき1、閉じる途中は1−閉じ具合、それ以外は0)。静的な`isCarriedClosed_`は閉じ切ったときに立ち、`Open()`で下ろす。作ったときに立っていれば閉じた幕から始まる。
    - 描き方: 四辺それぞれに紺の地の板と霜の縁の板を、閉じ具合に合わせて中央へ伸ばす。閉じ具合が`faceStart`を越えると全面の霜の模様が濃くなる。開くときは割れ目が`crackTime`で広がり、残りの時間でかけら(`PhaseShard01〜04.png`)が画面の外へ飛ぶ。乱数のシードは固定。
    - 調整値「SceneCurtain」: `Time`(`closeTime` 0.5、`openTime` 0.6、`crackTime` 0.15)、`Look`(地・霜・模様・割れ目の色、`frostHeight`、`fillRatio`、`faceStart`)、`Shard`(数、大きさ、速さ、回転、最後の大きさ、色2つ)。
    - 画像: `Resources/Textures/UI/Curtain/`の`CurtainFrostEdge.png`(1024x256)、`CurtainFrostFace.png`(1024x576)、`CurtainCrack.png`(1024x576)。白一色で形はアルファ。生成はBlenderのPython(シード固定)。
- `GameCamera`: `StartIntro()`、`IsIntroFinished()`、`StartDefeatZoom()`。降下と寄りの時間は止まらない時間で進む。調整値「GameCamera」の`Intro`(`introDistance` 60、`introTime` 1.6)と`Defeat`(`defeatDistance` 15、`defeatZoomTime` 1.2)。
- `Player`: 入力を切っている間は移動しない。`PlayAppear()`、`Shatter()`(核・枠・照準・丸影を描かない)。
- `PlayerView`: `PlayAppear()`。調整値「PlayerView」の`Appear`(`appearDelay` 0.3、`appearTime` 0.7、`appearOvershoot` 1.7、`appearSpinScale` 6、`appearSpinTime` 1.4)。
- `PhaseDirector`: `SetPaused(bool)`。`ItemManager`/`ItemView`: `SetLabelVisible(bool)`。
- `GameScene`: `StartIntro`/`UpdateIntro`/`FinishIntro`/`StartLeaving`。最初の`ApplySpawnRule()`と「PHASE 1 / 10」はワンクッションの終わりへ移した。

### 段階② 敗北の演出
- `Scene/DefeatSequence`: 「スロー→凍り付き→終わり」を止まらない時間で進め、状態が変わったフレームに`Update`がtrueを返す。`GetTimeScale()`はスローの間だけ`slowScale`、それ以外は0。調整値「DefeatSequence」(`slowScale` 0.25、`slowTime` 1.2、`freezeTime` 0.8)。
- `GameScene`: `EndGame(kGameOver)`で`StartDefeat()`(シーケンス開始、`player_->Shatter()`、`defeatShardRadius`の欠片、カメラの寄り)。`UpdateDefeat()`で、凍り付きの入りに`curtain_->CloseTo(defeatFrostProgress, freezeTime)`と`gameOverView_->PlayFreeze()`、終わりに`Open(kGameOver)`。`kClear`はすぐ`Open`。`UpdateTimeScale`はヒットストップ(0)→ゲームが終わった後(シーケンスの速さ)→1の順。調整値「GameScene」の`Defeat`(`defeatShardRadius` 1.5、`defeatFrostProgress` 0.35)。
- `GameOverView`: 作り直し。見出しは`OutlinedText`(GAME OVERは淡い水色、CLEARは水色、縁は紺)で、少し大きい所から縮みながら現れる。後ろは紺の半透明の板。選択肢の後ろに操作パネルと同じ板、選んでいる項目の左に六角キーの印。`PlayFreeze()`で淡い水色を画面に重ねる(`freezeTintTime`で濃くなる)。`FadeOutTexts(time)`で文字を薄める。調整値「GameOverView」の`Time`/`Title`/`Option`/`Screen`。

### 段階③ タイトル
- `Game/Field/FieldAssetNames.h`: フィールドの素材名と空の画像名を`GameScene.h`から移した(名前空間`FieldAssetNames`)。
- `Game/Camera/TitleCamera`: 調整値「TitleCamera」(`orbitPeriod` 40、`distance` 12、`pitchDeg` 22、`lookHeight` 1.8)。核が画面の中央で見える大きさになるよう、距離はゲームより近い。
- `Game/UI/TitleCoreView`: `PlayerView`を持ち、調整値「TitleCoreView」(`basePosition`、`bobHeight`、`bobPeriod`、`turnPeriod`、`coreLiftHeight`)で上下させ、狙いの向きを回して核と枠を回す。`PlayDecide()`で`PlayPulse`と`PlayFlash`。`PlayerView`の調整値「PlayerView」はゲームと共有する。
- `Game/Effect/TitleAmbientEffect`: `TitleCoreAura`と`TitleIceDust`を1つずつ作り、`Start`で出し続ける(ループ)。調整値「TitleAmbientEffect」の`dustCenter`。
- エフェクト: `Resources/Json/Effects/TitleCoreAura.json`(粒`TitleCoreAuraDot`)、`TitleIceDust.json`(粒`TitleIceDustGrain`と、ときどき光る`TitleIceDustGlint`)。粒の定義は`Resources/Json/GameData/`。`BossLaserEmberDot.json`を雛形に生成した。
- `TitleView`: 背景の板をやめた。作品名は字の間が`spreadSpacing`広い所から詰まりながら濃くなり、現れ切ってから`ComboBurst.png`の破裂が脈打つ。案内は1.6秒周期で明滅し、`PlayDecide()`で速く点滅する。調整値「TitleView」の`Title`/`Burst`/`Prompt`。
- `TitleScene`: 空・ライト・`Field`・`FieldScenery`・`TitleCamera`・`TitleCoreView`・`TitleAmbientEffect`・`TitleView`・`SceneCurtainView`。フォグを切る処理(`DisableFog`/`RestoreFog`)を消した。決定で核と案内の反応→`decideDelay`(0.3秒)→`Close()`→閉じ切って終了。調整値「TitleScene」の`Light`と`Decide`。
