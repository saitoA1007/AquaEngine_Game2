#pragma once
#include <vector>
#include "IScene.h"

// エンジン機能をインクルード
#include "Application/Game/Camera/GameCamera.h"
#include "DebugParameter.h"

#include "Application/Scene/Transition/Fade.h"
#include "Application/Game/Player/PlayerStats.h"
#include "Application/Game/Player/Player.h"
#include "Application/Game/Field/Field.h"
#include "Application/Game/Field/FieldScenery.h"
#include "Application/Game/Enemy/EnemyManager.h"
#include "Application/Game/Effect/ShatterEffectManager.h"
#include "Application/Game/Effect/SplitFlashEffect.h"
#include "Application/Game/Effect/PlayerHealEffect.h"
#include "Application/Game/Effect/PhaseShockwaveEffect.h"
#include "Application/Game/Item/ItemManager.h"
#include "Application/Game/Player/PlayerShotManager.h"
#include "Application/Game/Player/PadVibration.h"
#include "Application/Game/Phase/PhaseDirector.h"
#include "Application/Game/UI/GameHud.h"
#include "Application/Game/UI/GameOverView.h"
#include "Application/Game/UI/ComboPopupView.h"
#include "Application/Game/UI/ControlGuideView.h"
#include "Application/Game/UI/InputDeviceTracker.h"
#include "Application/Game/UI/BossMarkerView.h"
#include "Application/Game/UI/PhaseBannerView.h"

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
	BossMarkerView* bossMarkerView_ = nullptr;     // 中ボスの目印と画面の端の矢印
	PhaseBannerView* phaseBannerView_ = nullptr;   // 「PHASE n / 10」の表示
	PlayerHealEffect* playerHealEffect_ = nullptr; // 自機の周りの回復のエフェクト
	PhaseShockwaveEffect* phaseShockwaveEffect_ = nullptr; // フェーズの表示と同時に出す、自機の足元の衝撃波

	// ゲームが終わって（ゲームオーバーかクリア）、終わりの表示中か。Initializeで戻す
	bool isGameEnded_ = false;

	// ヒットストップの残り時間（秒。止まらない時間で減る）。0より大きい間はゲームの世界を止める。Initializeで戻す
	float hitStopTimer_ = 0.0f;

	// シーンを終えたあとに進む先のシーン名。終わりの表示で選ばれた行き先で決まる
	std::string nextSceneName_ = kGameSceneName;

	// コントローラーの振動。シーンが所有し、Initializeのたびに作り直す（破棄時に振動を止める）
	std::unique_ptr<PadVibration> padVibration_;
	ShatterEffectManager* shatterEffect_ = nullptr;
	SplitFlashEffect* splitFlashEffect_ = nullptr; // 分裂の閃光（GameObjectManagerが所有する）

private: // 定数

	// 破片モデルの名前（拡張子つき。モデルはファイル名で取得する）
	inline static const char* kShellShardModelName = "IceShellShard12.gltf";
	// 自機の弾のつららのモデルの名前（Resources/Models/IcicleShot）
	inline static const char* kIcicleShotModelName = "icicleShot.gltf";
	// フィールドの床の円盤（半径1。Fieldが半径を掛ける）と、雪とひび割れの氷の画像の名前（拡張子つき）
	inline static const char* kFieldDiscModelName = "fieldDisc.gltf";
	inline static const char* kSnowAlbedoName = "fieldSnowAlbedo.png";
	inline static const char* kSnowNormalName = "fieldSnowNormal.png";
	inline static const char* kIceCrackAlbedoName = "fieldIceAlbedo.png";
	inline static const char* kIceCrackNormalName = "fieldIceNormal.png";
	// 境目の氷の塊のモデル名（Resources/Models/FieldCrystal）
	inline static constexpr std::array<const char*, Field::kRockKinds> kRockModelNames = { "iceRockA.gltf", "iceRockB.gltf", "iceRockC.gltf" };
	// 氷の結晶のモデル名（Resources/Models/FieldCrystal）
	inline static constexpr std::array<const char*, FieldScenery::kCrystalKinds> kCrystalModelNames = { "iceCrystalA.gltf", "iceCrystalB.gltf", "iceCrystalC.gltf", "iceCrystalD.gltf" };
	// 自機の丸影の、暗い円と水色の輪の画像の名前（Resources/Textures/Player。白一色で形はアルファ）
	inline static const char* kPlayerShadowDiscName = "PlayerShadowDisc.png";
	inline static const char* kPlayerShadowRingName = "PlayerShadowRing.png";
	// 中ボスの目印の、面と縁の画像の名前（Resources/Textures/UI/BossMarker。白一色で形はアルファ）
	inline static const char* kBossMarkerFaceName = "BossMarkerFace.png";
	inline static const char* kBossMarkerRimName = "BossMarkerRim.png";
	// フェーズの表示が割れるときの、氷のかけらの画像の名前（Resources/Textures/UI/PhaseBanner。白一色で形はアルファ）
	inline static constexpr std::array<const char*, 4> kPhaseShardNames = { "PhaseShard01.png", "PhaseShard02.png", "PhaseShard03.png", "PhaseShard04.png" };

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
	/// プレイヤーの情報を敵へ渡して更新し、結果（被弾と押し戻し）をプレイヤーへ反映する。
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
	/// 大ボスを倒してクリアになったときは何もしない。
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
	/// 止めているとき（IsGameStopped）とヒットストップ中（IsHitStopping）は0、それ以外は1。
	/// </summary>
	void UpdateTimeScale();

	/// <summary>
	/// ゲームの終わりを判定する。ルールで変わる終わりの条件はこの関数だけに置く。
	/// HPが0ならゲームオーバー。ボスのフェーズに入ったらクリア（ボスができるまでの仮）。
	/// USE_IMGUIの構成ではデバッグキー（F8）でもクリアになる。
	/// </summary>
	void CheckGameEnd();

	/// <summary>
	/// ゲームを終える。終わりの状態を立て、入力と振動を止め、操作方法のパネルと中ボスの目印とフェーズの表示を隠して、終わりの表示を開く。
	/// </summary>
	/// <param name="endType">ゲームの終わり方</param>
	void EndGame(GameEndType endType);

	/// <summary>
	/// 終わりの表示で行き先が選ばれたら、遷移先を決めてシーンを終了する（やり直すはGame、タイトルへはTitle）。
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
