#include "pch.h"
#include "BossIntroSequence.h"
#include <algorithm>
using namespace GameEngine;

BossIntroSequence::BossIntroSequence() {
    RegisterDebugParameters();
}

void BossIntroSequence::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kTimeGroup = "Time";
    const std::string kCameraGroup = "Camera";
    const std::string kRiseGroup = "Rise";
    const std::string kShakeGroup = "Shake";

    debugParam_ = std::make_unique<DebugParameter>("BossIntroSequence");

    // 時間
    debugParam_->Register("focusTime", focusTime_, 0, kTimeGroup);
    debugParam_->Register("riseTime", riseTime_, 1, kTimeGroup);
    debugParam_->Register("burstHoldTime", burstHoldTime_, 2, kTimeGroup);
    debugParam_->Register("returnTime", returnTime_, 3, kTimeGroup);

    // カメラ
    debugParam_->Register("focusDistance", focusDistance_, 0, kCameraGroup);

    // 昇る見た目
    debugParam_->Register("riseDepth", riseDepth_, 0, kRiseGroup);
    debugParam_->Register("riseOvershoot", riseOvershoot_, 1, kRiseGroup);

    // 揺れ
    debugParam_->Register("riseShakeAmplitude", riseShakeAmplitude_, 0, kShakeGroup);
    debugParam_->Register("burstShakeAmplitude", burstShakeAmplitude_, 1, kShakeGroup);
    debugParam_->Register("burstShakeTime", burstShakeTime_, 2, kShakeGroup);

    debugParam_->Apply();
}

void BossIntroSequence::Start() {
    Enter(State::kFocus);
}

void BossIntroSequence::Enter(State state) {
    state_ = state;
    timer_ = 0.0f;
}

bool BossIntroSequence::Update(float deltaTime) {
    debugParam_->ApplyIfDirty();

    // 始まっていない間と、終わった後は進めない
    if (!IsActive()) {
        return false;
    }

    timer_ += deltaTime;

    // 今の状態の長さが過ぎたら、次の状態へ（1フレームに1つだけ進める）
    switch (state_) {
    case State::kFocus:
        if (timer_ < focusTime_) {
            return false;
        }
        Enter(State::kRise);
        return true;
    case State::kRise:
        if (timer_ < riseTime_) {
            return false;
        }
        Enter(State::kBurst);
        return true;
    case State::kBurst:
        if (timer_ < burstHoldTime_) {
            return false;
        }
        Enter(State::kReturn);
        return true;
    case State::kReturn:
        if (timer_ < returnTime_) {
            return false;
        }
        Enter(State::kFinished);
        return true;
    default:
        return false;
    }
}

float BossIntroSequence::GetRiseProgress() const {
    // 寄る間はまだ昇らない
    if (state_ == State::kFocus) {
        return 0.0f;
    }
    if (state_ == State::kRise) {
        return (std::min)(timer_ / (std::max)(riseTime_, 0.01f), 1.0f);
    }
    return 1.0f;
}

float BossIntroSequence::GetRiseHeight() const {
    // 速く昇り始めてゆっくり止まる（ease out cubic）
    float u = 1.0f - GetRiseProgress();
    float eased = 1.0f - u * u * u;
    return -riseDepth_ * (1.0f - eased);
}

float BossIntroSequence::GetRiseScale() const {
    // 1を越えてから1へ戻る（ease out back）。弾みの強さはriseOvershoot
    float t = GetRiseProgress();
    float c1 = (std::max)(riseOvershoot_, 0.0f);
    float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return (std::max)(1.0f + c3 * u * u * u + c1 * u * u, 0.0f);
}
