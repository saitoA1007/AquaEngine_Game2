#include "pch.h"
#include "SplitFlashEffect.h"
#include "FPSCounter.h"
#include "LogManager.h"
#include <stdexcept>
#include <string>
using namespace GameEngine;

SplitFlashEffect::SplitFlashEffect(EffectsManager* effectsManager) {
    if (effectsManager == nullptr) {
        throw std::runtime_error("SplitFlashEffect: effects manager is null");
    }

    CreatePool(effectsManager);
    RegisterDebugParameters();
}

void SplitFlashEffect::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("height", height_, 0);
    debugParam_->Apply();
}

void SplitFlashEffect::CreatePool(EffectsManager* effectsManager) {
    // アセットがまだ作られていなければ、ゲームを止めずに何も出さない
    if (effectsManager->GetAsset(kEffectName) == nullptr) {
        Log(std::string("SplitFlashEffect: effect \"") + kEffectName + "\" not found. The split flash is disabled until the asset is created.");
        return;
    }

    // 連鎖の最中に作らないよう、同時に出せる数だけ先に作る（エンジンのPlayは空きがないと新しく作るため使わない）
    pool_.reserve(kPoolSize);
    for (uint32_t i = 0; i < kPoolSize; ++i) {
        std::unique_ptr<EffectObject> effect = effectsManager->GetEffect(kEffectName);
        if (effect == nullptr) {
            break;
        }
        pool_.push_back(std::move(effect));
    }
}

void SplitFlashEffect::Update() {
    debugParam_->ApplyIfDirty();

    // ゲームの時間で進める（ゲームオーバー中は止まる。引数なしのUpdateは止まらない時間を使うので使わない）
    float deltaTime = FpsCounter::GetGameDeltaTime();
    for (std::unique_ptr<EffectObject>& effect : pool_) {
        if (!effect->IsPlaying()) {
            continue;
        }
        effect->Update(deltaTime);
    }
}

void SplitFlashEffect::Draw() {
    for (std::unique_ptr<EffectObject>& effect : pool_) {
        if (!effect->IsPlaying()) {
            continue;
        }
        effect->Draw();
    }
}

EffectObject* SplitFlashEffect::AcquireEffect() {
    size_t count = pool_.size();
    for (size_t i = 0; i < count; ++i) {
        size_t index = (searchStart_ + i) % count;
        if (!pool_[index]->IsPlaying()) {
            searchStart_ = index + 1;
            return pool_[index].get();
        }
    }
    return nullptr;
}

void SplitFlashEffect::Play(const Vector3& position) {
    // 空きがなければ（アセットがないときも）出さない
    EffectObject* effect = AcquireEffect();
    if (effect == nullptr) {
        return;
    }

    effect->Play({ position.x, height_, position.z });
}
