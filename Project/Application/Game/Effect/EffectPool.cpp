#include "pch.h"
#include "EffectPool.h"
#include "LogManager.h"
#include <stdexcept>
using namespace GameEngine;

EffectPool::EffectPool(EffectsManager* effectsManager, const std::string& effectName, uint32_t count) {
    if (effectsManager == nullptr) {
        throw std::runtime_error("EffectPool: effects manager is null");
    }

    // アセットがまだ作られていなければ、ゲームを止めずに何も出さない
    if (effectsManager->GetAsset(effectName) == nullptr) {
        Log("EffectPool: effect \"" + effectName + "\" not found. The effect is disabled until the asset is created.");
        return;
    }

    // ゲームの途中で作らないよう、同時に出せる数だけ先に作る
    pool_.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        std::unique_ptr<EffectObject> effect = effectsManager->GetEffect(effectName);
        if (effect == nullptr) {
            break;
        }
        pool_.push_back(std::move(effect));
    }
}

EffectObject* EffectPool::Play(const Vector3& position) {
    // 再生していないものを探す。止めた後に粒が残っているものは、消えるまで使わない
    size_t count = pool_.size();
    for (size_t i = 0; i < count; ++i) {
        size_t index = (searchStart_ + i) % count;
        if (pool_[index]->IsPlaying()) {
            continue;
        }
        searchStart_ = index + 1;
        pool_[index]->Play(position);
        return pool_[index].get();
    }
    return nullptr;
}

void EffectPool::Update(float deltaTime) {
    for (std::unique_ptr<EffectObject>& effect : pool_) {
        if (!effect->IsPlaying()) {
            continue;
        }
        effect->Update(deltaTime);
    }
}

void EffectPool::Draw() {
    for (std::unique_ptr<EffectObject>& effect : pool_) {
        if (!effect->IsPlaying()) {
            continue;
        }
        effect->Draw();
    }
}
