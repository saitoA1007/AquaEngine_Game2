#include "pch.h"
#include "GameCamera.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace GameEngine;

GameCamera::GameCamera(int clientWidth, int clientHeight) {
    camera_ = std::make_unique<Camera>();
    camera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} }, clientWidth, clientHeight);

    RegisterDebugParameters();
}

void GameCamera::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("GameCamera");
    debugParam_->Register("distance", distance_);
    debugParam_->Register("pitchDeg", pitchDeg_);
    debugParam_->Register("followRate", followRate_);

    // 画面の揺れ
    const std::string kShakeGroup = "Shake";
    debugParam_->Register("shakeTime", shakeTime_, 0, kShakeGroup);
    debugParam_->Register("shakeAmplitude", shakeAmplitude_, 1, kShakeGroup);

    // 開始のワンクッションの降下
    const std::string kIntroGroup = "Intro";
    debugParam_->Register("introDistance", introDistance_, 0, kIntroGroup);
    debugParam_->Register("introTime", introTime_, 1, kIntroGroup);

    // ゲームオーバーの寄り
    const std::string kDefeatGroup = "Defeat";
    debugParam_->Register("defeatDistance", defeatDistance_, 0, kDefeatGroup);
    debugParam_->Register("defeatZoomTime", defeatZoomTime_, 1, kDefeatGroup);
    debugParam_->Apply();
}

void GameCamera::StartShake() {
    shakeTimer_ = (std::max)(shakeTime_, 0.0f);
}

void GameCamera::StartIntro() {
    isIntroActive_ = true;
    introTimer_ = 0.0f;
}

void GameCamera::StartDefeatZoom() {
    // 降下の途中でも、今の距離から寄せ始める
    defeatZoomStartDistance_ = UpdateDistance();
    isIntroActive_ = false;
    isDefeatZoomActive_ = true;
    defeatZoomTimer_ = 0.0f;
}

Vector3 GameCamera::UpdateShake() {
    if (shakeTimer_ <= 0.0f) {
        return { 0.0f, 0.0f, 0.0f };
    }

    // ヒットストップ中も揺れが見えるよう、止まらない時間で進める
    shakeTimer_ = (std::max)(shakeTimer_ - FpsCounter::GetDeltaTime(), 0.0f);

    // 残り時間の割合で弱め、各軸を-1〜1の乱数で散らす
    float strength = shakeAmplitude_ * shakeTimer_ / (std::max)(shakeTime_, 0.01f);
    std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);
    float x = distribution(shakeRandom_);
    float y = distribution(shakeRandom_);
    float z = distribution(shakeRandom_);
    return { x * strength, y * strength, z * strength };
}

float GameCamera::EaseOut(float t) {
    float u = 1.0f - (std::clamp)(t, 0.0f, 1.0f);
    return 1.0f - u * u * u;
}

float GameCamera::UpdateDistance() {
    // ゲームオーバーの寄り: 寄り始めの距離から、止まらない時間で寄せる（世界が止まっていても縮む）
    if (isDefeatZoomActive_) {
        float t = defeatZoomTimer_ / (std::max)(defeatZoomTime_, 0.01f);
        return defeatZoomStartDistance_ + (defeatDistance_ - defeatZoomStartDistance_) * EaseOut(t);
    }

    // 開始のワンクッション: 高い所から今の距離へ降りる
    if (isIntroActive_) {
        float t = introTimer_ / (std::max)(introTime_, 0.01f);
        return introDistance_ + (distance_ - introDistance_) * EaseOut(t);
    }
    return distance_;
}

void GameCamera::Update(const Vector3& targetPosition) {
    debugParam_->ApplyIfDirty();

    // 降下と寄りの時間を、止まらない時間で進める
    float deltaTime = FpsCounter::GetDeltaTime();
    if (isIntroActive_) {
        introTimer_ = (std::min)(introTimer_ + deltaTime, (std::max)(introTime_, 0.0f));
    }
    if (isDefeatZoomActive_) {
        defeatZoomTimer_ = (std::min)(defeatZoomTimer_ + deltaTime, (std::max)(defeatZoomTime_, 0.0f));
    }

    // 初回は補間せずターゲットへ合わせる
    if (!isInitialized_) {
        followPosition_ = targetPosition;
        isInitialized_ = true;
    }

    // 指数補間。フレームレートに依存せず、毎秒 followRate の割合で差が縮む
    float t = 1.0f - std::exp(-followRate_ * FpsCounter::GetGameDeltaTime());
    followPosition_ += (targetPosition - followPosition_) * t;

    // カメラの位置 = 追従している点 + (0, 距離×sin(俯角), -距離×cos(俯角))。距離は降下と寄りで変わる
    float pitch = pitchDeg_ * std::numbers::pi_v<float> / 180.0f;
    float distance = UpdateDistance();
    Vector3 offset = { 0.0f, distance * std::sin(pitch), -distance * std::cos(pitch) };

    // 固定角度。X回転の正は下向き
    camera_->transform_.rotate = { pitch, 0.0f, 0.0f };
    // 揺れはカメラの位置にだけ足し、追従の位置は変えない
    camera_->transform_.translate = followPosition_ + offset + UpdateShake();
    camera_->Update();
}
