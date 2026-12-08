#pragma once
#include <array>
#include "IScene.h"

// エンジン機能をインクルード
#include "DebugParameter.h"

#include "Application/Scene/Transition/Fade.h"
#include "Application/Game/Audio/GameAudio.h"
#include "Application/Game/Camera/TitleCamera.h"
#include "Application/Game/Field/Field.h"
#include "Application/Game/Field/FieldScenery.h"
#include "Application/Game/Field/FieldAssetNames.h"
#include "Application/Game/Player/PlayerView.h"
#include "Application/Game/Effect/TitleAmbientEffect.h"
#include "Application/Game/UI/TitleView.h"
#include "Application/Game/UI/TitleCoreView.h"
#include "Application/Game/UI/InputDeviceTracker.h"
#include "Application/Game/UI/SceneCurtainView.h"

/// <summary>
/// タイトルのシーン（C7）。ゲームと同じフィールドを背景に、カメラがゆっくり回り、中央に自機の核と枠が浮かぶ。
/// 決定（Spaceとパッドの A）で核が弾み、少し待ってから氷の幕を閉じ、閉じ切ったらGameシーンへ進む。
/// </summary>
class TitleScene : public GameEngine::IScene {
public:
	TitleScene();
	~TitleScene() = default;

	/// <summary>
	/// 初期化。デバッグのリセットでも呼ばれるため、前回のオブジェクトを先に削除する。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 更新処理。最後に触った入力を判定し、決定の入力があれば決定の反応の後に幕を閉じ、閉じ切ったらシーンを終了する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override {}

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override {}

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	/// <returns></returns>
	std::string NextSceneName() override { return "Game"; }

	/// <summary>
	/// 遷移する演出
	/// </summary>
	/// <returns></returns>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private: // シーン機能

	// タイトルのカメラ（フィールドの中心のまわりを回る）
	std::unique_ptr<TitleCamera> titleCamera_;

	// 最後に触った入力の判定（スタートの案内の切り替えに使う。最後の入力はシーンをまたいで残る）
	std::unique_ptr<InputDeviceTracker> inputDeviceTracker_;

	// タイトルの音（曲と決定の音。S1）
	std::unique_ptr<GameAudio> audio_;

private: // アセット

	// 管理クラスが所有するモデルへの非所有ポインタ。LoadAssetsで取得する
	GameEngine::Model* fieldDiscModel_ = nullptr; // フィールドの床（円盤）
	std::array<GameEngine::Model*, Field::kRockKinds> rockModels_ = {}; // 境目の氷の塊
	std::array<GameEngine::Model*, FieldScenery::kCrystalKinds> crystalModels_ = {}; // 氷の結晶
	GameEngine::Model* planeXZModel_ = nullptr; // 外の雪原に使うXZ平面の板

	// 画像のハンドル
	uint32_t iceCrackAlbedoTextureHandle_ = 0; // 床のひび割れの氷
	uint32_t iceCrackNormalTextureHandle_ = 0;
	uint32_t snowAlbedoTextureHandle_ = 0;     // 外の雪原
	uint32_t snowNormalTextureHandle_ = 0;
	uint32_t skyboxTextureHandle_ = 0;         // 背景の空
	uint32_t whiteTextureHandle_ = 0;          // 2Dの描画順の目印に使う白い画像
	uint32_t comboBurstTextureHandle_ = 0;     // 作品名の後ろの氷の破裂（ComboBurst.png）

	// 自機の核と枠のモデル（タイトルの中央に浮かべる。照準と丸影は使わない）
	PlayerViewAssets coreAssets_;

	// 氷の幕の画像（Resources/Textures/UI/Curtain）
	SceneCurtainTextures curtainTextures_;

private: // ゲームの状態

	// GameObjectManagerが所有するオブジェクトへの非所有ポインタ。シーン終了まで有効
	TitleView* titleView_ = nullptr;
	TitleCoreView* coreView_ = nullptr;   // 中央に浮かぶ核と枠
	SceneCurtainView* curtain_ = nullptr; // 氷の幕（一番手前の絵。最後に作る）

	// 決定を受け付けたか。決定の後は決定の入力をもう受けない。Initializeで戻す
	bool isDecided_ = false;

	// 決定の後、幕を閉じ始めたか。Initializeで戻す
	bool isClosing_ = false;

	// 決定してからの時間（秒。止まらない時間）。Initializeで戻す
	float decideTimer_ = 0.0f;

private: // 定数

	// 自機の核のモデルと、枠に使うHPアイコンの枠のモデルの名前
	inline static const char* kCoreModelName = "playerCore.gltf";
	inline static const char* kFrameModelName = "hpFrame.gltf";

private: // 調整値

	// ライト（ゲームと同じ月光）
	float lightIntensity_ = 0.9f;
	Vector3 lightDirection_ = { -0.3f, -1.0f, 0.4f };
	Vector4 lightColor_ = { 0.8f, 0.95f, 1.0f, 1.0f };

	// 決定
	float decideDelay_ = 0.3f; // 決定の反応から幕を閉じ始めるまで（秒）（仮）

	// 調整値の機能
	std::unique_ptr<GameEngine::DebugParameter> debugParam_;

private:

	/// <summary>
	/// 入力のコマンドを設定する
	/// </summary>
	void InputRegisterCommand();

	/// <summary>
	/// モデルとテクスチャを取得する。最後に取得できたかを確認する。
	/// </summary>
	void LoadAssets();

	/// <summary>
	/// 調整値をDebugParameterへ登録する。
	/// </summary>
	void RegisterDebugParameters();

	/// <summary>
	/// 背景・カメラ・ライトを設定する。
	/// </summary>
	void SetUpEnvironment();

	/// <summary>
	/// ゲームオブジェクトを生成する。更新・描画・削除はGameObjectManagerへ任せる。
	/// </summary>
	void CreateGameObjects();

	/// <summary>
	/// 決定の入力を受け付け、決定の反応（核の弾みと案内の速い点滅）を出す。幕が開き切るまでは受け付けない。
	/// </summary>
	void UpdateDecide();

	/// <summary>
	/// 決定の後、decideDelayだけ待って幕を閉じ始め、閉じ切ったらシーンを終える。
	/// </summary>
	void UpdateLeaving();

	/// <summary>
	/// ライトの調整値を反映する。
	/// </summary>
	void UpdateLight();
};
