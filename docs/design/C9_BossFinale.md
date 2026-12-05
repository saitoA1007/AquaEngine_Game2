# C9 大ボスの登場・撃破の演出とクリアの画面

設計確定: 2026-12-05(設計子boss-finale。ユーザー「C9を先に確定」)。実装: 2026-12-05(実装子1本でまとめて。ユーザー「1本でまとめて」)。
Debug x64のビルドまで確認。ゲームの起動と、見た目・タイミング・操作感の確認は人間が行う。
数値はすべて仮。ゲームで見ながら`DebugParameter`で詰める。保存済みJSONの値は書き換えていない。
仕様の正本は[GameSpec.md](GameSpec.md)。大ボスの動きは[C4_FinalBoss.md](C4_FinalBoss.md)、幕・開始のワンクッション・敗北は[C7_SceneDirection.md](C7_SceneDirection.md)、ポーズは[C8_PauseScreen.md](C8_PauseScreen.md)。

## ユーザーの言葉と選択

- 依頼(2026-12-04): 「大ボス戦開始演出」「大ボス撃破演出」「クリア画面をもう少し世界観に合わせて作り込む」。
- 撃破の構想(2026-12-02): 「勝利演出の構想としてはカメラの動き込みでボスが割れるのを派手にエフェクトとかも付けて見せれたらうれしい」。
- 選択(設計子のセッションでユーザーが選んだもの):
  - 撃破: 「寄ってひび→砕ける」。残った雑魚と弾: 「一斉に砕ける」。ひびの見せ方: 「光る割れ目の板」。
  - 登場: 「止めて大ボスを見せる」。止めている間の雑魚と弾: 「止めたまま残す」。出現位置: 「今のまま」。
  - 「FINAL PHASE」の文字: 「登場演出が終了したあと」。
  - クリア画面: 「氷の世界が輝く」。
  - デバッグのクリア(F8): 「大ボスがいれば演出」。
  - 実装の分け方: 「1本でまとめて」。確定: 「C9を先に確定」(C7bのGAME OVERの氷の板はC9の後に作る)。

## 確定した設計

### A. 登場の演出(約2.5秒)
- 9体目の中ボス(フェーズ9の中ボス)を倒したときは、回復の粒だけを出す。「FINAL PHASE」の表示と足元の衝撃波は、ここでは出さない(フェーズ1〜8の中ボスの撃破は今のまま)。
- フェーズ10の大ボスが出た瞬間(`bossDelay`の後、今と同じ`DecideSpawnPosition`の位置)に、次の順で進める。
  1. 世界を止める(タイムスケール0)。入力を切る(`SetInputEnabled(false)`)。雑魚と弾はその場で止める。中ボスの目印は隠す。操作パネルは出したままでよい。
  2. カメラが自機から大ボスへ寄る(注視点を大ボスへ移し、距離25→18。約0.6秒、ease)。
  3. 大ボスの登場(約1.2秒): 床に炎の色の輪が広がる。大ボスが床の下から昇り、大きさは0から弾んで(1を越えてから1へ)現れる。炎の粒の柱が上へ昇る。画面が弱く揺れ続ける。
  4. 燃え上がり: 炎の色の衝撃波、強い揺れ、パッドの振動。
  5. カメラが自機へ戻る(約0.6秒、距離も25へ)。
  6. 世界を動かし、入力を戻す。そこで「FINAL PHASE」と足元の衝撃波を出す(ゲーム開始の`FinishIntro`と同じ出し方)。大ボスは今のとおり`OnSpawn`の全方位から始まる。
- 止めている間はゲームの時間が0なので、`FinalBossEnemy`の待ち時間と迫る動きは進まない。再開してから`fireInterval`(今は2.0秒)待って1発目を撃つ(final-bossで確認済み)。`FinalBossEnemy`と`BossAttacks`は変えない。
- 昇る見た目は描画側だけで出す(見た目の高さと大きさ)。当たりは本当の位置のまま(時間が止まっているので問題ない)。

### B. 撃破の演出(約3秒)
1. とどめ(凍った大ボスへの1発): 大ボスは消さず、凍った姿のまま残す。世界は0.2倍のスロー。入力を切り、自機は当たらない(被弾しない)。
2. カメラが大ボスへ寄る(距離25→14、約0.8秒)。
3. ひび3回(0.35秒ごと): 大ボスの手前に、カメラへ向けた「光る割れ目の板」(ビルボード)を重ね、回ごとに割れ目を広げる。同時に、白い明滅(敵の白く光る処理)、閃光(`SplitFlashEffect`)、小さな破片、小さな揺れ。回を追うごとに強くする。
4. 砕ける: 普段より大きな破片(`ShatterEffectManager::Spawn`の半径を大きく)。炎の残り火が散って水色の粒に変わって消える(炎が吹き消える新しいエフェクト)。白と水色の衝撃波、強い揺れ、振動。同じ瞬間に、残った雑魚が凍って割れ(破片は出す。連鎖数・アイテム・撃破の通知は出さない)、ボスと雑魚の弾、レーザーを消す。雑魚の出現も止める。
5. スローを終える(世界は1倍で動いてよい。敵はいない)。カメラは自機の位置・元の距離へ引いて戻る。
6. 約0.8秒後に`EndGame(kClear)`→クリア画面を開く。
- 時間: カメラ、ひび、演出の段取りは止まらない時間(`FpsCounter::GetDeltaTime`)。破片はゲームの時間で動くので、スローの間はゆっくり飛ぶ。

### C. クリア画面「氷の世界が輝く」(`GameOverView`の`kClear`)
- GAME OVERの「色が抜けて凍り付く」と逆向きで、炎が消えて氷が澄み、光る。
- フィールドに氷の粒が舞い、ときどききらめく: タイトルの`TitleIceDust`をそのまま流用する(ゲームのシーンに作り、クリアのときだけ出す)。
- 画面に淡い白水色の光を重ねる(`PlayFreeze`と対になる。2Dの加算はないので半透明の板)。暗い紺の板はCLEARのときだけ薄くする。
- 「CLEAR」は今の凍った文字(水色、縁は紺)のまま。後ろに光る氷の板を置き、文字と同じく少し大きい所から縮みながら現れる。板の上を斜めのきらめきの帯が走り、間を空けてくり返す。ひびは入れない。
  - 板は「絵」なので文字より奥に描かれる(2Dは「全部の絵→全部の文字」)。きらめきも板の上だけで、文字の上には重ならない。
- 選択肢(やり直す/タイトルへ)、幕、`FadeOutTexts`は今のまま。

### D. デバッグのクリア(F8)
- 大ボスが出ていれば、その場で大ボスにとどめを入れたのと同じ撃破の演出を最後まで流してから、クリア画面へ進む。いなければ今と同じく、すぐ`EndGame(kClear)`。

### E. ポーズ(C8)との約束
- 登場と撃破の演出の間はポーズを開けない(pause-screenがユーザーと決めた「操作できる間だけ開く」)。
- `GameScene::CanOpenPause()`に「大ボスの登場の演出中でない、撃破の演出中でない」を足す。演出のクラスは`IsActive()`を持つ。
- `UpdateTimeScale`の優先の順: ポーズ中(0)→ヒットストップ(0)→ゲームが終わった後(`DefeatSequence`の速さ)→大ボスの演出(その速さ。登場は0、撃破はスローの間0.2、その後1)→1。

### C7b(GAME OVERの氷の板)との重なり
- C7bはC9の後に同じ`GameOverView`を変える。C9のクリア側の追加は、CLEAR専用のメンバ(`clearLightSprite_`、`clearSlab_`、`clearGlint_`)、関数(`RegisterClearParameters`、`CreateClearViews`、`UpdateClear`、`UpdateClearGlintFrame`)、調整値のサブグループ「Clear」にまとめた。既存の関数への手入れは、`UpdateTitle`の暗い板の濃さの呼び分け(1か所)と、`Update`・`Draw`でCLEARのときだけ呼ぶ所だけ。
- 画像はクリア専用(`Resources/Textures/UI/Clear/`)。C7bの`GameOverSlabFace.png`は使わない。

## 実装の記録(2026-12-05)

### 足したもの
| 場所 | 内容 |
| --- | --- |
| `Scene/BossIntroSequence.h/.cpp` | 登場の段取り(寄る→昇る→燃え上がり→戻る→終わり)を止まらない時間で進める。`DefeatSequence`と同じく状態が変わったフレームに`Update`がtrue。`IsActive()`、`GetTimeScale()`(演出の間0)、昇る見た目(`GetRiseHeight`、`GetRiseScale`。ease out cubicで昇り、ease out backで弾む)、カメラと揺れの調整値。調整値「BossIntroSequence」(`Time`/`Camera`/`Rise`/`Shake`) |
| `Scene/BossVictorySequence.h/.cpp` | 撃破の段取り(スローで寄る→ひび×3→砕ける→引いて戻る→終わり)。状態が変わったフレームと、ひびが広がったフレームに`Update`がtrue。`IsStarted()`、`IsActive()`、`GetTimeScale()`、`GetCrackCount()`、回ごとの強さ`GetCrackStrength`(1回目1、以後`crackGrowth`ずつ増える)。調整値「BossVictorySequence」(`Time`/`Camera`/`Crack`/`Shatter`) |
| `Game/Effect/BossFinaleEffect.h/.cpp` | 登場の炎の輪・炎の粒の柱(ループ。昇り終えたら止める)・燃え上がりの衝撃波、撃破の白と水色の衝撃波・炎が吹き消える粒。`EffectPool`で事前に作る。止まらない時間で進める。調整値「BossFinaleEffect」(`floorHeight`) |
| `Game/Effect/ClearIceDustEffect.h/.cpp` | クリアのときだけ`TitleIceDust`を自機の位置の上に出す(止まらない時間)。調整値「ClearIceDustEffect」(`centerOffset`) |
| `Game/Enemy/BossCrackView.h/.cpp` | 光る割れ目の板。`planeXZ.obj`をカメラのワールド行列の向き(右・上・前)から作った行列でカメラへ向け、殻の手前に置いて加算で描く。回ごとに大きく(`startSize`→`endSize`)、広がった瞬間だけ明るく光る(`pulseBoost`、`pulseTime`)。調整値「BossCrackView」 |
| `Resources/Textures/Boss/BossFinaleCrack.png` | 光る割れ目(512×512。中心から放射状に枝分かれするギザギザの線と、中心の光、線のにじみ) |
| `Resources/Textures/UI/Clear/ClearSlabFace.png` | 光る氷の板の面(768×288。角を欠いた多角形、結晶の小部屋のような切り子の濃淡、明るい縁、外へにじむ淡い光) |
| `Resources/Textures/UI/Clear/ClearSlabGlint.png` | きらめきの帯(384×144のコマを横4×縦8。左上から横へ順に帯が左から右へ動く。各コマは板の形で切り抜いてある) |
| `Resources/Json/Effects/`と`GameData/` | `BossIntroRing`(炎の輪+火の粉)、`BossIntroPillar`(火の粉+炎の粒。ループ)、`BossIntroBurst`(炎の輪2つ+火の粉)、`BossShatterWave`(水色と白の輪+氷の粒)、`BossFlameBlowout`(炎の色から水色へ変わる残り火)。既存の`BossRadialRingWave`、`PlayerHealDot`、`BossLaserEmberDot`を型にした |

- 画像とエフェクトの作り方: 共有フォルダの`c9-assets/`(`build_c9_textures.py`、`build_c9_effects.py`。Blender付属のPythonで動かす。乱数はシード固定)。プレビューも同じ場所。リポジトリには入れていない。
- 名前の重複: `BossFinaleCrack.png`、`ClearSlabFace.png`、`ClearSlabGlint.png`と、エフェクト・粒の名前は`Resources`全体で重複しないことを確かめた。

### 変えたもの
| 場所 | 内容 |
| --- | --- |
| `GameScene` | 大ボスが出たら(`SetBossSpawnCallback`で、出したのが大ボスのID)`StartBossIntro`。`UpdateBossIntro`で段取りごとにエフェクト・揺れ・振動・カメラの戻りを出し、終わりで`FinishBossIntro`(入力と目印を戻し「FINAL PHASE」)。`PlayBossDefeatReward`は最後のフェーズへ入るときは回復だけ。撃破の通知が大ボスなら`StartBossVictory`。`UpdateBossVictory`でひび(`PlayBossCrack`)、砕ける(`PlayBossShatter`)、引いて戻る、終わりで`EndGame(kClear)`。`CheckGameEnd`は撃破の演出を始めた後は`IsCleared`でクリアにしない。F8は大ボスがいれば`DefeatFinalBossForDebug`。`CanOpenPause`と`UpdateTimeScale`に演出を足した。演出の間は被弾しない。クリアで`ClearIceDustEffect`を出す |
| `GameCamera` | 注視点を移して戻す仕組み(`StartFocus`、`StartFocusReturn`、`IsFocusActive`。止まらない時間、ease in out cubic)。強さと長さを指定する揺れ(`StartShake(amplitude, time)`。強い揺れを弱い揺れで打ち消さない)と、続く揺れ(`SetContinuousShake`)。今の揺れ(`StartShake()`)は今までと同じ値 |
| `EnemyManager` | (1)昇る見た目(`SetFinalBossRise`。本体と光の板の行列に、足元を中心にした拡縮と高さのずれを掛ける)。(2)凍った大ボスにとどめが入ったら、割らずに残し(`HoldFinalBoss`)、撃破の通知をこの1回だけ出す(`isFinalBoss`)。とどめの1発は今と同じ「割れた」結果(分裂弾が出る)。(3)残している間は`CollectActiveEnemies`から外すので、更新・グリッド・接触・壁から外れる(凍りの時間が進まず解けない)。`GetTargetPosition`と画面の外の分裂弾の的からも外す。殻は溶かさない。(4)`ShatterHeldFinalBoss`(大きな破片)。(5)`ShatterAllEnemies`(破片あり、通知なし、弾を消す)。(6)`FlashHeldFinalBoss`(中ボスの白く光る処理)。(7)`StopSpawning`。ほかに`IsFinalBossId`、`TryGetFinalBoss`、`DefeatFinalBossForDebug` |
| `EnemyIO.h` | `EnemyDefeatInfo`に`isFinalBoss` |
| `EnemyBulletPool`、`BossBulletPool` | 弾を全て消す`Clear` |
| `PadVibration` | 止まらない時間で数える強い振動`PlayImpact`(調整値`impactStrength`、`impactTime`) |
| `GameOverView` | クリアの光・板・きらめき(上の「C7bとの重なり」)。コンストラクタに板ときらめきの画像を足した |
| `.vcxproj`/`.filters` | 新しい5組のソースを登録 |

### 実装子が決めた所(設計の範囲の局所的な判断。変えたければ言ってください)
- 砕けた後、すぐ1倍に戻さず、破片がスローで飛ぶ間(`shatterSlowTime` 0.5秒)を挟んでから1倍に戻し、カメラを引き始める。0にすれば砕けた瞬間にスローが終わる。
- ひびの1回目は、カメラが寄り切った瞬間(`zoomTime`の後)。3回目から`crackInterval`の後に砕ける。
- レーザーは、とどめの瞬間に消える(残している大ボスは更新しないので、撃ち続けない)。弾は砕ける瞬間に消える。
- 撃破の演出の間も中ボスの目印を隠す(カメラが大ボスを見ているため)。
- 大ボスのとどめでも、今までどおりHIT表示とアイテムの抽選は出る(`SetDefeatCallback`の既存の処理は変えていない)。
- スローの間に飛んでいる自機の弾・分裂弾は、砕ける瞬間まで今までどおり雑魚に当たる(そのときの撃破は通知も出る)。雑魚の出現は砕ける瞬間に止める。
- ひびの白い明滅の長さ(`crackFlashTime`)は止まらない時間で決め、ゲームの時間(スローの倍率を掛ける)へ直して渡す。
- 燃え上がりと砕けたときの振動は`PadVibration`に足した`PlayImpact`(止まらない時間)。今の振動はゲームの時間で数えるため、世界が止まっている間は鳴り続けてしまう。登場の始まりでは振動を止める。
- 撃破の演出の途中で自機がやられたとき(とどめと同じフレームを含む)は、ゲームオーバーを優先し、`EndGame`で撃破の演出を打ち切る(`AbortBossVictory`。割れ目の板を消し、カメラを自機へ戻す。残した大ボスは凍った姿のまま止まって見える)。設計子boss-finaleのレビューで決めた扱い。
- F8は大ボスの演出の途中は何もしない(登場の途中に押しても、撃破の演出へは移らない)。大ボスが凍っていなければ凍らせてから、とどめと同じように残す。
- きらめきの帯は、2Dに切り抜きの機能がないため、帯が動くコマを板の形で切り抜いて1枚の絵に並べ、UVでコマを選ぶ(`Sprite::SetUvMatrix`)。
- 割れ目の板は1枚の画像を回ごとに大きくして広げる(画像は3回で同じ)。
- 光る氷の板は見出しと同じ`titleStartScale`と`fadeInTime`で現れる。文字の`FadeOutTexts`では薄めない(幕が隠す絵のため)。
- クリアの氷の粒は自機の位置の上(`centerOffset` (0, 3, 0))に出す。粒の範囲(34×6×34)はタイトルの定義のまま。
- 登場の昇る見た目は、昇る間に止まらない時間で進むが、世界が止まっているので大ボスの当たりは床の位置のまま。
- エフェクトの炎の柱はループのアセットにし、昇り終えた瞬間にプログラムが止める。

## 調整値(すべて仮)
- 「BossIntroSequence」: `Time`(`focusTime` 0.6、`riseTime` 1.2、`burstHoldTime` 0.3、`returnTime` 0.6)、`Camera`(`focusDistance` 18)、`Rise`(`riseDepth` 3.0、`riseOvershoot` 1.7)、`Shake`(`riseShakeAmplitude` 0.06、`burstShakeAmplitude` 0.6、`burstShakeTime` 0.5)。
- 「BossVictorySequence」: `Time`(`slowScale` 0.2、`zoomTime` 0.8、`crackInterval` 0.35、`shatterSlowTime` 0.5、`returnTime` 0.8、`clearDelay` 0.8)、`Camera`(`zoomDistance` 14)、`Crack`(`crackGrowth` 0.5、`crackFlashTime` 0.08、`crackShardRadius` 1.0、`crackShakeAmplitude` 0.12、`crackShakeTime` 0.2)、`Shatter`(`shatterRadiusScale` 2.0、`shatterShakeAmplitude` 0.7、`shatterShakeTime` 0.6)。
- 「BossCrackView」: `color`(0.65, 0.95, 1.0, 0.9)、`startSize` 0.7、`endSize` 1.5、`frontOffset` 1.05、`pulseBoost` 1.5、`pulseTime` 0.25。
- 「BossFinaleEffect」: `floorHeight` 0.06。「ClearIceDustEffect」: `centerOffset` (0, 3, 0)。
- 「GameOverView」の`Clear`: `clearDimAlpha` 0.25、`clearLightColor` (0.85, 0.97, 1.0, 0.16)、`clearLightTime` 0.8、`clearSlabSize` (620, 232)、`clearSlabColor` (0.6, 0.9, 1.0, 0.7)、`clearGlintColor` (1, 1, 1, 0.9)、`clearGlintDelay` 0.6、`clearGlintSweepTime` 0.6、`clearGlintInterval` 2.2。
- 「PadVibration」: `impactStrength` 1.0、`impactTime` 0.5。
- エフェクトの色・数・速さは`Resources/Json/GameData/`の各粒(エフェクトエディタで調整できる)。

## 確かめること(人間)
- 登場: カメラの寄りと戻りの速さ、昇る見え方(床の下から弾んで現れる)と炎の輪・柱・燃え上がり、揺れと振動の強さ。「FINAL PHASE」と足元の衝撃波が、カメラが戻って世界が動いた所で出る間。9体目の中ボスの撃破で「FINAL PHASE」が出ないこと(回復の粒は出る)。再開直後にすぐ撃たれないこと(全方位から始まり、2秒待つ)。止めている間に雑魚と弾が止まったまま残ること。
- 撃破: スローの長さ、カメラの寄り、割れ目の板の見え方(殻の手前に重なるか、殻に埋もれないか)と3回の強まり方、白い明滅、砕けの派手さ(大きな破片、白と水色の衝撃波、炎が吹き消える粒)。残った雑魚と弾が一斉に消えること。とどめの後に大ボスが解けず、2回撃破されないこと。演出の間に被弾しないこと。引いて戻ってからクリアの画面が開くこと。
- クリア画面: 淡い白水色の光、光る氷の板ときらめきの帯(板の上だけを走るか)、舞う氷の粒の見え方、「CLEAR」と選択肢の読みやすさ。
- F8: 大ボスがいるときに撃破の演出が流れること。大ボスがいないときはすぐクリアになること。
- ポーズ: 登場と撃破の演出の間にESC・STARTで開かないこと。演出の後は開けること。
- リトライ(やり直す)とタイトルへの遷移。デバッグのリセットで演出の途中から戻したときに、止まったままにならないこと。

## 未確認のこと
- ゲームの起動と動作(実装子はDebug x64のビルドまで)。見た目・タイミング・操作感はすべて未確認。
- 割れ目の板の向き(カメラのワールド行列の行を右・上・前として使った)と、`planeXZ.obj`のUVの向き(割れ目の画像は上下左右がほぼ対称なので、向きが違っても目立たない見込み)。
- 加算の板(割れ目)と氷の殻(レイトレーシングの氷のマテリアル)の重なりの見え方。
- エフェクトのアセットはJSONを直接作った(エフェクトエディタでは開いていない)。読み込みとエディタでの見え方。
- 大ボスの見た目の大きさ0付近(昇り始め)で、本体の行列をごく小さくしたときの描画(レイトレーシングのインスタンス)に問題がないか。
- 砕けた瞬間に雑魚が多いときの破片の数と負荷(`ShatterEffectManager`の空き)。
