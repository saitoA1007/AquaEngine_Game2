#include "pch.h"
#include "TitleAmbientEffect.h"
#include "FPSCounter.h"
using namespace GameEngine;

TitleAmbientEffect::TitleAmbientEffect(EffectsManager* effectsManager) {
    // アセットがなければ、EffectPoolがログを1回出して空のままにする（effectsManagerがnullなら例外）
    auraPool_ = std::make_unique<EffectPool>(effectsManager, kAuraEffectName, kPoolSize);
    dustPool_ = std::make_unique<EffectPool>(effectsManager, kDustEffectName, kPoolSize);
    RegisterDebugParameters();
}

void TitleAmbientEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("TitleAmbientEffect");
    debugParam_->Register("dustCenter", dustCenter_, 0);
    debugParam_->Apply();
}

void TitleAmbientEffect::Start(const Vector3& coreCenter) {
    auraPool_->Play(coreCenter);
    dustPool_->Play(dustCenter_);
}

void TitleAmbientEffect::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で進める
    float deltaTime = FpsCounter::GetDeltaTime();
    auraPool_->Update(deltaTime);
    dustPool_->Update(deltaTime);
}

void TitleAmbientEffect::Draw() {
    auraPool_->Draw();
    dustPool_->Draw();
}
