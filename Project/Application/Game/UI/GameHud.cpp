#include "pch.h"
#include "GameHud.h"
#include "FPSCounter.h"
using namespace GameEngine;

GameHud::GameHud(const Camera* camera, const HpHudModels& hpModels, uint32_t whiteTextureHandle) {
    hpHudView_ = std::make_unique<HpHudView>(camera, hpModels, whiteTextureHandle);
}

void GameHud::SetInput(const HudInput& input) {
    hpHudView_->SetHp(input.hp, input.maxHp);
}

void GameHud::Update() {
    hpHudView_->Update(FpsCounter::GetDeltaTime());
}

void GameHud::Draw() {
    // 非表示の間は描かない（状態は保つ）
    if (!isVisible_) {
        return;
    }
    hpHudView_->Draw(renderQueue_);
}
