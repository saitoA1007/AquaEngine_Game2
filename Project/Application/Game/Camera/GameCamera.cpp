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
    StartShake(shakeAmplitude_, shakeTime_);
}

void GameCamera::StartShake(float amplitude, float time) {
    // 揺れている途中に弱い揺れが来ても、強い揺れを打ち消さない
    float remaining = (shakeTimer_ > 0.0f) ? shakeAmplitudeNow_ * shakeTimer_ / (std::max)(shakeTimeNow_, 0.01f) : 0.0f;
    if (amplitude < remaining) {
        return;
    }
    shakeAmplitudeNow_ = (std::max)(amplitude, 0.0f);
    shakeTimeNow_ = (std::max)(time, 0.0f);
    shakeTimer_ = shakeTimeNow_;
}

void GameCamera::StartFocus(const Vector3& point, float distance, float time) {
    // 今見ている点と距離から移し始める（戻す途中でも、そこから移し直す）
    focusFromPoint_ = viewPoint_;
    focusFromDistance_ = viewDistance_;
    focusPoint_ = { point.x, 0.0f, point.z };
    focusDistance_ = distance;
    focusTime_ = (std::max)(time, 0.0f);
    focusTimer_ = 0.0f;
    focusState_ = FocusState::kMoving;
}

void GameCamera::StartFocusReturn(float time) {
    if (focusState_ == FocusState::kNone) {
        return;
    }
    focusFromPoint_ = viewPoint_;
    focusFromDistance_ = viewDistance_;
    focusTime_ = (std::max)(time, 0.0f);
    focusTimer_ = 0.0f;
    focusState_ = FocusState::kReturning;
}

float GameCamera::EaseInOut(float t) {
    float x = (std::clamp)(t, 0.0f, 1.0f);
    if (x < 0.5f) {
        return 4.0f * x * x * x;
    }
    float u = -2.0f * x + 2.0f;
    return 1.0f - u * u * u * 0.5f;
}

void GameCamera::UpdateFocus(float followDistance, Vector3& outPoint, float& outDistance) {
    // 移していないときは普段の追従
    if (focusState_ == FocusState::kNone) {
        outPoint = followPosition_;
        outDistance = followDistance;
        return;
    }

    // 世界が止まっていても動くよう、止まらない時間で進める
    focusTimer_ = (std::min)(focusTimer_ + FpsCounter::GetDeltaTime(), focusTime_);
    float t = EaseInOut((focusTime_ > 0.0f) ? focusTimer_ / focusTime_ : 1.0f);

    // 移す途中と止めている間は、移す先の点と距離へ近づける
    if (focusState_ == FocusState::kMoving) {
        outPoint = focusFromPoint_ + (focusPoint_ - focusFromPoint_) * t;
        outDistance = focusFromDistance_ + (focusDistance_ - focusFromDistance_) * t;
        return;
    }

    // 戻す途中は、追従している点（自機が動けば付いていく）と普段の距離へ近づける
    outPoint = focusFromPoint_ + (followPosition_ - focusFromPoint_) * t;
    outDistance = focusFromDistance_ + (followDistance - focusFromDistance_) * t;

    // 戻し終えたら普段の追従へ
    if (focusTimer_ >= focusTime_) {
        focusState_ = FocusState::kNone;
    }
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
    if (shakeTimer_ <= 0.0f && continuousShakeAmplitude_ <= 0.0f) {
        return { 0.0f, 0.0f, 0.0f };
    }

    // ヒットストップ中も揺れが見えるよう、止まらない時間で進める
    shakeTimer_ = (std::max)(shakeTimer_ - FpsCounter::GetDeltaTime(), 0.0f);

    // 残り時間の割合で弱め、続く揺れを足して、各軸を-1〜1の乱数で散らす
    float strength = shakeAmplitudeNow_ * shakeTimer_ / (std::max)(shakeTimeNow_, 0.01f) + continuousShakeAmplitude_;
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

    // 見る点と距離を決める。普段は追従している点を、降下と寄りで変わる距離から見る。大ボスの演出の間は見る点を移す
    Vector3 viewPoint = followPosition_;
    float distance = 0.0f;
    UpdateFocus(UpdateDistance(), viewPoint, distance);
    viewPoint_ = viewPoint;
    viewDistance_ = distance;

    // カメラの位置 = 見る点 + (0, 距離×sin(俯角), -距離×cos(俯角))
    float pitch = pitchDeg_ * std::numbers::pi_v<float> / 180.0f;
    Vector3 offset = { 0.0f, distance * std::sin(pitch), -distance * std::cos(pitch) };

    // 固定角度。X回転の正は下向き
    camera_->transform_.rotate = { pitch, 0.0f, 0.0f };
    // 揺れはカメラの位置にだけ足し、追従の位置は変えない
    camera_->transform_.translate = viewPoint + offset + UpdateShake();
    camera_->Update();
}
