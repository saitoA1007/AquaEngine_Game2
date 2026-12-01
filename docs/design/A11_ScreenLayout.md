# A11 画面の統一感と画面構成

確定日: 2026-12-01。仕様の正本は[GameSpec.md](GameSpec.md)、見た目の基準は[ArtDirection.md](ArtDirection.md)。この文書は、A11の確定設計の全文。

- 始まりのユーザーの言葉: 「画面の統一感が低い気がする」。
- 段階1(色の統一)と段階2(操作方法のパネル)に分けて決めた。

## 段階1 色の統一

- 敵は全種類で同じ朱色(1.0, 0.22, 0.05)。警告色に見せる。種類の見分けは色ではなく形(種類ごとのモデル)で付ける(`EnemyList.json`の`color`を全行同じ値にする。敵を足すときも同じ値)。
- 敵の体の周りに、加算の光の板(`planeXZ`+`circle.png`)を重ねて少し光って見せる。凍ると消える。Bloomは輝度0.8を超える所だけに付き、橙・赤は届かないため、板で光らせる。色・大きさ・高さは`DebugParameter`「Enemy」の`Glow`で調整する。
- アイテムの正八面体は水色側(弾+1は白に近い水色、CT-は濃い水色)。見分けは文字で付ける。
- 床は暗い青にして、背景を少し暗くする(ライトは変えない)。
- 値の移り変わりと人間の判断は、[GameSpec.md](GameSpec.md)の「置き換えた判断」(2026-12-01の各項目)を参照。

## 段階2 操作方法のパネル

ユーザーの言葉: 「この見た目で確定」。以前から後回しにしていた「操作方法を常にUIで出す」を、ここで作った。

### 表示

- 画面の右下に、砕けた氷の形の半透明のパネルを1枚置き、その上に3行を並べる。
- 各行は「六角形のキー(中に絵か文字)+操作名(水色)」。撃つの行だけ、右に「長押し」(白)を付ける。
- 内容(コードの割り当てから):

| 行 | キーボードとマウス | パッド |
| --- | --- | --- |
| 移動 | 六角キーの中に文字「WASD」 | 六角キーの中にスティックの丸+文字「L」 |
| 狙う | 六角キーの中にマウスの絵 | 六角キーの中にスティックの丸+文字「R」 |
| 撃つ | 六角キーの中に左ボタンが水色のマウスの絵+「長押し」 | 六角キーの中にトリガーの形+文字「RT」+「長押し」 |

- 色(すべて`DebugParameter`「ControlGuideView」の`Color`):
    - パネルの面は暗い紺(0.05, 0.08, 0.2)の半透明(アルファ0.55が目安。`panelColor`のアルファがパネルの透明度)。パネルの縁と割れ目は水色(0.4, 0.8, 1.0)。
    - 六角キーの面は暗い紺、縁は水色。キーの中の絵と文字は白。マウスの左ボタンとトリガーは水色。
    - 操作名は水色、「長押し」は白。
    - 文字は`OutlinedText`(源直ゴシック EMG 2 - Medium。縁は既存の暗い紺)。新しい色は増やさない。
- 位置(画面の右下からの余白`margin`)、全体の大きさ(`scale`)、行の間隔(`rowSpacing`)、パネルの透明度(`panelColor`のアルファ)は`DebugParameter`「ControlGuideView」の`Layout`と`Color`。初期値はすべて仮(パネル228×194px、余白24px、行の間隔52px、六角キー48px、操作名24px、「長押し」18px、キーの中の文字14px)。
- ゲーム中は常に出す。ゲームオーバーとクリア(`GameScene::EndGame`)では隠す。

### 入力の切り替え

- 最後に触った入力(キーボード・マウス/パッド)の表示だけを出す。
- 判定用の入力コマンド(TitleとGameの両方の`InputRegisterCommand`から`InputDeviceTracker::RegisterCommands`で登録する。`InputCommand`は全シーンで共有され、同じ名前は上書きされるため):
    - キーボード・マウス(`DeviceKeyboardMouse`): W、A、S、D、Space、↑、↓、マウスの左ボタン。押している間。
    - パッド(`DevicePad`): A、十字キー4方向、右トリガー。押している間。
    - マウスの位置の変化と、左右のスティックの倒れ(しきい値`stickThreshold`、初期値0.3は仮。`DebugParameter`「InputDeviceTracker」)は、`InputDeviceTracker`が直接読む。
- `InputDeviceTracker`がシーンの`Update`で毎フレーム判定し、最後の入力を持つ。キーボード・マウスとパッドを同じフレームに触ったときは、今の入力のまま変えない(行ったり来たりしないため)。
- 最後の入力は`static`のメンバで覚え、シーンをまたいでも残す(タイトルをパッドで始めたらゲームもパッドの表示から)。起動時の初期値はキーボード・マウス。
- `Player`の狙いの入力の切り替え(`aimDevice_`)の仕組みは変えない(別の判定)。

### タイトル

- `TitleView`の案内を、キーボード・マウスなら「Spaceでスタート」、パッドなら「Aでスタート」に切り替える(`OutlinedText::SetText`。入力が変わったときだけ)。`GameOverView`は変えない。

### 画像

- 置き場所: `Project/Resources/Textures/UI/ControlGuide/`。白一色で、色はプログラムで掛ける。名前は`Project/Resources`全体で重ならないことを確認済み。テクスチャは名前で取得する。

| 画像 | 大きさ | 内容 |
| --- | --- | --- |
| `ControlGuidePanelFace.png` | 256×208 | 砕けた氷の形の板の面(角を斜めに欠き、辺を内側へ少し折った形) |
| `ControlGuidePanelEdge.png` | 256×208 | 板の縁の線と、4辺から1本ずつ内側へ伸びる割れ目 |
| `ControlKeyFace.png` | 128×128 | 六角キーの面(上下が平らな六角形) |
| `ControlKeyRim.png` | 128×128 | 六角キーの縁の線 |
| `ControlMouse.png` | 128×128 | マウスの輪郭とボタンの仕切りの線 |
| `ControlMouseLeft.png` | 128×128 | マウスの左ボタンの塗り(`ControlMouse.png`と同じ枠で重ねる) |
| `ControlStick.png` | 128×128 | スティックの丸(輪。中に文字を置く) |
| `ControlTrigger.png` | 128×128 | トリガーの形(上が丸く、下が平らな塗り) |

- TD2_2の`AIRecords/AssetWork/Jobs/0c285ab915ee424386785462a6d07b74/sources/build_control_guide.py`でBlender(CLI。`blender --background --python`)から作る。板の形と割れ目の乱数のシードは固定(20261201)。
- 画像は大きくしない(エンジンは起動時にPNGをCPUでBC7へ圧縮する)。中身が変わらない画像は書き直さない(キャッシュが作り直しになる)。

### 実装の構成

| ファイル | 役割 |
| --- | --- |
| `Project/Application/Game/UI/InputDeviceTracker` | 最後に触った入力の判定と保持。判定用のコマンドの登録(`RegisterCommands`) |
| `Project/Application/Game/UI/ControlGuideView`(`IGameObject`) | パネル、六角キー、絵、文字の描画。`SetVisible` |
| `GameScene` | 判定コマンドの登録、`InputDeviceTracker`の生成と更新、画像の取得(`LoadControlGuideTextures`)、`ControlGuideView`の生成、終わったら隠す |
| `TitleScene`、`TitleView` | 判定コマンドの登録、`InputDeviceTracker`の生成と更新、案内の文字の切り替え |

- 描く順: 画像は登録した順に重なる(板の面、板の縁、各行の六角キーの面、縁、キーの中の絵)。文字は画像より上に描かれる(エンジンの保証ではなく、現在の描画の順)。
- `ControlGuideView`は表示する入力を自分の`Update`で決め、`Draw`でも同じものを使う(判定はシーンの`Update`で進むため、切り替えは次のフレームから)。

## 未確認(人間が触って決める)

右下の見た目と大きさ、マウスとパッドを触ったときの切り替え、タイトルの案内の切り替え、タイトルからゲームへ入力が引き継がれるか、ゲームオーバーとクリアで隠れるか、HIT表示やアイテムの文字と重ならないか。
