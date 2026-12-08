#pragma once
#include <vector>
#include "IScene.h"

// エンジン機能をインクルード
#include "Application/Game/Camera/GameCamera.h"
#include "DebugParameter.h"
#include "Application/Game/Audio/GameAudio.h"

#include "Application/Scene/Transition/Fade.h"
#include "Application/Game/Player/PlayerStats.h"
#include "Application/Game/Player/Player.h"
#include "Application/Game/Field/Field.h"
#include "Application/Game/Field/FieldScenery.h"
#include "Application/Game/Field/FieldAssetNames.h"
#include "Application/Game/Enemy/EnemyManager.h"
#include "Application/Game/Effect/ShatterEffectManager.h"
#include "Application/Game/Effect/SplitFlashEffect.h"
#include "Application/Game/Effect/PlayerHealEffect.h"
#include "Application/Game/Effect/PhaseShockwaveEffect.h"
#include "Application/Game/Effect/BossFinaleEffect.h"
#include "Application/Game/Effect/ClearIceDustEffect.h"
#include "Application/Game/Enemy/BossCrackView.h"
#include "Application/Game/Item/ItemManager.h"
#include "Application/Game/Player/PlayerShotManager.h"
#include "Application/Game/Player/PadVibration.h"
#include "Application/Game/Phase/PhaseDirector.h"
#include "Application/Game/UI/GameHud.h"
#include "Application/Game/UI/GameOverView.h"
#include "Application/Game/UI/PauseView.h"
#include "Application/Game/UI/ComboPopupView.h"
#include "Application/Game/UI/ControlGuideView.h"
#include "Application/Game/UI/InputDeviceTracker.h"
#include "Application/Game/UI/BossMarkerView.h"
#include "Application/Game/UI/PhaseBannerView.h"
#include "Application/Game/UI/SceneCurtainView.h"
#include "Application/Scene/DefeatSequence.h"
#include "Application/Scene/BossIntroSequence.h"
#include "Application/Scene/BossVictorySequence.h"

class GameScene : public GameEngine::IScene {
public:
	GameScene();
	~GameScene();

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="input"></param>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override {}

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	/// <returns></returns>
	std::string NextSceneName() override { return nextSceneName_; }

	/// <summary>
	/// 遷移する演出
	/// </summary>
	/// <returns></returns>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private: // シーン機能

	// ゲーム専用カメラ（調整値と補間はGameCameraが持つ）
	std::unique_ptr<GameCamera> gameCamera_;

	// 最後に触った入力の判定（操作方法のパネルの切り替えに使う。最後の入力はシーンをまたいで残る）
	std::unique_ptr<InputDeviceTracker> inputDeviceTracker_;

	// ゲームの音（S1）。部品は音を知らず、通知を受けたシーンが鳴らす
	std::unique_ptr<GameAudio> audio_;

private: // アセット

	// 管理クラスが所有するモデルへの非所有ポインタ。LoadAssetsで取得する
	GameEngine::Model* fieldDiscModel_ = nullptr; // フィールドの床（円盤）
	std::array<GameEngine::Model*, Field::kRockKinds> rockModels_ = {}; // 境目の氷の塊（iceRockA〜C）
	GameEngine::Model* icicleShotModel_ = nullptr; // 自機の弾のつらら
	GameEngine::Model* planeXZModel_ = nullptr;  // フィールドの外の見た目と自機の弾の光に使うXZ平面の板
	GameEngine::Model* shellShardModel_ = nullptr;  // 氷の殻の破片（球の殻を12個に割ったモデル）
	std::array<GameEngine::Model*, FieldScenery::kCrystalKinds> crystalModels_ = {}; // 氷の結晶（iceCrystalA〜D）

	// 雪の画像のハンドル（外の雪原。床はひび割れの氷の画像）
	uint32_t snowAlbedoTextureHandle_ = 0;
	uint32_t snowNormalTextureHandle_ = 0;

	// ひび割れの氷の画像のハンドル（床）
	uint32_t iceCrackAlbedoTextureHandle_ = 0;
	uint32_t iceCrackNormalTextureHandle_ = 0;

	// 背景のテクスチャハンドル
	uint32_t skyboxTextureHandle_ = 0;

	// UIの矩形と自機の弾に使う白いテクスチャのハンドル
	uint32_t whiteTextureHandle_ = 0;
	uint32_t comboBurstTextureHandle_ = 0; // HIT表示の氷の破裂の画像
	uint32_t enemyBulletTextureHandle_ = 0; // 敵の弾の丸い絵
	uint32_t bossBeamFlowTextureHandle_ = 0; // 中ボスのビームの外側に流す模様（Resources/Textures/Boss）
	ControlGuideTextures controlGuideTextures_; // 操作方法のパネルの画像（Resources/Textures/UI/ControlGuide）
	uint32_t bossMarkerFaceTextureHandle_ = 0; // 中ボスの目印の面の画像（Resources/Textures/UI/BossMarker）
	uint32_t bossMarkerRimTextureHandle_ = 0;  // 中ボスの目印の縁の画像（Resources/Textures/UI/BossMarker）
	std::vector<uint32_t> phaseShardTextureHandles_; // フェーズの表示が割れるときの氷のかけらの画像（Resources/Textures/UI/PhaseBanner）
	SceneCurtainTextures curtainTextures_; // 氷の幕の画像（Resources/Textures/UI/Curtain）
	uint32_t bossCrackTextureHandle_ = 0;      // 大ボスの撃破の光る割れ目の画像（Resources/Textures/Boss）
	uint32_t clearSlabFaceTextureHandle_ = 0;  // クリアの光る氷の板の面の画像（Resources/Textures/UI/Clear）
	uint32_t clearSlabGlintTextureHandle_ = 0; // クリアの板の上を走るきらめきの帯の画像（Resources/Textures/UI/Clear）

	// HPアイコン（3D）のモデル。枠・核・欠片
	HpHudModels hpHudModels_;
	PlayerViewAssets playerViewAssets_; // 自機の核と枠のモデル（playerCore.gltf、hpFrame.gltf）と、照準マークの板と画像

private: // ゲームの状態

	// プレイヤーの固定の値（Playerが参照する）。移動速度は調整値として保存する
	PlayerStats playerStats_;

	// GameObjectManagerが所有するオブジェクトへの非所有ポインタ。シーン終了まで有効
	Player* player_ = nullptr;
	Field* field_ = nullptr;
	EnemyManager* enemyManager_ = nullptr;
	PlayerShotManager* playerShotManager_ = nullptr;
	ItemManager* itemManager_ = nullptr;
	PhaseDirector* phaseDirector_ = nullptr;
	GameHud* gameHud_ = nullptr;
	ComboPopupView* comboPopupView_ = nullptr;
	ControlGuideView* controlGuideView_ = nullptr;
	GameOverView* gameOverView_ = nullptr;
	PauseView* pauseView_ = nullptr;               // ポーズ画面
	BossMarkerView* bossMarkerView_ = nullptr;     // 中ボスの目印と画面の端の矢印
	PhaseBannerView* phaseBannerView_ = nullptr;   // 「PHASE n / 10」の表示
	PlayerHealEffect* playerHealEffect_ = nullptr; // 自機の周りの回復のエフェクト
	PhaseShockwaveEffect* phaseShockwaveEffect_ = nullptr; // フェーズの表示と同時に出す、自機の足元の衝撃波
	SceneCurtainView* curtain_ = nullptr; // 氷の幕（一番手前の絵。最後に作る）
	BossFinaleEffect* bossFinaleEffect_ = nullptr;     // 大ボスの登場（炎の輪・柱・衝撃波）と撃破（衝撃波・炎が吹き消える粒）のエフェクト
	ClearIceDustEffect* clearIceDustEffect_ = nullptr; // クリアの画面でフィールドに舞う氷の粒
	BossCrackView* bossCrackView_ = nullptr;           // 大ボスの撃破の光る割れ目の板

	// 開始のワンクッション（カメラが降りて核が現れる）か、大ボス戦から始め直した直後（大ボスが出るまで）の途中か。Initializeで立てる
	bool isIntroActive_ = false;

	// 大ボス戦から始め直したシーンか（C10）。Initializeで、BossRetryRecordの頼みを読んで決める
	bool isBossRetry_ = false;

	// ゲームが終わって（ゲームオーバーかクリア）、終わりの表示中か。Initializeで戻す
	bool isGameEnded_ = false;

	// 終わりの表示で行き先が決まり、幕が閉じ切るのを待っているか。Initializeで戻す
	bool isLeaving_ = false;

	// ポーズ中か（ポーズ画面から出ていく間も立てたまま）。Initializeで戻す
	bool isPaused_ = false;

	// ヒットストップの残り時間（秒。止まらない時間で減る）。0より大きい間はゲームの世界を止める。Initializeで戻す
	float hitStopTimer_ = 0.0f;

	// シーンを終えたあとに進む先のシーン名。終わりの表示で選ばれた行き先で決まる
	std::string nextSceneName_ = kGameSceneName;

	// ゲームオーバーの演出の時間の流れ（スロー → 凍り付き → 終わり）。シーンが所有し、Initializeのたびに作り直す
	std::unique_ptr<DefeatSequence> defeatSequence_;

	// 大ボスの登場と撃破の演出の時間の流れ（C9）。シーンが所有し、Initializeのたびに作り直す
	std::unique_ptr<BossIntroSequence> bossIntroSequence_;
	std::unique_ptr<BossVictorySequence> bossVictorySequence_;

	// 大ボスの演出で使う、大ボスの足元の位置と体の中心の高さと氷の殻の半径（演出を始めたときに取る。大ボスは演出の間動かない）
	Vector3 finaleBossPosition_ = { 0.0f, 0.0f, 0.0f };
	float finaleBossCenterHeight_ = 0.0f;
	float finaleBossShellRadius_ = 0.0f;

	// コントローラーの振動。シーンが所有し、Initializeのたびに作り直す（破棄時に振動を止める）
	std::unique_ptr<PadVibration> padVibration_;
	ShatterEffectManager* shatterEffect_ = nullptr;
	SplitFlashEffect* splitFlashEffect_ = nullptr; // 分裂の閃光（GameObjectManagerが所有する）

private: // 定数

	// 破片モデルの名前（拡張子つき。モデルはファイル名で取得する）
	inline static const char* kShellShardModelName = "IceShellShard12.gltf";
	// 自機の弾のつららのモデルの名前（Resources/Models/IcicleShot）
	inline static const char* kIcicleShotModelName = "icicleShot.gltf";
	// フィールドの素材の名前は、タイトルと共有するためFieldAssetNames.hに置く
	// 自機の丸影の、暗い円と水色の輪の画像の名前（Resources/Textures/Player。白一色で形はアルファ）
	inline static const char* kPlayerShadowDiscName = "PlayerShadowDisc.png";
	inline static const char* kPlayerShadowRingName = "PlayerShadowRing.png";
	// 中ボスの目印の、面と縁の画像の名前（Resources/Textures/UI/BossMarker。白一色で形はアルファ）
	inline static const char* kBossMarkerFaceName = "BossMarkerFace.png";
	inline static const char* kBossMarkerRimName = "BossMarkerRim.png";
	// フェーズの表示が割れるときの、氷のかけらの画像の名前（Resources/Textures/UI/PhaseBanner。白一色で形はアルファ）
	inline static constexpr std::array<const char*, 4> kPhaseShardNames = { "PhaseShard01.png", "PhaseShard02.png", "PhaseShard03.png", "PhaseShard04.png" };
	// 大ボスの撃破の光る割れ目の画像の名前（Resources/Textures/Boss。白一色で形はアルファ）
	inline static const char* kBossCrackName = "BossFinaleCrack.png";
	// クリアの光る氷の板と、きらめきの帯の画像の名前（Resources/Textures/UI/Clear。白一色で形はアルファ）
	inline static const char* kClearSlabFaceName = "ClearSlabFace.png";
	inline static const char* kClearSlabGlintName = "ClearSlabGlint.png";

	// 中ボス（大ボスを除く）を倒したときに戻すHP（仕様で1に決めた値）
	static constexpr int32_t kBossHealAmount = 1;

	// 遷移先のシーン名（SetUpScenes.hの登録名）
	inline static const char* kGameSceneName = "Game";
	inline static const char* kTitleSceneName = "Title";

private: // 調整値

	// ライト
	float lightIntensity_ = 0.9f;
	Vector3 lightDirection_ = { -0.3f, -1.0f, 0.4f };
	Vector4 lightColor_ = { 0.8f, 0.95f, 1.0f, 1.0f }; // 少し緑がかった月光

	// 被弾の反応
	float hitStopTime_ = 0.08f;       // 被弾の瞬間に世界を止める時間（秒。止まらない時間で数える）（仮）
	float damageShardRadius_ = 0.5f;  // 被弾で飛ばす氷の欠片が収まる球の半径（ワールド単位）（仮）

	// 中ボスの撃破
	float bannerDelay_ = 0.3f;        // 中ボスを倒してから「PHASE n / 10」を出すまでの時間（秒。割れる閃光を先に見せる）（仮）

	// ゲームオーバーの演出
	float defeatShardRadius_ = 1.5f;   // 核が砕けるときに飛ばす氷の欠片が収まる球の半径（ワールド単位）（仮）
	float defeatFrostProgress_ = 0.35f; // 凍り付きの間に画面の端から霜が張る量（幕の閉じ具合。0〜1）（仮）

	// 調整値の機能
	std::unique_ptr<GameEngine::DebugParameter> debugParam_;

private:

	/// <summary>
	/// 入力のコマンドを設定する
	/// </summary>
	void InputRegisterCommand();

	/// <summary>
	/// モデルやテクスチャを取得する。最後に取得できたかをnullptrで確認する。
	/// </summary>
	void LoadAssets();

	/// <summary>
	/// 操作方法のパネルの画像を取得する。画像は取得できないと0が返るため、0でないことを確認する。
	/// </summary>
	void LoadControlGuideTextures();

	/// <summary>
	/// 調整値をDebugParameterへ登録する。サブグループ名はこの関数内の定数で管理する。
	/// </summary>
	void RegisterDebugParameters();

	/// <summary>
	/// 背景・カメラ・ライトを設定する。調整値の登録後に呼ぶ。
	/// </summary>
	void SetUpEnvironment();

	/// <summary>
	/// ゲームオブジェクトを生成する。更新・描画・削除はGameObjectManagerへ任せる。
	/// </summary>
	/// <param name="icicleShotModel">自機の弾に使うつららのモデル</param>
	void CreateGameObjects(GameEngine::Model* icicleShotModel);

	/// <summary>
	/// 開始のワンクッションを始める。閉じた幕を開き、入力を切り、核を現し、カメラを降ろし、中ボスの待ち時間を止める。
	/// 雑魚の出現ルールと「PHASE 1 / 10」はワンクッションの終わり（FinishIntro）で渡す。
	/// </summary>
	void StartIntro();

	/// <summary>
	/// 大ボス戦から始め直す（C10）。開始のワンクッションの代わりに呼ぶ。閉じた幕を開き、入力を切り、
	/// 自機のアイテムの数を大ボス戦に着いた時の数へ戻し（HPは新しい自機なので満タン）、最後のフェーズから始める。
	/// 大ボスは幕が開き切ってから出し（UpdateIntro）、そのまま登場の演出になる。
	/// </summary>
	void StartBossRetry();

	/// <summary>
	/// 開始のワンクッションの間、カメラが降り切るのを待ち、降り切ったらFinishIntroを呼ぶ。
	/// 大ボス戦から始め直したときは、幕が開き切ったら大ボスの待ちを再開する（次の更新で大ボスが出る）。
	/// 操作方法のパネルは、幕が開き切ってから出す。
	/// </summary>
	void UpdateIntro();

	/// <summary>
	/// 開始のワンクッションを終える。最初の出現ルールを渡し、中ボスの待ち時間を数え始め、
	/// 「PHASE 1 / 10」（と足元の衝撃波）を出し、入力を有効にする。
	/// </summary>
	void FinishIntro();

	/// <summary>
	/// 大ボスの登場の演出を始める（C9）。大ボスが出た瞬間に呼ぶ。世界を止め（UpdateTimeScale）、入力と振動を止め、中ボスの目印を隠し、
	/// 大ボスを床の下に隠して、カメラを大ボスへ寄せ始める。
	/// </summary>
	void StartBossIntro();

	/// <summary>
	/// 大ボスの登場の演出を止まらない時間で進め、昇る見た目を大ボスへ渡す。状態が変わったら、炎の輪と柱、燃え上がり、カメラの戻りを出す。
	/// 終わったらFinishBossIntroを呼ぶ。
	/// </summary>
	void UpdateBossIntro();

	/// <summary>
	/// 大ボスの登場の演出を終える。昇る見た目を戻し、入力と中ボスの目印を戻し、最後のフェーズの出現ルールを渡し、
	/// 「FINAL PHASE」（と足元の衝撃波）を出す。世界はUpdateTimeScaleで動き出す。
	/// </summary>
	void FinishBossIntro();

	/// <summary>
	/// 大ボスの撃破の演出を始める（C9）。凍った大ボスにとどめが入ったとき（デバッグのクリアも）に呼ぶ。
	/// 世界をスローにし（UpdateTimeScale）、入力を切り、中ボスの目印を隠し、カメラを大ボスへ寄せ始める。ゲームが終わった後と、2回目は何もしない。
	/// </summary>
	void StartBossVictory();

	/// <summary>
	/// 大ボスの撃破の演出を止まらない時間で進める。ひびが広がったら割れ目と光、砕けたら大ボスと残った雑魚と弾を砕き、
	/// 引いて戻るところでカメラを戻し、終わったらクリアにする（EndGame）。
	/// </summary>
	void UpdateBossVictory();

	/// <summary>
	/// 撃破の演出の途中なら打ち切る（ゲームが終わったとき。ゲームオーバーを優先する）。割れ目の板を消し、カメラを自機へ戻す。
	/// </summary>
	void AbortBossVictory();

	/// <summary>
	/// 撃破の演出のひびを1回出す。光る割れ目の板を広げ、大ボスを白く光らせ、閃光と小さな破片と小さな揺れを出す。回を追うごとに強くする。
	/// </summary>
	/// <param name="crackCount">何回目のひびか（1から）</param>
	void PlayBossCrack(int32_t crackCount);

	/// <summary>
	/// 撃破の演出で大ボスが砕ける。大きな破片、白と水色の衝撃波、炎が吹き消える粒、強い揺れ、振動を出し、
	/// 同時に残った雑魚を割り（通知なし）、弾を消し、雑魚の出現を止める。
	/// </summary>
	void PlayBossShatter();

	/// <summary>
	/// 大ボスの登場か撃破の演出の途中かを返す。ポーズを開けない・自機が被弾しない判定に使う。
	/// </summary>
	bool IsBossFinaleActive() const;

	/// <summary>
	/// 終わりの表示かポーズ画面で選ばれた行き先へ向けて、幕を閉じ始める。文字を出す部品を隠すか薄める
	/// （幕は文字を隠せないため）。シーンは幕が閉じ切ってから終える（UpdateLeaving）。
	/// 「ボス戦から」は次のGameSceneへの頼みを残し、それ以外の行き先では大ボス戦の記録を消す（C10）。
	/// </summary>
	/// <param name="choice">選ばれた行き先</param>
	void StartLeaving(GameEndChoice choice);

	/// <summary>
	/// 行き先が決まった後、幕が閉じ切ったらシーンを終える（フェードを挟んで次のシーンが作られる）。
	/// 終わりの表示からでもポーズ画面からでも同じように見る。
	/// </summary>
	void UpdateLeaving();

	/// <summary>
	/// ポーズ画面を開けるかを返す。自機を操作できる間だけ開ける。
	/// 開始のワンクッション、大ボスの登場・撃破の演出の間、ゲームが終わった後、幕が閉じる間は開けない。開けない条件はこの関数だけに置く。
	/// </summary>
	bool CanOpenPause() const;

	/// <summary>
	/// ポーズの入力（Pause）とポーズ画面の選択を見て、開く・閉じる・出ていくを決める。CheckGameEndの後に呼ぶ。
	/// </summary>
	void UpdatePause();

	/// <summary>
	/// ポーズ画面を開く。ゲームの時間を止め（UpdateTimeScale）、入力と振動を止め、文字を出す部品を隠す（暗い板の上に文字が残るため）。
	/// </summary>
	void OpenPause();

	/// <summary>
	/// ポーズ画面を閉じ、すぐにゲームを再開する。入力を戻し、隠した文字を出す部品を戻す。
	/// </summary>
	void ClosePause();

	/// <summary>
	/// 部品の通知（撃った、アイテムを取った、カーソルが動いた）で効果音を鳴らすように設定する。ゲームオブジェクトの生成後に呼ぶ。
	/// </summary>
	void SetUpSoundCallbacks();

	/// <summary>
	/// 敵が割れた音を鳴らす。中ボスは専用の音、凍った大ボスのとどめは無音（割れずに残るため）。
	/// </summary>
	/// <param name="info">撃破の通知</param>
	void PlayDefeatSound(const EnemyDefeatInfo& info);

	/// <summary>
	/// プレイヤーの情報を敵へ渡して更新し、結果（被弾と押し戻し）をプレイヤーへ反映し、予告とレーザーの音を鳴らす。
	/// 構造体はこの関数のローカル変数で、プレイヤーの更新後に呼ぶ。
	/// </summary>
	void StepEnemies();

	/// <summary>
	/// 実際にHPが減った瞬間の反応を出す。HPの核が砕ける表示、振動、氷の欠片、画面の揺れ、ヒットストップ。
	/// </summary>
	void PlayDamageReaction();

	/// <summary>
	/// 中ボス（大ボスを除く）を倒してフェーズが進んだときの報酬と演出を出す。PhaseDirector::OnBossDefeatedの後に呼ぶ。
	/// HPを1戻し（最大なら何もしない）、戻ったら自機の周りに回復のエフェクトを出す。少し遅らせて「PHASE n / 10」を出す。
	/// 大ボスを倒してクリアになったときは何もしない。最後のフェーズ（大ボス）へ入るときは回復だけで、「FINAL PHASE」は大ボスの登場の演出の後に出す（C9）。
	/// </summary>
	void PlayBossDefeatReward();

	/// <summary>
	/// 中ボスの有無と位置を目印へ、自機の位置を回復のエフェクトへ渡す。毎フレーム、カメラの更新の後に呼ぶ。
	/// </summary>
	void UpdateBossGuide();

	/// <summary>
	/// 自機の弾を進めて敵へ当てる。敵の更新後に呼ぶ。
	/// </summary>
	void StepPlayerShots();

	/// <summary>
	/// 現在のフェーズの出現ルールをEnemyManagerへ渡す。
	/// </summary>
	void ApplySpawnRule();

	/// <summary>
	/// ゲームの世界を止めているかを返す。ゲームが終わって終わりの表示中。
	/// </summary>
	bool IsGameStopped() const;

	/// <summary>
	/// ヒットストップ中かを返す。ゲームオーバーの止め方（IsGameStopped）とは別に扱い、振動は止めない。
	/// </summary>
	bool IsHitStopping() const;

	/// <summary>
	/// ヒットストップの残り時間を、止まらない時間で減らす。Updateの最初に呼ぶ。
	/// </summary>
	void UpdateHitStop();

	/// <summary>
	/// ゲームのタイムスケールを決める。FpsCounter::SetTimeScaleを呼ぶのはこの関数だけにする。
	/// ポーズ中は0。ヒットストップ中（IsHitStopping）は0。ゲームが終わった後は、ゲームオーバーの演出の速さ（スローの間だけ0より大きい。クリアは0）。
	/// 大ボスの演出の間は、その速さ（登場は0、撃破はスローの間slowScale、その後1）。それ以外は1。
	/// </summary>
	void UpdateTimeScale();

	/// <summary>
	/// ゲームの終わりを判定する。ルールで変わる終わりの条件はこの関数だけに置く。
	/// HPが0ならゲームオーバー。大ボスを倒したら、撃破の演出の終わり（UpdateBossVictory）でクリアになる（演出が始められなかったときだけ、ここですぐクリア）。
	/// USE_IMGUIの構成ではデバッグキー（F8）でもクリアになる。大ボスが出ていれば、とどめを入れたのと同じ撃破の演出を流してからクリアになる。
	/// </summary>
	void CheckGameEnd();

	/// <summary>
	/// ゲームを終える。終わりの状態を立て、入力と振動を止め、操作方法のパネルと中ボスの目印とフェーズの表示を隠す。
	/// クリアはすぐに終わりの表示を開き、ゲームオーバーは演出（StartDefeat）を始める。
	/// </summary>
	/// <param name="endType">ゲームの終わり方</param>
	void EndGame(GameEndType endType);

	/// <summary>
	/// ゲームオーバーの演出を始める（スローの入り）。核を砕いて氷の欠片を飛ばし、カメラを寄せ始める。
	/// </summary>
	void StartDefeat();

	/// <summary>
	/// ゲームオーバーの演出を止まらない時間で進める。凍り付きに入ったら霜を張り始め、終わったら終わりの表示を開く。
	/// </summary>
	void UpdateDefeat();

	/// <summary>
	/// 終わりの表示で行き先が選ばれたら、遷移先を決めて幕を閉じ始める（ボス戦からとやり直すはGame、タイトルへはTitle）。
	/// 幕が閉じ切ってからの終了はUpdateLeavingが見る。
	/// </summary>
	void UpdateGameEnd();

	/// <summary>
	/// 表示用の値をまとめてGameHudへ渡す。GameScene::Updateの最後に呼ぶ。
	/// </summary>
	void UpdateHud();

	/// <summary>
	/// ライトの調整値を反映する。
	/// </summary>
	void UpdateLight();
};
