#include "pch.h"
#include "PhaseShockwaveEffect.h"
#include "FPSCounter.h"
using namespace GameEngine;

PhaseShockwaveEffect::PhaseShockwaveEffect(EffectsManager* effectsManager) {
    // アセットがなければ、EffectPoolがログを1回出して空のままにする（effectsManagerがnullなら例外）
    pool_ = std::make_unique<EffectPool>(effectsManager, kEffectName, kPoolSize);
    RegisterDebugParameters();
}

void PhaseShockwaveEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("height", height_, 0);
    debugParam_->Apply();
}

void PhaseShockwaveEffect::Update() {
    debugParam_->ApplyIfDirty();

    // ゲームの時間で進める（ゲームオーバー中は止まる）
    pool_->Update(FpsCounter::GetGameDeltaTime());
}

void PhaseShockwaveEffect::Draw() {
    pool_->Draw();
}

void PhaseShockwaveEffect::Play(const Vector3& footPosition) {
    // 輪は床に寝かせた板なので、丸影と重ならないよう床から少し浮かせる
    pool_->Play({ footPosition.x, height_, footPosition.z });
}
