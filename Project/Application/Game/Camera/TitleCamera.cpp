#include "pch.h"
#include "TitleCamera.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace GameEngine;

TitleCamera::TitleCamera(int clientWidth, int clientHeight) {
    camera_ = std::make_unique<Camera>();
    camera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} }, clientWidth, clientHeight);

    RegisterDebugParameters();
}

void TitleCamera::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("TitleCamera");
    debugParam_->Register("orbitPeriod", orbitPeriod_, 0);
    debugParam_->Register("distance", distance_, 1);
    debugParam_->Register("pitchDeg", pitchDeg_, 2);
    debugParam_->Register("lookHeight", lookHeight_, 3);
    debugParam_->Apply();
}

void TitleCamera::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で、1周orbitPeriod秒の速さで回る
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    angle_ += kTwoPi * FpsCounter::GetDeltaTime() / (std::max)(orbitPeriod_, 0.01f);
    angle_ = std::fmod(angle_, kTwoPi);

    // 向き: 見下ろす角度（Xの正は下向き）と、回った角度（Y）。前は(sin(角度), 0, cos(角度))
    float pitch = pitchDeg_ * std::numbers::pi_v<float> / 180.0f;
    camera_->transform_.rotate = { pitch, angle_, 0.0f };

    // 位置: 注視点から、前と逆向きへ距離だけ下がり、見下ろす角度の分だけ上がる
    float horizontal = distance_ * std::cos(pitch);
    Vector3 lookAt = { 0.0f, lookHeight_, 0.0f };
    Vector3 offset = { -std::sin(angle_) * horizontal, distance_ * std::sin(pitch), -std::cos(angle_) * horizontal };
    camera_->transform_.translate = lookAt + offset;
    camera_->Update();
}
