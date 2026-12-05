#include "pch.h"
#include "BossVictorySequence.h"
#include <algorithm>
using namespace GameEngine;

BossVictorySequence::BossVictorySequence() {
    RegisterDebugParameters();
}

void BossVictorySequence::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kTimeGroup = "Time";
    const std::string kCameraGroup = "Camera";
    const std::string kCrackGroup = "Crack";
    const std::string kShatterGroup = "Shatter";

    debugParam_ = std::make_unique<DebugParameter>("BossVictorySequence");

    // 時間
    debugParam_->Register("slowScale", slowScale_, 0, kTimeGroup);
    debugParam_->Register("zoomTime", zoomTime_, 1, kTimeGroup);
    debugParam_->Register("crackInterval", crackInterval_, 2, kTimeGroup);
    debugParam_->Register("shatterSlowTime", shatterSlowTime_, 3, kTimeGroup);
    debugParam_->Register("returnTime", returnTime_, 4, kTimeGroup);
    debugParam_->Register("clearDelay", clearDelay_, 5, kTimeGroup);

    // カメラ
    debugParam_->Register("zoomDistance", zoomDistance_, 0, kCameraGroup);

    // ひび
    debugParam_->Register("crackGrowth", crackGrowth_, 0, kCrackGroup);
    debugParam_->Register("crackFlashTime", crackFlashTime_, 1, kCrackGroup);
    debugParam_->Register("crackShardRadius", crackShardRadius_, 2, kCrackGroup);
    debugParam_->Register("crackShakeAmplitude", crackShakeAmplitude_, 3, kCrackGroup);
    debugParam_->Register("crackShakeTime", crackShakeTime_, 4, kCrackGroup);

    // 砕ける
    debugParam_->Register("shatterRadiusScale", shatterRadiusScale_, 0, kShatterGroup);
    debugParam_->Register("shatterShakeAmplitude", shatterShakeAmplitude_, 1, kShatterGroup);
    debugParam_->Register("shatterShakeTime", shatterShakeTime_, 2, kShatterGroup);

    debugParam_->Apply();
}

void BossVictorySequence::Start() {
    crackCount_ = 0;
    Enter(State::kZoom);
}

void BossVictorySequence::Abort() {
    if (!IsActive()) {
        return;
    }
    Enter(State::kFinished);
}

void BossVictorySequence::Enter(State state) {
    state_ = state;
    timer_ = 0.0f;
}

bool BossVictorySequence::Update(float deltaTime) {
    debugParam_->ApplyIfDirty();

    // 始まっていない間と、終わった後は進めない
    if (!IsActive()) {
        return false;
    }

    timer_ += deltaTime;

    // 今の状態の長さが過ぎたら、次の状態へ（1フレームに1つだけ進める）
    switch (state_) {
    case State::kZoom:
        // 寄り切ったら、1回目のひび
        if (timer_ < zoomTime_) {
            return false;
        }
        Enter(State::kCrack);
        crackCount_ = 1;
        return true;
    case State::kCrack:
        if (timer_ < crackInterval_) {
            return false;
        }
        timer_ = 0.0f;

        // 3回目のひびの次は砕ける
        if (crackCount_ >= kMaxCrackCount) {
            Enter(State::kShatter);
            return true;
        }
        ++crackCount_;
        return true;
    case State::kShatter:
        if (timer_ < shatterSlowTime_) {
            return false;
        }
        Enter(State::kPullBack);
        return true;
    case State::kPullBack:
        if (timer_ < clearDelay_) {
            return false;
        }
        Enter(State::kFinished);
        return true;
    default:
        return false;
    }
}

float BossVictorySequence::GetTimeScale() const {
    if (state_ == State::kZoom || state_ == State::kCrack || state_ == State::kShatter) {
        return slowScale_;
    }
    return 1.0f;
}

float BossVictorySequence::GetCrackStrength(int32_t crackCount) const {
    int32_t step = (std::max)(crackCount - 1, 0);
    return 1.0f + crackGrowth_ * static_cast<float>(step);
}
