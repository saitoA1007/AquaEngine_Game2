#include "pch.h"
#include "GameScene.h"
#include "ImguiManager.h"
using namespace GameEngine;

#include "Application/Game/UI/SpriteOrderAnchor.h"
#include "Application/Game/Phase/BossRetryRecord.h"
#include "PostProcess/PostEffectData.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cassert>

GameScene::~GameScene() {
	// 止めたまま次のシーンへ進まないよう、ゲームの時間を通常へ戻す
	FpsCounter::SetTimeScale(1.0f);
}

GameScene::GameScene() {
	// 入力コマンド設定s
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

void GameScene::Initialize() {

	// エンジンのリセットは、オブジェクトを消さずにInitializeをもう一度呼ぶ。前回のオブジェクトが残って二重にならないよう、先に全て削除する
	gameObjectManager_->ClearAll();

	// 終わりの状態と遷移先を戻す
	isGameEnded_ = false;
	isLeaving_ = false;
	nextSceneName_ = kGameSceneName;

	// デバッグのリセットでポーズのまま始まらないよう、ポーズを戻す（ポーズ画面は作り直される）
	isPaused_ = false;

	// 振動を作り直す。前回の振動は破棄時に止まる
	padVibration_ = std::make_unique<PadVibration>(inputCommand_);

	// ゲームオーバーの演出を作り直す（始まっていない状態から）
	defeatSequence_ = std::make_unique<DefeatSequence>();

	// 大ボスの登場と撃破の演出を作り直す（始まっていない状態から）
	bossIntroSequence_ = std::make_unique<BossIntroSequence>();
	bossVictorySequence_ = std::make_unique<BossVictorySequence>();


	// 背景・カメラ・ライトを設定する
	SetUpEnvironment();

	// ゲームオブジェクトを生成する
	CreateGameObjects(icicleShotModel_);
	SetUpSoundCallbacks();

	// 幕が開き始めるのと同時に、ゲームの曲を頭から流す（前のシーンの曲は止まる）
	audio_->StartBgm(BgmTrack::kGame);

	// 前回のリセット時にゲームオーバーやヒットストップで止まっていても、タイムスケールを1へ戻す
	hitStopTimer_ = 0.0f;
	UpdateTimeScale();

	// 「ボス戦から」で作られたシーンなら大ボス戦から始める。それ以外は最初からなので、前のゲームの記録を消す
	isBossRetry_ = BossRetryRecord::ConsumeRetryRequest();
	if (isBossRetry_) {
		StartBossRetry();
		return;
	}
	BossRetryRecord::Clear();

	// 開始のワンクッション（カメラが降りて核が現れる）を始める
	StartIntro();
}

void GameScene::StartIntro() {
	isIntroActive_ = true;

	// 前のシーンから閉じたまま来たときは、幕を開く（デバッグのリセットなど、閉じていなければ何もしない）
	curtain_->Open();

	// 降り切るまで動けず撃てず、中ボスまでの時間も数えない。操作方法のパネルは幕が開き切ってから出す
	player_->SetInputEnabled(false);
	player_->PlayAppear();
	gameCamera_->StartIntro();
	phaseDirector_->SetPaused(true);
	controlGuideView_->SetVisible(false);
}

void GameScene::StartBossRetry() {
	// 大ボスが出るまでは、開始のワンクッションと同じく途中の扱いにする（ポーズを開けない）
	isIntroActive_ = true;
	curtain_->Open();

	// 自機のアイテムを、大ボス戦に着いた時の数へ戻す
	player_->SetItemCounts(BossRetryRecord::GetShotCountItems(), BossRetryRecord::GetCooldownItems());

	// カメラの降下と核の出現は省く。動けず撃てないまま幕が開くのを待つ。雑魚の出現ルールは、登場の演出の後に渡す
	player_->SetInputEnabled(false);
	controlGuideView_->SetVisible(false);
	phaseDirector_->SetPaused(true);
	phaseDirector_->StartAtFinalBoss();
}

void GameScene::UpdateIntro() {
	if (!isIntroActive_) {
		return;
	}

	// 幕は文字を隠せないため、操作方法のパネルは幕が開き切ってから出す
	if (curtain_->IsOpened()) {
		controlGuideView_->SetVisible(true);
	}

	// 大ボス戦から始め直したときは、幕が開き切ったら大ボスを出す（出た瞬間のStartBossIntroで、この途中の扱いが終わる）
	if (isBossRetry_) {
		if (curtain_->IsOpened()) {
			phaseDirector_->SetPaused(false);
		}
		return;
	}

	// カメラが降り切った瞬間に、ゲームを始める
	if (gameCamera_->IsIntroFinished()) {
		FinishIntro();
	}
}

void GameScene::FinishIntro() {
	isIntroActive_ = false;

	// 最初の出現ルールを渡す（渡すまで雑魚は出ない）。中ボスまでの時間を数え始める
	ApplySpawnRule();
	phaseDirector_->SetPaused(false);

	// 「PHASE 1 / 10」を出す（文字が出た瞬間に足元の衝撃波が出る）。降り切ってから動ける・撃てる
	phaseBannerView_->Show(phaseDirector_->GetPhase(), phaseDirector_->GetPhaseCount(), 0.0f);
	player_->SetInputEnabled(true);
}

void GameScene::Update() {
	debugParam_->ApplyIfDirty();

	// ヒットストップの残り時間を止まらない時間で進める（このフレームの被弾で始まった分は減らさない）
	UpdateHitStop();

	// ライトの調整値を反映する
	UpdateLight();

	// 最後に触った入力を判定する（操作方法のパネルが次のフレームから切り替わる）
	inputDeviceTracker_->Update();


	// 検証用：同時破砕の計測を始める
	if (inputCommand_->IsCommandActive("ShatterBenchmark")) {
		shatterEffect_->StartBenchmark();
	}

	// シーン更新はオブジェクト更新の後に走るため、更新後のプレイヤー位置を敵が使える
	StepEnemies();

	// 敵の更新後の位置で、自機の弾を進めて当てる
	StepPlayerShots();

	// 開始のワンクッションの間は、カメラが降り切るのを待つ
	UpdateIntro();

	// 大ボスの登場と撃破の演出を進める（演出の外では何もしない）
	UpdateBossIntro();
	UpdateBossVictory();

	// 終わりの条件を判定する（ポーズ中は判定しない。デバッグのクリアでポーズのまま終わらないため）
	if (!isPaused_) {
		CheckGameEnd();
	}

	// ポーズの開け閉めと、ポーズ画面の選択を見る。終わった後は開かないので、終わりの判定の後に呼ぶ
	UpdatePause();

	// 終わっている間は行き先の選択を見る。行き先が決まった後は幕が閉じ切るのを待つ
	UpdateGameEnd();
	UpdateLeaving();

	// 止めるかどうかをタイムスケールへ反映する
	UpdateTimeScale();

	// そのフレームの振動を出す（命中と被弾は発生時に要求済み）。ゲームオーバー中とポーズ中は振動を止めたままにする
	if (!IsGameStopped() && !isPaused_) {
		padVibration_->Update();
	}

	// 押し戻し後のプレイヤー位置を追従する
	gameCamera_->Update(player_->GetPosition());

	// 中ボスの目印と回復のエフェクトへ、更新後の位置を渡す
	UpdateBossGuide();

	// 表示用の値を最後にまとめて渡す（オブジェクトの更新はシーンの更新より先に走るため、描画の直前に最新になる）
	UpdateHud();

	// このフレームで決まった曲の大きさを反映する
	audio_->Update();

#ifdef USE_IMGUI
	// フェーズ表の編集画面に出す、今いる敵の数を渡す
	phaseDirector_->SetActiveEnemyCount(enemyManager_->GetActiveEnemyCount());
#endif
}

void GameScene::Draw() {

}

void GameScene::LoadAssets() {
	// モデルを取得する
	icicleShotModel_ = modelManager_->GetNameByModel(kIcicleShotModelName);
	planeXZModel_ = modelManager_->GetNameByModel("planeXZ.obj");
	shellShardModel_ = modelManager_->GetNameByModel(kShellShardModelName);

	// フィールドの床の円盤を取得する（Resources/Models/FieldCrystal。半径1、UVは真上からの投影）
	fieldDiscModel_ = modelManager_->GetNameByModel(FieldAssetNames::kFieldDiscModelName);

	// 氷の塊のモデルを取得する（境目に並べる）
	for (uint32_t i = 0; i < Field::kRockKinds; ++i) {
		rockModels_[i] = modelManager_->GetNameByModel(FieldAssetNames::kRockModelNames[i]);
		assert(rockModels_[i] != nullptr);
	}

	// ひび割れの氷の画像を取得する（床。Resources/Textures/Field）
	iceCrackAlbedoTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kIceCrackAlbedoName);
	iceCrackNormalTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kIceCrackNormalName);
	assert(iceCrackAlbedoTextureHandle_ != 0);
	assert(iceCrackNormalTextureHandle_ != 0);

	// 雪の画像を取得する（外の雪原。Resources/Textures/Field）
	snowAlbedoTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSnowAlbedoName);
	snowNormalTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSnowNormalName);
	assert(snowAlbedoTextureHandle_ != 0);
	assert(snowNormalTextureHandle_ != 0);

	// 氷の結晶のモデルを取得する
	for (uint32_t i = 0; i < FieldScenery::kCrystalKinds; ++i) {
		crystalModels_[i] = modelManager_->GetNameByModel(FieldAssetNames::kCrystalModelNames[i]);
		assert(crystalModels_[i] != nullptr);
	}

	// 背景のテクスチャを取得する
	skyboxTextureHandle_ = textureManager_->GetHandleByName(FieldAssetNames::kSkyboxTextureName);

	// UIの矩形と自機の弾に使う白いテクスチャを取得する
	whiteTextureHandle_ = textureManager_->GetHandleByName("white2x2.png");

	// HIT表示の氷の破裂の画像を取得する（Resources/Textures/UI/Combo）
	comboBurstTextureHandle_ = textureManager_->GetHandleByName("ComboBurst.png");

	// 敵の弾の丸い絵を取得する（Resources/Textures。縁がぼけた白い円）
	enemyBulletTextureHandle_ = textureManager_->GetHandleByName("circle.png");

	// 中ボスのビームの外側に流す模様を取得する（Resources/Textures/Boss。白地にアルファで筋を描いた絵）
	bossBeamFlowTextureHandle_ = textureManager_->GetHandleByName("bossBeamFlow.png");
	assert(bossBeamFlowTextureHandle_ != 0);

	// 操作方法のパネルの画像を取得する
	LoadControlGuideTextures();

	// 氷の幕の画像を取得する（Resources/Textures/UI/Curtain）
	curtainTextures_ = SceneCurtainView::LoadTextures(textureManager_);

	// 中ボスの目印の画像を取得する（Resources/Textures/UI/BossMarker）
	bossMarkerFaceTextureHandle_ = textureManager_->GetHandleByName(kBossMarkerFaceName);
	bossMarkerRimTextureHandle_ = textureManager_->GetHandleByName(kBossMarkerRimName);

	// フェーズの表示が割れるときの氷のかけらの画像を取得する（Resources/Textures/UI/PhaseBanner）
	phaseShardTextureHandles_.clear();
	for (const char* name : kPhaseShardNames) {
		phaseShardTextureHandles_.push_back(textureManager_->GetHandleByName(name));
	}

	// 大ボスの撃破の光る割れ目の画像と、クリアの光る氷の板ときらめきの帯の画像を取得する（C9）
	bossCrackTextureHandle_ = textureManager_->GetHandleByName(kBossCrackName);
	clearSlabFaceTextureHandle_ = textureManager_->GetHandleByName(kClearSlabFaceName);
	clearSlabGlintTextureHandle_ = textureManager_->GetHandleByName(kClearSlabGlintName);

	// HPアイコン（3D）のモデルを取得する。破片モデルは核を8個に分けたもの（_cellの破壊グループが1つ）
	hpHudModels_.frame = modelManager_->GetNameByModel("hpFrame.gltf");
	hpHudModels_.core = modelManager_->GetNameByModel("hpCore.gltf");
	hpHudModels_.shard = modelManager_->GetNameByModel("hpCoreShard.gltf");

	// 自機の核はつらら核（Resources/Models/PlayerCore）、枠はHPアイコンと同じモデルを使う
	playerViewAssets_.core = modelManager_->GetNameByModel("playerCore.gltf");
	playerViewAssets_.frame = hpHudModels_.frame;

	// 照準マークは、仮に敵の弾と同じ板と丸い絵を使う
	playerViewAssets_.aimPlate = planeXZModel_;
	playerViewAssets_.aimTextureHandle = enemyBulletTextureHandle_;

	// 丸影は同じ板に、暗い円と水色の輪の絵を貼る（Resources/Textures/Player）
	playerViewAssets_.shadowPlate = planeXZModel_;
	playerViewAssets_.shadowDiscTextureHandle = textureManager_->GetHandleByName(kPlayerShadowDiscName);
	playerViewAssets_.shadowRingTextureHandle = textureManager_->GetHandleByName(kPlayerShadowRingName);

	// 取得できなかったモデルがないか確認する
	assert(fieldDiscModel_ != nullptr);
	assert(icicleShotModel_ != nullptr);
	assert(planeXZModel_ != nullptr);
	assert(shellShardModel_ != nullptr);
	assert(hpHudModels_.frame != nullptr);
	assert(hpHudModels_.core != nullptr);
	assert(hpHudModels_.shard != nullptr);
	assert(playerViewAssets_.core != nullptr);
	assert(playerViewAssets_.frame != nullptr);

	// 画像は取得できないと0が返るため、0でないことを確認する
	assert(comboBurstTextureHandle_ != 0);
	assert(enemyBulletTextureHandle_ != 0);
	assert(skyboxTextureHandle_ != 0);
	assert(playerViewAssets_.shadowDiscTextureHandle != 0);
	assert(playerViewAssets_.shadowRingTextureHandle != 0);
	assert(bossMarkerFaceTextureHandle_ != 0);
	assert(bossMarkerRimTextureHandle_ != 0);
	assert(bossCrackTextureHandle_ != 0);
	assert(clearSlabFaceTextureHandle_ != 0);
	assert(clearSlabGlintTextureHandle_ != 0);
	for (uint32_t handle : phaseShardTextureHandles_) {
		assert(handle != 0);
	}
}

void GameScene::LoadControlGuideTextures() {
	controlGuideTextures_.panelFace = textureManager_->GetHandleByName("ControlGuidePanelFace.png");
	controlGuideTextures_.panelEdge = textureManager_->GetHandleByName("ControlGuidePanelEdge.png");
	controlGuideTextures_.keyFace = textureManager_->GetHandleByName("ControlKeyFace.png");
	controlGuideTextures_.keyRim = textureManager_->GetHandleByName("ControlKeyRim.png");
	controlGuideTextures_.mouse = textureManager_->GetHandleByName("ControlMouse.png");
	controlGuideTextures_.mouseLeft = textureManager_->GetHandleByName("ControlMouseLeft.png");
	controlGuideTextures_.stick = textureManager_->GetHandleByName("ControlStick.png");
	controlGuideTextures_.trigger = textureManager_->GetHandleByName("ControlTrigger.png");

	assert(controlGuideTextures_.panelFace != 0);
	assert(controlGuideTextures_.panelEdge != 0);
	assert(controlGuideTextures_.keyFace != 0);
	assert(controlGuideTextures_.keyRim != 0);
	assert(controlGuideTextures_.mouse != 0);
	assert(controlGuideTextures_.mouseLeft != 0);
	assert(controlGuideTextures_.stick != 0);
	assert(controlGuideTextures_.trigger != 0);
}

void GameScene::RegisterDebugParameters() {
	// サブグループ名。ここを書き換えれば登録の全てに反映される
	const std::string kLightGroup = "Light";
	const std::string kPlayerStatsGroup = "PlayerStats";
	const std::string kHitReactionGroup = "HitReaction";
	const std::string kBossDefeatGroup = "BossDefeat";
	const std::string kDefeatGroup = "Defeat";

	debugParam_ = std::make_unique<DebugParameter>("GameScene");

	// ライト
	debugParam_->Register("lightIntensity", lightIntensity_, 0, kLightGroup);
	debugParam_->Register("lightDirection", lightDirection_, 1, kLightGroup);
	debugParam_->Register("lightColor", lightColor_, 2, kLightGroup);

	// プレイヤーの固定の値
	debugParam_->Register("moveSpeed", playerStats_.moveSpeed, 0, kPlayerStatsGroup);

	// 被弾の反応
	debugParam_->Register("hitStopTime", hitStopTime_, 0, kHitReactionGroup);
	debugParam_->Register("shardRadius", damageShardRadius_, 1, kHitReactionGroup);

	// 中ボスの撃破
	debugParam_->Register("bannerDelay", bannerDelay_, 0, kBossDefeatGroup);

	// ゲームオーバーの演出
	debugParam_->Register("defeatShardRadius", defeatShardRadius_, 0, kDefeatGroup);
	debugParam_->Register("defeatFrostProgress", defeatFrostProgress_, 1, kDefeatGroup);

	debugParam_->Apply();
}

void GameScene::SetUpEnvironment() {
	// 背景を設定
	renderQueue_->SetSkyboxTexture(skyboxTextureHandle_);

	// ゲーム専用カメラを生成し、描画に使用するカメラとして設定
	gameCamera_ = std::make_unique<GameCamera>(1280, 720);
	renderQueue_->SetCamera(gameCamera_->GetCamera());

	// ライトを設定
	UpdateLight();
}

void GameScene::CreateGameObjects(Model* icicleShotModel) {
	// 2Dの描画順の目印（一番先に作る）。同じ更新順なら作った順に描くので、毎フレーム最初に透明な絵が届き、2Dの「絵→文字」の順が固定される
	gameObjectManager_->AddObject<SpriteOrderAnchor>(whiteTextureHandle_);

	// フィールド
	field_ = gameObjectManager_->AddObject<Field>(fieldDiscModel_, rockModels_, iceCrackAlbedoTextureHandle_, iceCrackNormalTextureHandle_);

	// フィールドの外の見た目（雪原と氷の結晶）。半径と壁の幅はFieldから読む
	gameObjectManager_->AddObject<FieldScenery>(field_, crystalModels_, planeXZModel_, snowAlbedoTextureHandle_, snowNormalTextureHandle_);

	// プレイヤー
	player_ = gameObjectManager_->AddObject<Player>(playerViewAssets_, inputCommand_, field_, &playerStats_, gameCamera_->GetCamera());

	// 破片は敵より先に作る
	shatterEffect_ = gameObjectManager_->AddObject<ShatterEffectManager>(shellShardModel_);

	// 分裂の閃光（エフェクトエディタで作るSplitFlash。アセットがなければ何も出さない）
	splitFlashEffect_ = gameObjectManager_->AddObject<SplitFlashEffect>(effectsManager_);

	// 中ボスを倒して回復したときの、自機の周りの粒（PlayerHeal。アセットがなければ何も出さない）
	playerHealEffect_ = gameObjectManager_->AddObject<PlayerHealEffect>(effectsManager_);

	// フェーズの表示と同時に、自機の足元に出す衝撃波（PhaseShockwave。アセットがなければ何も出さない）
	phaseShockwaveEffect_ = gameObjectManager_->AddObject<PhaseShockwaveEffect>(effectsManager_);

	// 大ボスの登場と撃破の演出のエフェクトと、クリアの画面で舞う氷の粒（アセットがなければ何も出さない。C9）
	bossFinaleEffect_ = gameObjectManager_->AddObject<BossFinaleEffect>(effectsManager_);
	clearIceDustEffect_ = gameObjectManager_->AddObject<ClearIceDustEffect>(effectsManager_);

	// 敵（敵一覧とモデルの読み込みに失敗すると例外を投げる）。敵の光の板は敵の弾と同じ板と丸い絵を使う。中ボスの弾のモデルとレーザーの帯は白いテクスチャを使う。
	// 中ボスの弾が画面の外かはゲームのカメラで調べ、中ボスの攻撃のエフェクトはエンジンのEffectのアセットから作る（アセットがなければ何も出さない）。中ボスのビームの外側には流れる模様を貼る
	enemyManager_ = gameObjectManager_->AddObject<EnemyManager>(modelManager_, field_->GetRadius(), enemyBulletTextureHandle_, whiteTextureHandle_, bossBeamFlowTextureHandle_, planeXZModel_, shatterEffect_,
		gameCamera_->GetCamera(), effectsManager_);

	// 大ボスの撃破の光る割れ目の板（XZ平面の板をゲームのカメラへ向ける。C9）
	bossCrackView_ = gameObjectManager_->AddObject<BossCrackView>(planeXZModel_, bossCrackTextureHandle_, gameCamera_->GetCamera());

	// 自機の弾（敵より後に作る）。プレイヤーが撃つたびに弾を出す。光の板は敵の弾と同じ板と丸い絵を使う。画面の外かはゲームのカメラで調べる。中ボスに弾かれたときは跳ね返る（当たった所の六角形の盾は敵が出す）
	playerShotManager_ = gameObjectManager_->AddObject<PlayerShotManager>(icicleShotModel, whiteTextureHandle_, planeXZModel_, enemyBulletTextureHandle_, enemyManager_, gameCamera_->GetCamera());
	player_->SetShotCallback([this](const Vector3& position, const Vector2& direction) { playerShotManager_->Fire(position, direction); });

	// フェーズと中ボス（敵一覧を読んだ後に作る）。フェーズの出現ルールの変更を敵へ渡し、中ボスを出す・消す
	phaseDirector_ = gameObjectManager_->AddObject<PhaseDirector>(enemyManager_->GetDefinitions());
	phaseDirector_->SetRuleChangedCallback([this]() { ApplySpawnRule(); });
	phaseDirector_->SetBossSpawnCallback([this](const std::string& bossId) {
		bool isSpawned = enemyManager_->SpawnBoss(bossId, player_->GetPosition(), field_->GetRadius());
		// 大ボスが出た瞬間に、登場の演出を始める（C9）
		if (isSpawned && enemyManager_->IsFinalBossId(bossId)) {
			// 大ボス戦に着いたので、始め直すときのためにアイテムの数を覚える（ゲームオーバーのスローの間に出た分は着いたと数えない）
			if (!isGameEnded_) {
				BossRetryRecord::RecordArrival(player_->GetShotCountItems(), player_->GetCooldownItems());
			}
			StartBossIntro();
		}
		return isSpawned;
		});
	phaseDirector_->SetBossRemoveCallback([this]() { enemyManager_->RemoveBosses(); });
	// 最初の出現ルールは、開始のワンクッションの終わり（FinishIntro）で渡す

	// アイテム（プレイヤーと敵より後に作る）。正八面体はHPアイコンの核と同じモデルを使う
	itemManager_ = gameObjectManager_->AddObject<ItemManager>(player_, gameCamera_->GetCamera(), fontManager_, hpHudModels_.core);

	// 撃破の通知で、連鎖数を数え、アイテムを落とし、中ボスならフェーズを進めて、回復とフェーズの表示を出す。
	// 大ボスなら、フェーズの進行でクリアの状態になった後に撃破の演出を始める（C9）
	enemyManager_->SetDefeatCallback([this](const EnemyDefeatInfo& info) {
		PlayDefeatSound(info);
		comboPopupView_->AddHit(info.chainId, info.position);
		itemManager_->TryDrop(info.position);
		if (info.isBoss) {
			phaseDirector_->OnBossDefeated();
			PlayBossDefeatReward();
		}
		if (info.isFinalBoss) {
			StartBossVictory();
		}
		});

	// 弾が敵に命中するたびに振動させる
	playerShotManager_->SetHitCallback([this]() { padVibration_->PlayHit(); });

	// 敵が割れて弾が分裂するたびに、割れた位置へ閃光を出し、振動させる
	playerShotManager_->SetSplitCallback([this](const Vector3& position) {
		splitFlashEffect_->Play(position);
		padVibration_->PlaySplit();
		});

	// 常時表示のUIと連鎖数
	gameHud_ = gameObjectManager_->AddObject<GameHud>(gameCamera_->GetCamera(), hpHudModels_, whiteTextureHandle_);
	comboPopupView_ = gameObjectManager_->AddObject<ComboPopupView>(gameCamera_->GetCamera(), fontManager_, comboBurstTextureHandle_);

	// 右下の操作方法のパネル（ゲーム中は常に出し、終わったら隠す）
	controlGuideView_ = gameObjectManager_->AddObject<ControlGuideView>(fontManager_, controlGuideTextures_);

	// 中ボスの目印（画面の外なら端の矢印）。後ろの光の輪は敵の弾と同じ丸い絵を使う
	bossMarkerView_ = gameObjectManager_->AddObject<BossMarkerView>(gameCamera_->GetCamera(), bossMarkerFaceTextureHandle_, bossMarkerRimTextureHandle_, enemyBulletTextureHandle_);

	// フェーズの表示。文字が出た瞬間に自機の足元へ衝撃波を出す（関数はShowより先に渡す）。
	// 始まりの「PHASE 1 / 10」は、開始のワンクッションの終わり（FinishIntro）で出す
	phaseBannerView_ = gameObjectManager_->AddObject<PhaseBannerView>(fontManager_, comboBurstTextureHandle_, phaseShardTextureHandles_);
	phaseBannerView_->SetAppearCallback([this]() { phaseShockwaveEffect_->Play(player_->GetPosition()); });


	// ゲームオーバーの表示（幕の次に手前に重ねる）。クリアの光る氷の板ときらめきの帯の画像も渡す
	gameOverView_ = gameObjectManager_->AddObject<GameOverView>(inputCommand_, fontManager_, whiteTextureHandle_, controlGuideTextures_,
		clearSlabFaceTextureHandle_, clearSlabGlintTextureHandle_);

	// ポーズ画面（終わりの表示と同じ絵を使う。幕より奥に置くため幕より前に作る）
	pauseView_ = gameObjectManager_->AddObject<PauseView>(inputCommand_, fontManager_, whiteTextureHandle_, controlGuideTextures_);

	// 氷の幕（一番手前の絵にするため最後に作る）。前のシーンから閉じたまま来たときは閉じた幕から始まる
	curtain_ = gameObjectManager_->AddObject<SceneCurtainView>(curtainTextures_);
}

void GameScene::SetUpSoundCallbacks() {
	player_->SetFireCallback([this]() { audio_->PlaySe(SoundEffect::kShot); });
	itemManager_->SetPickupCallback([this]() { audio_->PlaySe(SoundEffect::kItemGet); });
	pauseView_->SetMoveCallback([this]() { audio_->PlaySe(SoundEffect::kUiMove); });
	gameOverView_->SetMoveCallback([this]() { audio_->PlaySe(SoundEffect::kUiMove); });
}

void GameScene::PlayDefeatSound(const EnemyDefeatInfo& info) {
	// 凍った大ボスはとどめでは割れずに残るので鳴らさない（砕ける瞬間はPlayBossShatterで鳴らす）
	if (info.isFinalBoss) {
		return;
	}
	if (info.isBoss) {
		audio_->PlaySe(SoundEffect::kBossBreak);
		return;
	}
	audio_->PlayShatter();
}

void GameScene::ApplySpawnRule() {
	// フェーズ表の現在の行を、敵が受け取るルールへ写す
	const PhaseRow& row = phaseDirector_->GetCurrentRow();
	EnemySpawnRule rule;
	rule.interval = row.spawnInterval;
	rule.perInterval = row.spawnPerInterval;
	rule.maxEnemies = row.maxEnemies;
	rule.weights = row.weights;
	enemyManager_->SetSpawnRule(rule);
}

bool GameScene::IsGameStopped() const {
	// 終わりの表示中は、ゲームの世界を止める。ここに条件を足していく
	return isGameEnded_;
}

bool GameScene::IsHitStopping() const {
	return hitStopTimer_ > 0.0f;
}

void GameScene::UpdateHitStop() {
	hitStopTimer_ = (std::max)(hitStopTimer_ - FpsCounter::GetDeltaTime(), 0.0f);
}

void GameScene::UpdateTimeScale() {
	// ポーズ中（ポーズ画面から出ていく間も）はゲームの世界を止める。ポーズ画面は止まらない時間で動く
	if (isPaused_) {
		FpsCounter::SetTimeScale(0.0f);
		return;
	}

	// ヒットストップの間はゲームの世界を止める。UIの動きは止まらない時間で進む
	if (IsHitStopping()) {
		FpsCounter::SetTimeScale(0.0f);
		return;
	}

	// ゲームが終わった後は、ゲームオーバーの演出のスローの間だけ遅く動かし、それ以外は止める（クリアは演出がないので止まる）
	if (IsGameStopped()) {
		FpsCounter::SetTimeScale(defeatSequence_->GetTimeScale());
		return;
	}

	// 大ボスの登場の演出の間は世界を止め、撃破の演出の間はスロー（引いて戻る間は1倍）にする
	if (bossIntroSequence_->IsActive()) {
		FpsCounter::SetTimeScale(bossIntroSequence_->GetTimeScale());
		return;
	}
	if (bossVictorySequence_->IsActive()) {
		FpsCounter::SetTimeScale(bossVictorySequence_->GetTimeScale());
		return;
	}

	FpsCounter::SetTimeScale(1.0f);
}

void GameScene::CheckGameEnd() {
	if (isGameEnded_) {
		return;
	}

	// HPが0ならゲームオーバー
	if (player_->GetHp() <= 0) {
		EndGame(GameEndType::kGameOver);
		return;
	}

	// 最後のフェーズの大ボスを倒したら、撃破の演出の終わり（UpdateBossVictory）でクリアにする。演出が始められなかったときだけ、すぐクリアにする
	if (phaseDirector_->IsCleared() && !bossVictorySequence_->IsStarted()) {
		EndGame(GameEndType::kClear);
		return;
	}

#ifdef USE_IMGUI
	// デバッグキーでもクリアにする。大ボスの演出の途中は何もしない
	if (inputCommand_->IsCommandActive("DebugClear") && !IsBossFinaleActive()) {
		// 大ボスが出ていれば、とどめを入れたのと同じく倒して、撃破の演出を最後まで流す（撃破の通知からStartBossVictoryが呼ばれる）
		if (enemyManager_->DefeatFinalBossForDebug()) {
			return;
		}
		EndGame(GameEndType::kClear);
	}
#endif
}

void GameScene::EndGame(GameEndType endType) {
	// 終わった後に弾を撃たないよう入力を切り、振動も止めてから、表示を開く。
	// 開始のワンクッションの途中（デバッグのクリア）なら、ワンクッションは終えずに打ち切る
	isGameEnded_ = true;
	isIntroActive_ = false;
	player_->SetInputEnabled(false);
	padVibration_->Stop();
	controlGuideView_->SetVisible(false);
	bossMarkerView_->SetVisible(false);
	phaseBannerView_->SetVisible(false);

	// 大ボスの撃破の演出の途中で自機がやられたら、ゲームオーバーを優先して演出を打ち切る（C9）
	AbortBossVictory();

	// 曲を少しずつ小さくする（終わりの表示の間も流し続ける。撃破の演出で小さくし始めていれば、そのまま）
	audio_->LowerBgmForEnding();

	// クリアはすぐに表示を開き、フィールドに氷の粒を舞わせる（大ボスの撃破の演出は、ここへ来る前に終わっている。C9）。
	// ゲームオーバーは演出（スロー → 凍り付き）の後に開く
	if (endType == GameEndType::kClear) {
		gameOverView_->Open(endType, false);
		clearIceDustEffect_->Play(player_->GetPosition());
		return;
	}
	StartDefeat();
}

void GameScene::StartDefeat() {
	defeatSequence_->Start();

	// 核が砕けて氷の欠片が飛び、カメラが寄り始める（丸影と照準も消える）
	player_->Shatter();
	shatterEffect_->Spawn(player_->GetPosition(), defeatShardRadius_);
	gameCamera_->StartDefeatZoom();
}

void GameScene::UpdateDefeat() {
	// 状態が変わったフレームだけ、次の演出を出す
	if (!defeatSequence_->Update(FpsCounter::GetDeltaTime())) {
		return;
	}

	// 凍り付きに入ったら、世界が止まり、画面の端から霜が張る
	if (defeatSequence_->GetState() == DefeatSequence::State::kFreeze) {
		curtain_->CloseTo(defeatFrostProgress_, defeatSequence_->GetFreezeTime());
		gameOverView_->PlayFreeze();
		return;
	}

	// 演出が終わったら、終わりの表示を開く
	if (defeatSequence_->IsFinished()) {
		// 大ボス戦に着いていたら、「ボス戦から」を選べるようにする
		gameOverView_->Open(GameEndType::kGameOver, BossRetryRecord::HasArrived());
	}
}

void GameScene::UpdateGameEnd() {
	// 行き先が決まった後は、幕が閉じ切るのを待つだけ（UpdateLeaving）
	if (!isGameEnded_ || isLeaving_) {
		return;
	}

	// ゲームオーバーの演出を進める（クリアと、始まっていない間は何もしない）
	UpdateDefeat();

	GameEndChoice choice = gameOverView_->GetChoice();
	if (choice == GameEndChoice::kNone) {
		return;
	}
	audio_->PlaySe(SoundEffect::kUiDecide);
	StartLeaving(choice);
}

void GameScene::StartBossIntro() {
	// 大ボス戦から始め直した直後の待ちは、ここで終わる（この先は登場の演出がポーズと入力を止める）
	isIntroActive_ = false;

	// 演出の位置は、出た瞬間の大ボスの位置（世界が止まるので動かない）
	float visualScale = 0.0f;
	if (!enemyManager_->TryGetFinalBoss(finaleBossPosition_, visualScale, finaleBossShellRadius_)) {
		return;
	}
	finaleBossCenterHeight_ = visualScale;

	bossIntroSequence_->Start();

	// 世界を止めている間は動けず撃てない。振動はゲームの時間で進むため、止めないと鳴り続ける
	player_->SetInputEnabled(false);
	padVibration_->Stop();
	bossMarkerView_->SetVisible(false);

	// 大ボスは床の下に隠しておき、カメラを大ボスへ寄せ始める
	enemyManager_->SetFinalBossRise(bossIntroSequence_->GetRiseHeight(), bossIntroSequence_->GetRiseScale());
	gameCamera_->StartFocus(finaleBossPosition_, bossIntroSequence_->GetFocusDistance(), bossIntroSequence_->GetFocusTime());

	// このフレームから世界を止める
	UpdateTimeScale();
}

void GameScene::UpdateBossIntro() {
	if (!bossIntroSequence_->IsActive()) {
		return;
	}

	// 止まらない時間で進め、昇る見た目を毎フレーム渡す
	bool isChanged = bossIntroSequence_->Update(FpsCounter::GetDeltaTime());
	enemyManager_->SetFinalBossRise(bossIntroSequence_->GetRiseHeight(), bossIntroSequence_->GetRiseScale());
	if (!isChanged) {
		return;
	}

	// 状態が変わったフレームだけ、次の演出を出す
	switch (bossIntroSequence_->GetState()) {
	case BossIntroSequence::State::kRise:
		// 床に炎の輪が広がり、炎の粒の柱が昇る。昇る間は画面が弱く揺れ続ける
		bossFinaleEffect_->PlayIntroRise(finaleBossPosition_);
		gameCamera_->SetContinuousShake(bossIntroSequence_->GetRiseShakeAmplitude());
		break;
	case BossIntroSequence::State::kBurst:
		// 燃え上がり。炎の衝撃波、強い揺れ、振動
		bossFinaleEffect_->StopIntroPillar();
		bossFinaleEffect_->PlayIntroBurst(finaleBossPosition_);
		gameCamera_->SetContinuousShake(0.0f);
		gameCamera_->StartShake(bossIntroSequence_->GetBurstShakeAmplitude(), bossIntroSequence_->GetBurstShakeTime());
		padVibration_->PlayImpact();
		break;
	case BossIntroSequence::State::kReturn:
		gameCamera_->StartFocusReturn(bossIntroSequence_->GetReturnTime());
		break;
	case BossIntroSequence::State::kFinished:
		FinishBossIntro();
		break;
	default:
		break;
	}
}

void GameScene::FinishBossIntro() {
	// 昇る見た目を戻し、動ける・撃てるようにする（世界はUpdateTimeScaleで動き出す）
	enemyManager_->SetFinalBossRise(0.0f, 1.0f);
	player_->SetInputEnabled(true);
	bossMarkerView_->SetVisible(true);

	// 最後のフェーズの出現ルールを渡す（大ボス戦から始め直したときは、ここまで雑魚を出さない。通して遊んだときは同じルールの渡し直し）
	ApplySpawnRule();

	// 開始のワンクッションの終わりと同じく、「FINAL PHASE」を出す（文字が出た瞬間に足元の衝撃波が出る）
	phaseBannerView_->Show(phaseDirector_->GetPhase(), phaseDirector_->GetPhaseCount(), 0.0f);
}

void GameScene::StartBossVictory() {
	// ゲームが終わった後（ゲームオーバーのスローの間に残った弾で倒したときなど）と、2回目は始めない
	if (isGameEnded_ || bossVictorySequence_->IsStarted()) {
		return;
	}

	// 演出の位置は、倒して残している大ボスの位置
	float visualScale = 0.0f;
	if (!enemyManager_->TryGetFinalBoss(finaleBossPosition_, visualScale, finaleBossShellRadius_)) {
		return;
	}
	finaleBossCenterHeight_ = visualScale;

	bossVictorySequence_->Start();

	// とどめの瞬間から、曲を少しずつ小さくする
	audio_->LowerBgmForEnding();

	// 動けず撃てない。中ボスの目印を隠し、カメラを大ボスへ寄せ始める
	player_->SetInputEnabled(false);
	bossMarkerView_->SetVisible(false);
	gameCamera_->StartFocus(finaleBossPosition_, bossVictorySequence_->GetZoomDistance(), bossVictorySequence_->GetZoomTime());
}

void GameScene::UpdateBossVictory() {
	if (!bossVictorySequence_->IsActive()) {
		return;
	}

	// 状態が変わったフレームと、ひびが広がったフレームだけ、次の演出を出す
	if (!bossVictorySequence_->Update(FpsCounter::GetDeltaTime())) {
		return;
	}

	switch (bossVictorySequence_->GetState()) {
	case BossVictorySequence::State::kCrack:
		PlayBossCrack(bossVictorySequence_->GetCrackCount());
		break;
	case BossVictorySequence::State::kShatter:
		PlayBossShatter();
		break;
	case BossVictorySequence::State::kPullBack:
		// 世界を1倍に戻し（UpdateTimeScale）、カメラを自機の位置・元の距離へ引いて戻す
		gameCamera_->StartFocusReturn(bossVictorySequence_->GetReturnTime());
		break;
	case BossVictorySequence::State::kFinished:
		EndGame(GameEndType::kClear);
		break;
	default:
		break;
	}
}

void GameScene::AbortBossVictory() {
	if (!bossVictorySequence_->IsActive()) {
		return;
	}
	bossVictorySequence_->Abort();

	// 割れ目の板を消し、カメラを自機へ戻す（ゲームオーバーの寄りが自機へ向かうように）。
	// 残した大ボスは凍った姿のまま止めておく
	bossCrackView_->Hide();
	gameCamera_->StartFocusReturn(bossVictorySequence_->GetReturnTime());
}

void GameScene::PlayBossCrack(int32_t crackCount) {
	// 回を追うごとに強める
	float strength = bossVictorySequence_->GetCrackStrength(crackCount);
	Vector3 center = { finaleBossPosition_.x, finaleBossCenterHeight_, finaleBossPosition_.z };

	// 光る割れ目の板を広げ、大ボスを白く光らせる。光る時間は止まらない時間で決めるので、ゲームの時間（スロー）へ直して渡す
	bossCrackView_->Show(center, finaleBossShellRadius_, crackCount, bossVictorySequence_->GetMaxCrackCount());
	enemyManager_->FlashHeldFinalBoss(bossVictorySequence_->GetCrackFlashTime() * bossVictorySequence_->GetSlowScale());

	// 閃光、小さな破片、小さな揺れ、割れる音（ひびは必ず鳴らすので、雑魚の間引きは通さない）
	audio_->PlaySe(SoundEffect::kShatter);
	splitFlashEffect_->Play(center);
	shatterEffect_->Spawn(finaleBossPosition_, bossVictorySequence_->GetCrackShardRadius() * strength);
	gameCamera_->StartShake(bossVictorySequence_->GetCrackShakeAmplitude() * strength, bossVictorySequence_->GetCrackShakeTime());
}

void GameScene::PlayBossShatter() {
	// 割れ目の板を消し、大ボスを大きな破片にして砕く
	bossCrackView_->Hide();
	enemyManager_->ShatterHeldFinalBoss(bossVictorySequence_->GetShatterRadiusScale());
	// 一緒に割れる雑魚の分は鳴らさず、大ボスの砕ける音だけにする
	audio_->PlaySe(SoundEffect::kBossBreak);

	// 同じ瞬間に、残った雑魚を割り（通知なし）、弾を消し、雑魚の出現を止める
	enemyManager_->ShatterAllEnemies();
	enemyManager_->StopSpawning();

	// 白と水色の衝撃波、炎が吹き消える粒、強い揺れ、振動
	bossFinaleEffect_->PlayShatter(finaleBossPosition_, finaleBossCenterHeight_);
	gameCamera_->StartShake(bossVictorySequence_->GetShatterShakeAmplitude(), bossVictorySequence_->GetShatterShakeTime());
	padVibration_->PlayImpact();
}

bool GameScene::IsBossFinaleActive() const {
	return bossIntroSequence_->IsActive() || bossVictorySequence_->IsActive();
}

void GameScene::StartLeaving(GameEndChoice choice) {
	isLeaving_ = true;
	nextSceneName_ = (choice == GameEndChoice::kTitle) ? kTitleSceneName : kGameSceneName;

	// 「ボス戦から」だけは記録を残して次のシーンへ頼む。それ以外の行き先は、前の記録が残らないように消す
	if (choice == GameEndChoice::kBossRetry) {
		BossRetryRecord::RequestRetry();
	} else {
		BossRetryRecord::Clear();
	}

	// 幕を閉じ始める（霜が途中まで張っていれば、そこから閉じ切る）
	curtain_->Close();

	// 幕は文字を隠せないため、文字を出す部品を隠し、終わりの表示の文字は幕が閉じる間に薄めて消す
	comboPopupView_->SetVisible(false);
	itemManager_->SetLabelVisible(false);
	phaseBannerView_->SetVisible(false);
	controlGuideView_->SetVisible(false);

	// 出ていく元（終わりの表示かポーズ画面）の文字を薄める。開いていない方は描かれないので、両方に伝えてよい
	float fadeTime = curtain_->GetRemainingCloseTime();
	gameOverView_->FadeOutTexts(fadeTime);
	pauseView_->FadeOutTexts(fadeTime);

	// 曲も幕が閉じる間に消す
	audio_->FadeOutBgm(fadeTime);
}

void GameScene::UpdateLeaving() {
	if (!isLeaving_) {
		return;
	}

	// 幕が閉じ切ってからシーンを終える（フェードを挟んで次のシーンが作られる）
	if (curtain_->IsClosed()) {
		isFinished_ = true;
	}
}

bool GameScene::CanOpenPause() const {
	// 自機を操作できる間だけ開ける。開始のワンクッション、大ボスの登場・撃破の演出の間（C9）、
	// ゲームが終わった後（ゲームオーバーの演出・終わりの表示・クリア）、幕が閉じる間は開けない
	if (isIntroActive_ || IsBossFinaleActive() || isGameEnded_ || isLeaving_) {
		return false;
	}
	return true;
}

void GameScene::UpdatePause() {
	// 出ていく途中は、幕が閉じ切るのを待つだけ
	if (isLeaving_) {
		return;
	}

	bool isPausePressed = inputCommand_->IsCommandActive("Pause");

	// 閉じているときは、開けるときだけ開く（開けないときは押しても何も起きない）
	if (!isPaused_) {
		if (isPausePressed && CanOpenPause()) {
			OpenPause();
		}
		return;
	}

	// 開いているときは、ポーズの入力か「つづける」で閉じる
	PauseChoice choice = pauseView_->GetChoice();
	if (isPausePressed || choice == PauseChoice::kContinue) {
		ClosePause();
		return;
	}

	// 「やり直す」「タイトルへ」は、終わりの表示と同じ流れで幕を閉じて出ていく（時間は止めたまま）
	if (choice == PauseChoice::kRetry) {
		audio_->PlaySe(SoundEffect::kUiDecide);
		StartLeaving(GameEndChoice::kRetry);
		return;
	}
	if (choice == PauseChoice::kTitle) {
		audio_->PlaySe(SoundEffect::kUiDecide);
		StartLeaving(GameEndChoice::kTitle);
	}
}

void GameScene::OpenPause() {
	isPaused_ = true;
	pauseView_->Open();

	// 開く音を鳴らし、曲を小さくする（鳴っている効果音は止めない）
	audio_->PlaySe(SoundEffect::kUiDecide);
	audio_->LowerBgmForPause();

	// 狙いも撃つのも止め、振動を止める（振動はゲームの時間で進むため、止めないと鳴り続ける）
	player_->SetInputEnabled(false);
	padVibration_->Stop();

	// 2Dは全部の絵の後に全部の文字を描くため、暗い板の上に残る文字を出す部品を隠す（状態は消えない）
	comboPopupView_->SetVisible(false);
	itemManager_->SetLabelVisible(false);
	phaseBannerView_->SetVisible(false);
	controlGuideView_->SetVisible(false);
}

void GameScene::ClosePause() {
	// すぐに再開する（板と文字のフェードアウトと同時にゲームが動く）
	isPaused_ = false;
	pauseView_->Close();
	player_->SetInputEnabled(true);

	// ESC・STARTと「つづける」のどちらで閉じても、音はここの1回だけ
	audio_->PlaySe(SoundEffect::kUiDecide);
	audio_->RestoreBgm();

	// 隠した部品を戻す。止まっていた時間なので、HIT表示やフェーズの表示は続きから出る
	comboPopupView_->SetVisible(true);
	itemManager_->SetLabelVisible(true);
	phaseBannerView_->SetVisible(true);
	controlGuideView_->SetVisible(true);
}

void GameScene::UpdateHud() {
	// 表示用の値をまとめる
	HudInput input;
	input.hp = player_->GetHp();
	input.maxHp = player_->GetMaxHp();
	gameHud_->SetInput(input);

}

void GameScene::PlayBossDefeatReward() {
	// 大ボスを倒したときはクリアになるので、回復もフェーズの表示も出さない。
	// ゲームオーバーの演出のスローの間に、残った弾で中ボスを倒したときも出さない（HP0から戻さないため）
	if (phaseDirector_->IsCleared() || isGameEnded_) {
		return;
	}

	// HPを戻す。戻ったときだけ、自機の周りに回復の粒を出す（HPアイコンの核は、次のUpdateHudで増えた分が弾んで戻る）
	if (player_->Heal(kBossHealAmount)) {
		playerHealEffect_->SetFollowPosition(player_->GetPosition());
		playerHealEffect_->Play();
	}

	// 最後のフェーズ（大ボス）へ入るときは回復だけ。「FINAL PHASE」と足元の衝撃波は、大ボスの登場の演出の後に出す（C9）
	if (phaseDirector_->GetPhase() >= phaseDirector_->GetPhaseCount()) {
		return;
	}

	// 中ボスが割れる閃光を先に見せるため、少し遅らせてフェーズの表示を出す
	phaseBannerView_->Show(phaseDirector_->GetPhase(), phaseDirector_->GetPhaseCount(), bannerDelay_);
}

void GameScene::UpdateBossGuide() {
	Vector3 bossPosition = { 0.0f, 0.0f, 0.0f };
	float bossVisualScale = 0.0f;
	bool hasBoss = enemyManager_->TryGetBossPosition(bossPosition, bossVisualScale);
	bossMarkerView_->SetTarget(hasBoss, bossPosition, bossVisualScale);

	playerHealEffect_->SetFollowPosition(player_->GetPosition());
}

void GameScene::StepPlayerShots() {
	playerShotManager_->UpdateShots(field_->GetRadius());
}

void GameScene::StepEnemies() {
	// 敵が見るプレイヤーの情報をまとめる
	EnemyInput input;
	input.playerPosition = player_->GetPosition();
	input.playerRadius = player_->GetRadius();
	input.fieldRadius = field_->GetRadius();

	// 敵を更新し、結果を受け取る
	EnemyOutput output = enemyManager_->UpdateEnemies(input);

	// 結果をプレイヤーへ反映する。実際にHPが減ったときだけ、被弾の演出と振動を出す。
	// ゲームが終わった後（ゲームオーバーの演出のスローの間）は、砕けた核へ当たっても何も起こさない。大ボスの演出の間は被弾しない
	if (!isGameEnded_ && !IsBossFinaleActive() && player_->TakeDamage(output.damage)) {
		PlayDamageReaction();
	}
	player_->ApplyPushback(output.pushback);

	// 予告の帯が出た瞬間と、レーザーを撃ち始めた瞬間の音
	if (output.attackSignal.isWarningStarted) {
		audio_->PlaySe(SoundEffect::kWarning);
	}
	if (output.attackSignal.isLaserStarted) {
		audio_->PlaySe(SoundEffect::kBossLaser);
	}
}

void GameScene::PlayDamageReaction() {
	// HPの核が砕ける表示と振動と音（自機の閃光はPlayer::TakeDamageが出す）
	audio_->PlaySe(SoundEffect::kPlayerHit);
	gameHud_->PlayDamage();
	padVibration_->PlayDamage();

	// 自機の位置で、敵が割れるのと同じ氷の欠片を飛ばす
	shatterEffect_->Spawn(player_->GetPosition(), damageShardRadius_);

	// 画面を揺らし、世界を一瞬止める。どちらも止まらない時間で進む
	gameCamera_->StartShake();
	hitStopTimer_ = (std::max)(hitStopTime_, 0.0f);
}

void GameScene::UpdateLight() {
	LightManager* light = renderQueue_->GetLightManager();
	light->directionalLight_->SetLightIntensity(lightIntensity_);
	light->directionalLight_->SetLightColor(lightColor_);
	light->SetDirectionalDirction(lightDirection_);
}

void GameScene::InputRegisterCommand() {

	// 移動の入力コマンドを登録する
	inputCommand_->RegisterCommand("MoveUp", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	inputCommand_->RegisterCommand("MoveDown", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	inputCommand_->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	inputCommand_->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });

	// 撃つ（マウスの左ボタンとパッドのR2の長押し）。狙いはマウスの位置か右スティックで、Playerが直接読む
	// マウスはゲーム画面の外では撃たないため、パッドとは別のコマンドにする
	inputCommand_->RegisterCommand("ShootMouse", { MouseBinding{ 0, PressType::kPush } });
	inputCommand_->RegisterCommand("ShootPad", { PadTriggerBinding{ PadSide::kRight, PressType::kPush } });

	// 終わりの表示の操作。決定（Spaceとパッドの A）は押した瞬間だけ有効。TitleSceneも同じ名前で登録する
	inputCommand_->RegisterCommand("Decide", { KeyBinding{ DIK_SPACE, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });

	// 選択の上下（W・S、↑・↓、十字キー）。押した瞬間だけ有効。スティックはGameOverViewが倒した瞬間を見分ける
	inputCommand_->RegisterCommand("MenuUp", { KeyBinding{ DIK_W, PressType::kTrigger }, KeyBinding{ DIK_UP, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP, PressType::kTrigger } });
	inputCommand_->RegisterCommand("MenuDown", { KeyBinding{ DIK_S, PressType::kTrigger }, KeyBinding{ DIK_DOWN, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN, PressType::kTrigger } });

	// ポーズの開け閉め（ESCとパッドのSTART）。押した瞬間だけ有効
	inputCommand_->RegisterCommand("Pause", { KeyBinding{ DIK_ESCAPE, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_START, PressType::kTrigger } });

	// 最後に触った入力の判定用。TitleSceneも同じ名前で登録する
	InputDeviceTracker::RegisterCommands(inputCommand_);

#ifdef USE_IMGUI
	// 仮のクリア（デバッグ用。ボスができるまで）
	inputCommand_->RegisterCommand("DebugClear", { KeyBinding{ DIK_F8, PressType::kTrigger } });
#endif


	// 同時破砕の計測の開始（検証用）
	inputCommand_->RegisterCommand("ShatterBenchmark", { KeyBinding{ DIK_F9, PressType::kTrigger } });

}
