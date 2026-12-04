# U3 自機の丸影と被弾の反応

設計確定: 2026-12-02(ユーザーの言葉「確定する」)。実装: 2026-12-02(Debug x64のビルドまで。ゲームでの確認はまだ)。
決めた数値はすべて仮で、ゲームで見て`DebugParameter`で詰める。

## ユーザーの言葉

- 「プレイヤーの当たり判定がわかりずらいから、地面に丸影を描画したい。」
- 「ダメージを受けたときのリアクションが小さくてわかりずらいから直したい。」
- 選択: 丸影は「暗い円+水色の輪」、被弾の反応は「自機の閃光と欠片」「画面の揺れ」「ヒットストップ」。最後に「確定する」。

## 1. 丸影

- 大きさは当たり判定と同じ。`Player::radius_`(`Player.json`の`radius`。2026-12-02の保存値は0.1で、直径0.2)を半径にした円で、`radius`を変えれば影も変わる。決め打ちの大きさは使わない。
- 地面のすぐ上(高さ`height` 0.02)に、XZ平面の板(`planeXZ.obj`。半径1)を2枚重ねる。
  - 暗い円: 暗い紺(0.02, 0.04, 0.10)、アルファ0.6。通常の半透明(`kBlendModeNormal`、アルファに1以外を渡して半透明のキューへ入れる)。
  - 水色の輪: 水色(0.4, 0.8, 1.0)、濃さ0.8。加算(`kBlendModeAdd`。照準マークと同じ描き方)。濃さは`ringColor`のアルファ(と色)で上げられる。
  - エンジンでは減算・乗算は加算に置き換わる(`RenderQueue::SubmitInstancing`)ため使わない。
- 画像: `Project/Resources/Textures/Player/`の`PlayerShadowDisc.png`(縁までくっきりした塗りつぶしの円。縁の1.5pxだけなめらか)と`PlayerShadowRing.png`(外周に沿った太さ半径の18%の輪。半径0.1の小さな影でも見えるよう、設計時の8%から太くした)。白一色・128×128で、形はアルファ。輪の外周は円の外周と同じ位置。色はプログラムで掛ける。既存の`circle.png`は外側半分がぼけるので使わない。
- 無敵の点滅中とゲームの終わりでも消さない(判定の位置を見失わないため)。照準と同じく点滅の前に描く。
    - 2026-12-04追記(C7の例外): ゲームオーバーの演出で核が砕けたとき(`Player::Shatter()`)だけ、核・枠・照準と一緒に丸影も消す。砕けた後は操作がないので、判定の位置を見せる必要がないため([C7_SceneDirection.md](C7_SceneDirection.md))。
- 調整値: `DebugParameter`「PlayerShadow」の`discColor`(アルファ込み)、`ringColor`、`height`。
- 構造: `PlayerShadowView`(`Project/Application/Game/Player/`)が描く。`Player::Draw`から位置と半径を渡す。板と画像は`PlayerViewAssets`(`shadowPlate`、`shadowDiscTextureHandle`、`shadowRingTextureHandle`)に入れて、`GameScene`が取得して渡す。

## 2. 被弾の反応

今の点滅、HPの核が砕ける表示、振動はそのまま残す。実際にHPが減った瞬間(`Player::TakeDamage`がtrue)に、次を出す。

- 自機の閃光: 核と枠を白(1, 1, 1)にする(`flashTime` 0.1秒。ゲームの時間で進む)。その後は元の色に戻り、点滅を続ける。閃光の間は点滅で消さない(点滅は閃光の後から)。`PlayerView::PlayFlash()`で始め、`Player::TakeDamage`が呼ぶ。調整値は`DebugParameter`「PlayerView」の`Flash`グループ(`flashColor`、`flashTime`)。
- 氷の欠片: 自機の位置で`ShatterEffectManager::Spawn(位置, shardRadius)`を呼ぶ(敵が割れるのと同じ欠片)。`shardRadius`は自機の半径に連動させない独立した調整値で、0.5(半径0.1に合わせると欠片が見えないため)。
- 画面の揺れ: `GameCamera::StartShake()`で始める。`shakeTime` 0.25秒、`shakeAmplitude` 0.3で、残り時間に比例して弱める。揺れはカメラの位置にだけ足し、追従の位置(`position_`)は変えない。ヒットストップ中も見えるよう、止まらない時間`FpsCounter::GetDeltaTime()`で進める。乱数はシードを固定する。調整値は`DebugParameter`「GameCamera」の`Shake`グループ。
- ヒットストップ: `hitStopTime` 0.08秒だけ世界を止める。止める処理は`GameScene::UpdateTimeScale`の1か所で、条件は`IsGameStopped()`(ゲームの終わり)か`IsHitStopping()`(ヒットストップ中)。残り時間は`GameScene::Update`の最初に、止まらない時間で減らす。止まっている間は弾も撃てない。振動はヒットストップ中も出す(`PadVibration::Update`を止めるのはゲームの終わりだけ)。
- `hitStopTime`と`shardRadius`は`DebugParameter`「GameScene」の`HitReaction`グループ。
- 反応はまとめて`GameScene::PlayDamageReaction()`が出す(`StepEnemies`で`TakeDamage`がtrueのとき)。
- 無敵時間はゲームの時間で進むので、ヒットストップの分だけ実時間で延びる。仕様として受け入れる。
- ゲームオーバーになる被弾(HPが0)でも、閃光・欠片・揺れ・ヒットストップを出す。ヒットストップが終わってもゲームの終わりで止めたまま(タイムスケール0)。リトライはシーンを作り直すので、揺れとヒットストップは残らない。`Initialize`でもヒットストップの残りを0に戻す。
    - 2026-12-04追記(C7): ヒットストップの後は、ゲームオーバーの演出のスロー(0.25倍)を経て止まる。スローの間は敵に当たっても被弾にしない([C7_SceneDirection.md](C7_SceneDirection.md))。

## 3. 関係する設計との約束

- C4d(中ボスの案内と撃破の演出): `Player::Heal`と`HpHudView`の回復はC4dの持ち分。U3は`HpHudView`を変えず、`TakeDamage`・無敵・点滅の仕組みも変えない(閃光を足しただけ)。カメラの揺れとヒットストップの仕組みはU3が作った。C4dが使う場合はこの仕組みに乗る。
- 色は暗い紺、水色、白、敵の朱色の範囲([ArtDirection.md](ArtDirection.md)、A11)。

## 4. 未確認の項目

- 丸影が半径0.1の当たりの大きさで見えるか。大きさが当たりと合って見えるか、床の上で見えるか、色と濃さ。
- 閃光・欠片・揺れ・ヒットストップの強さと長さ。連続で当たったとき、中ボスのレーザーで当たったとき。
- ゲームオーバーになる被弾で壊れないか。リトライ後に揺れや停止が残らないか。
- 揺れの間は、マウスで狙う地点もカメラと一緒に少しずれる(画面の座標から狙いを求めるため)。気になるかどうか。
