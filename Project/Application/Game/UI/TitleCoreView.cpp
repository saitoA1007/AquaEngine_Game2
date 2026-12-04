#include "pch.h"
#include "TitleCoreView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace GameEngine;

TitleCoreView::TitleCoreView(const PlayerViewAssets& assets) {
    view_ = std::make_unique<PlayerView>(assets);
    RegisterDebugParameters();
    position_ = basePosition_;
}

void TitleCoreView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("TitleCoreView");
    debugParam_->Register("basePosition", basePosition_, 0);
    debugParam_->Register("bobHeight", bobHeight_, 1);
    debugParam_->Register("bobPeriod", bobPeriod_, 2);
    debugParam_->Register("turnPeriod", turnPeriod_, 3);
    debugParam_->Register("coreLiftHeight", coreLiftHeight_, 4);
    debugParam_->Apply();
}

void TitleCoreView::Update() {
    debugParam_->ApplyIfDirty();

    float deltaTime = FpsCounter::GetDeltaTime();
    timer_ += deltaTime;

    // ゆっくり上下させる
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    float bob = bobHeight_ * std::sin(kTwoPi * timer_ / (std::max)(bobPeriod_, 0.01f));
    position_ = { basePosition_.x, basePosition_.y + bob, basePosition_.z };

    // 狙いの向きを回して、核と枠をゆっくり回す（PlayerViewは狙いの向きへ滑らかに向く）
    float turn = kTwoPi * timer_ / (std::max)(turnPeriod_, 0.01f);
    Vector2 facing = { std::sin(turn), std::cos(turn) };
    view_->Update(deltaTime, 0.0f, false, facing);
}

void TitleCoreView::Draw() {
    view_->Draw(renderQueue_, position_);
}

void TitleCoreView::PlayDecide() {
    view_->PlayPulse();
    view_->PlayFlash();
}

Vector3 TitleCoreView::GetCoreCenter() const {
    return { basePosition_.x, basePosition_.y + coreLiftHeight_, basePosition_.z };
}
