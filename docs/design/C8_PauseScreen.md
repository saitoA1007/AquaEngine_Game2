# C8 ポーズ画面

設計確定: 2026-12-05(設計子pause-screenとの相談で、ユーザーが「確定」)。実装: 2026-12-05(Debug x64のビルドまで。ゲームでの確認はまだ)。
決めた数値はすべて仮で、ゲームで見て`DebugParameter`で詰める。

## ユーザーの言葉と選んだもの

- 2026-12-04「ゲーム自体は完成したので、ここからある程度作り込んでいきます。作りたいのは・ポーズ画面 …」
- 選んだもの(すべて推奨案): 開き方「ESCとパッドSTART」、項目「つづける/やり直す/タイトルへ」、見た目「終わりの表示とそろえる」、文字を出す部品「ポーズ中は隠す」、演出中「操作できる間だけ開く」、再開「すぐに再開」。

## 1. 開き方と閉じ方

- 入力コマンド`Pause`: ESC(`DIK_ESCAPE`)とパッドのSTART(`XINPUT_GAMEPAD_START`)。どちらも押した瞬間。`GameScene::InputRegisterCommand`で登録する。
- 閉じているときに`Pause`が入ったら、開けるときだけ開く。開いているときに`Pause`が入るか、「つづける」を決定したら閉じる。
- 開けるのは自機を操作できる間だけ。判定は`GameScene::CanOpenPause()`の1か所にまとめる。次の間は開けない(押しても何も起きない)。
  - 開始のワンクッションの間(`isIntroActive_`)
  - ゲームが終わった後(`isGameEnded_`。ゲームオーバーの演出、終わりの表示、クリア)
  - 幕が閉じる間(`isLeaving_`)
  - 大ボス戦の登場・撃破の演出の間(C9。`BossIntroSequence`と`BossVictorySequence`の`IsActive()`。`GameScene::IsBossFinaleActive()`で`CanOpenPause()`に足した。[C9_BossFinale.md](C9_BossFinale.md))
- ヒットストップ中は開いてよい。

## 2. 止めるもの

- 開いている間はタイムスケールを0にする。`FpsCounter::SetTimeScale`を呼ぶのは`UpdateTimeScale`だけ。判定の順は上から「ポーズ中(0)」→「ヒットストップ(0)」→「ゲームが終わった後」→「大ボスの演出(C9)」→「1」。
- 開いたとき: `player_->SetInputEnabled(false)`(狙いも止める)、`padVibration_->Stop()`。ポーズ中は`padVibration_->Update()`を呼ばない。
- 閉じたら、すぐに再開する(板と文字のフェードアウトと同時にゲームが動く)。`SetInputEnabled(true)`に戻す。
- ポーズ中は`CheckGameEnd`を呼ばない(F8のデバッグのクリアでポーズのまま終わらないため)。
- 止まらない時間で動くもの(`GameCamera`の揺れ、`GameHud`のHPアイコンの弾みと回復の光、幕、終わりの表示、入力の判定)はポーズ中も進む。HPアイコンの弾みと光(最長0.6秒)は最後まで進んでよい。

## 3. 文字を出す部品

2Dは「全部の絵→全部の文字」の順で描く(`SpriteOrderAnchor`、[A11_ScreenLayout.md](A11_ScreenLayout.md))ので、暗い板を重ねてもほかの部品の文字は板の上に残る。そのため開いたら次を隠し、閉じたら戻す。

- `ComboPopupView`(HIT表示)、`ItemManager`のアイテムの文字(`SetLabelVisible`)、`PhaseBannerView`、`ControlGuideView`。
- どれも`SetVisible`は描くかどうかのフラグだけで、状態は消さない。止まっている時間なので、HIT表示やフェーズの表示は閉じた後に続きから出る。
- 中ボスの目印(`BossMarkerView`)と3DのHPアイコンは絵だけなので隠さない(暗い板の下になる)。

## 4. 項目と操作

- 「つづける」「やり直す」「タイトルへ」を縦に並べる。開いたときは「つづける」を選んだ状態。
- 上下(`MenuUp`/`MenuDown`、スティックは倒した瞬間をしきい値で読む)で1段ずつ動かし、端では反対の端へ回り込む(「つづける」で上なら「タイトルへ」、「タイトルへ」で下なら「つづける」。キー、十字キー、スティックのどれでも同じ)。2026-12-05、ユーザーの言葉「ポーズ画面で、端から端への選択肢に行けるようにして(つづけるを上に行くとタイトルへになるみたいな)」で、最初の「端で止まる」から変えた。終わりの表示(`GameOverView`)は端で止まるまま。`Decide`(Space、A)で決定する。マウスでは選ばない。確認の画面は出さない。
- 「つづける」: 閉じる。
- 「やり直す」「タイトルへ」: 終わりの表示と同じ`StartLeaving`の流れ。幕が閉じ、閉じ切ったらシーンを終える(行き先は`Game`/`Title`)。ポーズの文字は幕が閉じる間に薄めて消す。出ていく間も時間は止めたまま(`isPaused_`は立てたまま)。
- 幕が閉じ切ったかは`UpdateLeaving`が見る。終わりの表示からでもポーズ画面からでも同じ(以前は`UpdateGameEnd`の中で`isGameEnded_`が立っているときだけ見ていた)。

## 5. 見た目

終わりの表示([C7_SceneDirection.md](C7_SceneDirection.md)の`GameOverView`)とそろえる。新しい画像は作らない。

- 画面全体に暗い紺の半透明の板(`GameOverView`の`dimColor`と同じ色)。
- 見出し「PAUSE」は凍った文字(`OutlinedText`、縁は暗い紺、影あり)。色は「GAME OVER」と同じ霜の白に近い淡い水色(0.85, 0.95, 1.0)を初期値にした(落ち着いた止まった感じに合うため。「CLEAR」の水色はクリアの喜びに取っておく)。
- 選択肢は操作パネルと同じ砕けた氷の板(`panelFace`、`panelEdge`)の上に並べる。選んでいる項目は白と左の六角キーの印(`keyFace`、`keyRim`)、選んでいない項目は灰青。
- 開くときと閉じるときは短いフェード(`fadeTime`)。見出しを縮ませる動きはつけない。途中で開閉が変わっても今の濃さから続ける。
- 時間は止まらない時間(`FpsCounter::GetDeltaTime`)で数える。
- 描く順: `PauseView`は`GameOverView`の次、幕(`SceneCurtainView`)より前に作る(幕を一番手前に保つ)。

## 6. 実装の形

- `Project/Application/Game/UI/PauseView.h/.cpp`(`IGameObject`)。`GameOverView`と同じ作り(コンストラクタで入力・フォント・白い画像・`ControlGuideTextures`を受け取る、`Open`、`Close`、選ばれた項目を返す`GetChoice`、`FadeOutTexts`)。共通化の基底クラスは作らない。
- `GameScene`: `isPaused_`、`Pause`の登録、`CanOpenPause()`、`UpdatePause()`、`OpenPause()`、`ClosePause()`、`UpdateLeaving()`、`UpdateTimeScale`の判定、`PauseView`の生成。`Initialize`で`isPaused_`を戻す(デバッグのリセットでポーズのまま始まらない)。
- `Update`の順: 敵 → 自機の弾 → 開始のワンクッション → `CheckGameEnd`(ポーズ中は呼ばない) → `UpdatePause` → `UpdateGameEnd` → `UpdateLeaving` → `UpdateTimeScale` → 振動。終わりの判定の後にポーズを見るので、HPが0になったフレームにポーズは開かない。

## 調整値(`PauseView`)

| 名前 | 初期値 | 意味 | エディタの場所 |
| --- | --- | --- | --- |
| `fadeTime` | 0.15 | 開閉で板と文字が現れる・消えるまでの時間(秒) | `PauseView` > `Time` |
| `titlePosition` | (640, 240) | 見出しの中心(画面座標) | `PauseView` > `Title` |
| `titleSize` | 96 | 見出しの文字の大きさ(px) | `PauseView` > `Title` |
| `titleColor` | (0.85, 0.95, 1.0, 1.0) | 「PAUSE」の色 | `PauseView` > `Title` |
| `titleOutlineColor` | (0.03, 0.06, 0.16, 1.0) | 見出しの縁の色 | `PauseView` > `Title` |
| `titleShadowColor` | (0.0, 0.02, 0.08, 0.6) | 見出しの影の色 | `PauseView` > `Title` |
| `titleOutlineRatio` | 0.07 | 見出しの縁の太さ(文字の大きさに対する割合) | `PauseView` > `Title` |
| `optionPosition` | (640, 380) | 一番上の選択肢の中心 | `PauseView` > `Option` |
| `optionSpacing` | 70 | 選択肢の縦の間隔(px) | `PauseView` > `Option` |
| `optionSize` | 44 | 選択肢の文字の大きさ(px) | `PauseView` > `Option` |
| `selectedColor` / `unselectedColor` | 白 / (0.5, 0.6, 0.72) | 選んでいる・いない項目の色 | `PauseView` > `Option` |
| `panelSize` | (380, 270) | 選択肢の後ろの板の大きさ(px) | `PauseView` > `Option` |
| `panelOffset` | (0, 70) | 板の中心の、一番上の選択肢からのずれ(px) | `PauseView` > `Option` |
| `panelColor` / `panelEdgeColor` | 終わりの表示と同じ | 板の面と縁の色 | `PauseView` > `Option` |
| `markerSize` / `markerGap` | 30 / 18 | 印の一辺と、項目の左端との距離(px) | `PauseView` > `Option` |
| `markerFaceColor` / `markerRimColor` | 終わりの表示と同じ | 印の面と縁の色 | `PauseView` > `Option` |
| `stickThreshold` | 0.5 | スティックを倒したと見なすしきい値 | `PauseView` > `Option` |
| `dimColor` | (0.02, 0.04, 0.12, 0.55) | 画面を暗くする板 | `PauseView` > `Screen` |

## 変えたファイル

- 追加: `Project/Application/Game/UI/PauseView.h/.cpp`、`docs/design/C8_PauseScreen.md`(この文書)
- 変更: `Project/Application/Scene/GameScene.h/.cpp`、`Project/AquaEngine.vcxproj`、`Project/AquaEngine.vcxproj.filters`、`docs/design/C5_SceneFlow.md`(「ポーズ: 未定」への追記)

保存済みのJSON、EngineSource、共通シェーダーは変えていない。`PauseView`の保存済みJSONはないので、コードの初期値が効く。

## 確かめてほしいこと

- ESCとSTARTで開け閉めできること。開始のワンクッション中、ゲームオーバーの演出中、終わりの表示中、幕が閉じる間には開かないこと。
- ポーズ中に敵、弾、エフェクト、HIT表示が止まり、振動が止まること。閉じたらすぐ続きから動くこと。
- HIT表示、アイテムの文字、フェーズの表示、操作パネルがポーズ中に隠れ、閉じたら戻ること。
- 「つづける」「やり直す」「タイトルへ」がそれぞれ正しく動くこと。幕が閉じる間にポーズの文字が薄れて消えること。
- 見た目(暗さ、「PAUSE」の色と位置、板と選択肢)が終わりの表示とそろっているか。
- ヒットストップ中に開いて閉じても、止まったままにならないこと。
- 撃つボタンを押したまま閉じたとき、すぐ撃ち始める挙動でよいか。

## 未確認のこと

- ゲームを起動しての確認はしていない(Debug x64のビルドまで)。
- 大ボスの登場・撃破の演出中に開けない条件は、C9で足した(ゲームでの確認はC9の確かめることに含める)。
