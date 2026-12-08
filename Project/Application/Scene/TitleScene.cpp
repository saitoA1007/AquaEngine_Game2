#include "pch.h"
#include "TitleScene.h"
#include "FPSCounter.h"
#include <cassert>
using namespace GameEngine;

#include "Application/Game/UI/SpriteOrderAnchor.h"

TitleScene::TitleScene() {
	// 入力コマンド設定
	InputRegisterCommand();

	// 最後に触った入力の判定（判定用のコマンドの登録後に作る）
	inputDeviceTracker_ = std::make_unique<InputDeviceTracker>(inputCommand_);

	// アセットを取得する
	LoadAssets();

	// 調整値を登録する
	RegisterDebugParameters();

	// 音（調整値は音のクラスが自分で登録する）
	audio_ = std::make_unique<GameAudio>();
}

void TitleScene::Initialize() {

	// エンジンのリセットは、オブジェクトを消さずにInitializeをもう一度呼ぶ。二重にならないよう、先に全て削除する
	gameObjectManager_->ClearAll();

	// 決定の状態を戻す
	isDecided_ = false;
	isClosing_ = false;
	decideTimer_ = 0.0f;

	// 背景・カメラ・ライトを設定する
	SetUpEnvironment();

	// ゲームオブジェクトを生成する
	CreateGameObjects();

	// タイトルの曲を頭から流す（起動時と、ゲームから戻って幕が開き始めるとき）
	audio_->StartBgm(BgmTrack::kTitle);
}

void TitleScene::Update() {
	debugParam_->ApplyIfDirty();

	// ライトの調整値を反映する
	UpdateLight();

	// 最後に触った入力を判定する（スタートの案内が切り替わる）
	inputDeviceTracker_->Update();

	// カメラを回す
	titleCamera_->Update();

	// 幕は文字を隠せないため、幕に合わせて文字を薄める
	titleView_->SetTextAlpha(curtain_->GetTextAlpha());

	// 曲の大きさを進める
	audio_->Update();

	// 決定の前は決定の入力を見て、決定の後は幕を閉じてシーンを終える
	if (isDecided_) {
		UpdateLeaving();
		return;
	}
	UpdateDecide();
}

void TitleScene::UpdateDecide() {
	// 決定の入力（押した瞬間）を受け付ける。幕が開き切るまでは受け付けない
	if (!curtain_->IsOpened() || !inputCommand_->IsCommandActive("Decide")) {
		return;
	}

	// 核が一瞬大きくなって白く光り、案内が速く点滅する。幕はdecideDelayの後に閉じ始める
	isDecided_ = true;
	decideTimer_ = 0.0f;
	coreView_->PlayDecide();
	titleView_->PlayDecide();
	audio_->PlaySe(SoundEffect::kUiDecide);
}

void TitleScene::UpdateLeaving() {
	// 幕が閉じ切ったらシーンを終え、フェードを挟んでGameシーンへ進む
	if (isClosing_) {
		if (curtain_->IsClosed()) {
			isFinished_ = true;
		}
		return;
	}

	// 決定の反応を見せてから、幕を閉じ始める
	decideTimer_ += FpsCounter::GetDeltaTime();
	if (decideTimer_ >= decideDelay_) {
		isClosing_ = true;
		curtain_->Close();
		// 曲は幕が閉じる間に消す
		audio_->FadeOutBgm(curtain_->GetRemainingCloseTime());
	}
}

void TitleScene::LoadAssets() {
	// フィールドの床・氷の塊・氷の結晶・雪原の板のモデルを取得する（ゲームと同じ素材）
	fieldDiscModel_ = modelManager_->GetNameByModel(FieldAssetNames::kFieldDiscModelName);
	for (uint32_t i = 0; i < Field::kRockKinds; ++i) {
		rockModels_[i] = modelManager_->GetNameByModel(FieldAssetNames::kRockModelNames[i]);
		assert(rockModels_[i] != nullptr);
	}
	for (uint32_t i = 0; i < FieldScenery::kCrystalKinds; ++i) {
		crystalModels_[i] = modelManager_->GetNameByModel(FieldAssetNames::kCrystalModelNames[i]);
		assert(crystalModels_[i] != nullptr);
	}
	planeXZModel_ = modelManager_->GetNameByModel("planeXZ.obj");

	// 床と雪原と空の画像を取得する
	iceCrackAlbedoTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kIceCrackAlbedoName);
	iceCrackNormalTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kIceCrackNormalName);
	snowAlbedoTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSnowAlbedoName);
	snowNormalTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSnowNormalName);
	skyboxTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSkyboxTextureName);

	// 2Dの描画順の目印に使う白い画像。エンジンが最初に読み込む画像なので必ず存在し、ハンドルは0になりうるため確認しない
	whiteTextureHandle_ = textureManager_->GetHandleByName("white2x2.png");

	// 作品名の後ろの氷の破裂の画像を取得する（Resources/Textures/UI/Combo）
	comboBurstTextureHandle_ = textureManager_->GetHandleByName("ComboBurst.png");

	// 中央に浮かべる自機の核と枠のモデルを取得する（照準と丸影は使わないので空のまま）
	coreAssets_.core = modelManager_->GetNameByModel(kCoreModelName);
	coreAssets_.frame = modelManager_->GetNameByModel(kFrameModelName);

	// 氷の幕の画像を取得する
	curtainTextures_ = SceneCurtainView::LoadTextures(textureManager_);

	// 取得できなかったものがないか確認する（画像は取得できないと0が返る）
	assert(fieldDiscModel_ != nullptr);
	assert(planeXZModel_ != nullptr);
	assert(coreAssets_.core != nullptr);
	assert(coreAssets_.frame != nullptr);
	assert(iceCrackAlbedoTextureHandle_ != 0);
	assert(iceCrackNormalTextureHandle_ != 0);
	assert(snowAlbedoTextureHandle_ != 0);
	assert(snowNormalTextureHandle_ != 0);
	assert(skyboxTextureHandle_ != 0);
	assert(comboBurstTextureHandle_ != 0);
}

void TitleScene::RegisterDebugParameters() {
	// サブグループ名。ここを書き換えれば登録の全てに反映される
	const std::string kLightGroup = "Light";
	const std::string kDecideGroup = "Decide";

	debugParam_ = std::make_unique<DebugParameter>("TitleScene");

	// ライト
	debugParam_->Register("lightIntensity", lightIntensity_, 0, kLightGroup);
	debugParam_->Register("lightDirection", lightDirection_, 1, kLightGroup);
	debugParam_->Register("lightColor", lightColor_, 2, kLightGroup);

	// 決定
	debugParam_->Register("decideDelay", decideDelay_, 0, kDecideGroup);

	debugParam_->Apply();
}

void TitleScene::SetUpEnvironment() {
	// 背景を設定
	renderQueue_->SetSkyboxTexture(skyboxTextureHandle_);

	// 前のシーンのカメラは破棄されているため、このシーンのカメラを作り、描画に使うカメラとして設定する
	titleCamera_ = std::make_unique<TitleCamera>(1280, 720);
	titleCamera_->Update();
	renderQueue_->SetCamera(titleCamera_->GetCamera());

	// ライトを設定
	UpdateLight();
}

void TitleScene::CreateGameObjects() {
	// 2Dの描画順の目印（一番先に作る）。毎フレーム最初に透明な絵が届き、2Dの「絵→文字」の順が固定される
	gameObjectManager_->AddObject<SpriteOrderAnchor>(whiteTextureHandle_);

	// フィールドとフィールドの外の見た目（ゲームと同じ素材）
	Field* field = gameObjectManager_->AddObject<Field>(fieldDiscModel_, rockModels_, iceCrackAlbedoTextureHandle_, iceCrackNormalTextureHandle_);
	gameObjectManager_->AddObject<FieldScenery>(field, crystalModels_, planeXZModel_, snowAlbedoTextureHandle_, snowNormalTextureHandle_);

	// 中央に浮かぶ核と枠
	coreView_ = gameObjectManager_->AddObject<TitleCoreView>(coreAssets_);

	// 核から昇る冷気の粒と、フィールドに舞う氷の粒（アセットがなければ何も出さない）
	TitleAmbientEffect* ambientEffect = gameObjectManager_->AddObject<TitleAmbientEffect>(effectsManager_);
	ambientEffect->Start(coreView_->GetCoreCenter());

	// 作品名とスタートの案内
	titleView_ = gameObjectManager_->AddObject<TitleView>(fontManager_, comboBurstTextureHandle_);

	// 氷の幕（一番手前の絵にするため最後に作る）。ゲームから戻ったときは閉じた幕から開く。起動直後は幕なし
	curtain_ = gameObjectManager_->AddObject<SceneCurtainView>(curtainTextures_);
	curtain_->Open();
}

void TitleScene::UpdateLight() {
	LightManager* light = renderQueue_->GetLightManager();
	light->directionalLight_->SetLightIntensity(lightIntensity_);
	light->directionalLight_->SetLightColor(lightColor_);
	light->SetDirectionalDirction(lightDirection_);
}

void TitleScene::InputRegisterCommand() {

	// 決定（Spaceとパッドの A）。押した瞬間だけ有効にする。GameSceneも同じ名前で登録する
	inputCommand_->RegisterCommand("Decide", { KeyBinding{ DIK_SPACE, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });

	// 最後に触った入力の判定用。GameSceneも同じ名前で登録する
	InputDeviceTracker::RegisterCommands(inputCommand_);
}
