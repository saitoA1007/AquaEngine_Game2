#include "pch.h"
#include "ClearIceDustEffect.h"
#include "FPSCounter.h"
using namespace GameEngine;

ClearIceDustEffect::ClearIceDustEffect(EffectsManager* effectsManager) {
    // アセットがなければ、EffectPoolがログを1回出して空のままにする（effectsManagerがnullなら例外）
    pool_ = std::make_unique<EffectPool>(effectsManager, kEffectName, kPoolSize);
    RegisterDebugParameters();
}

void ClearIceDustEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("centerOffset", centerOffset_, 0);
    debugParam_->Apply();
}

void ClearIceDustEffect::Update() {
    debugParam_->ApplyIfDirty();

    // クリアの後は世界が止まっているため、止まらない時間で進める
    pool_->Update(FpsCounter::GetDeltaTime());
}

void ClearIceDustEffect::Draw() {
    pool_->Draw();
}

void ClearIceDustEffect::Play(const Vector3& viewCenter) {
    if (isPlaying_) {
        return;
    }
    isPlaying_ = true;
    pool_->Play({ viewCenter.x + centerOffset_.x, centerOffset_.y, viewCenter.z + centerOffset_.z });
}
