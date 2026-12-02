#include "pch.h"
#include "PlayerHealEffect.h"
#include "FPSCounter.h"
using namespace GameEngine;

PlayerHealEffect::PlayerHealEffect(EffectsManager* effectsManager) {
    // アセットがなければ、EffectPoolがログを1回出して空のままにする（effectsManagerがnullなら例外）
    pool_ = std::make_unique<EffectPool>(effectsManager, kEffectName, kPoolSize);
    RegisterDebugParameters();
}

void PlayerHealEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("height", height_, 0);
    debugParam_->Apply();
}

void PlayerHealEffect::Update() {
    debugParam_->ApplyIfDirty();

    // ゲームの時間で進める（ゲームオーバー中は止まる）
    pool_->Update(FpsCounter::GetGameDeltaTime());
}

void PlayerHealEffect::Draw() {
    pool_->Draw();
}

void PlayerHealEffect::SetFollowPosition(const Vector3& playerPosition) {
    // 粒は親の行列からの相対位置で動くので、自機の位置への平行移動にする（核の中心は、ここからheightだけ上）
    followMatrix_ = Matrix4x4::MakeTranslateMatrix(playerPosition);
}

void PlayerHealEffect::Play() {
    // 親からの相対位置（核の高さ）で出し、自機に付いていくよう親を付ける
    EffectObject* effect = pool_->Play({ 0.0f, height_, 0.0f });
    if (effect == nullptr) {
        return;
    }
    effect->SetParent(&followMatrix_);
}
