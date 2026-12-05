#include "pch.h"
#include "BossFinaleEffect.h"
#include "FPSCounter.h"
using namespace GameEngine;

BossFinaleEffect::BossFinaleEffect(EffectsManager* effectsManager) {
    // アセットがなければ、EffectPoolがログを1回出して空のままにする（effectsManagerがnullなら例外）
    introRingPool_ = std::make_unique<EffectPool>(effectsManager, kIntroRingName, kPoolSize);
    introPillarPool_ = std::make_unique<EffectPool>(effectsManager, kIntroPillarName, kPoolSize);
    introBurstPool_ = std::make_unique<EffectPool>(effectsManager, kIntroBurstName, kPoolSize);
    shatterWavePool_ = std::make_unique<EffectPool>(effectsManager, kShatterWaveName, kPoolSize);
    flameBlowoutPool_ = std::make_unique<EffectPool>(effectsManager, kFlameBlowoutName, kPoolSize);
    RegisterDebugParameters();
}

void BossFinaleEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("floorHeight", floorHeight_, 0);
    debugParam_->Apply();
}

void BossFinaleEffect::Update() {
    debugParam_->ApplyIfDirty();

    // 登場の間は世界が止まっているため、止まらない時間で進める
    float deltaTime = FpsCounter::GetDeltaTime();
    introRingPool_->Update(deltaTime);
    introPillarPool_->Update(deltaTime);
    introBurstPool_->Update(deltaTime);
    shatterWavePool_->Update(deltaTime);
    flameBlowoutPool_->Update(deltaTime);
}

void BossFinaleEffect::Draw() {
    introRingPool_->Draw();
    introPillarPool_->Draw();
    introBurstPool_->Draw();
    shatterWavePool_->Draw();
    flameBlowoutPool_->Draw();
}

void BossFinaleEffect::PlayIntroRise(const Vector3& footPosition) {
    // 輪は床に寝かせた板なので、床から少し浮かせる。柱は床から昇る
    Vector3 floorPosition = { footPosition.x, floorHeight_, footPosition.z };
    introRingPool_->Play(floorPosition);

    // 前の柱が残っていれば止めてから出し直す
    StopIntroPillar();
    introPillar_ = introPillarPool_->Play(floorPosition);
}

void BossFinaleEffect::StopIntroPillar() {
    if (introPillar_ == nullptr) {
        return;
    }
    introPillar_->Stop();
    introPillar_ = nullptr;
}

void BossFinaleEffect::PlayIntroBurst(const Vector3& footPosition) {
    introBurstPool_->Play({ footPosition.x, floorHeight_, footPosition.z });
}

void BossFinaleEffect::PlayShatter(const Vector3& footPosition, float centerHeight) {
    // 衝撃波は床に広げ、炎が吹き消える粒は体の中心から散らす
    shatterWavePool_->Play({ footPosition.x, floorHeight_, footPosition.z });
    flameBlowoutPool_->Play({ footPosition.x, centerHeight, footPosition.z });
}
