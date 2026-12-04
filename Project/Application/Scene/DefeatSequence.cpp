#include "pch.h"
#include "DefeatSequence.h"
using namespace GameEngine;

DefeatSequence::DefeatSequence() {
    RegisterDebugParameters();
}

void DefeatSequence::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("DefeatSequence");
    debugParam_->Register("slowScale", slowScale_, 0);
    debugParam_->Register("slowTime", slowTime_, 1);
    debugParam_->Register("freezeTime", freezeTime_, 2);
    debugParam_->Apply();
}

void DefeatSequence::Start() {
    state_ = State::kSlow;
    timer_ = 0.0f;
}

bool DefeatSequence::Update(float deltaTime) {
    debugParam_->ApplyIfDirty();

    // 始まっていない間と、終わった後は進めない
    if (state_ == State::kIdle || state_ == State::kFinished) {
        return false;
    }

    timer_ += deltaTime;

    // スローが終わったら凍り付きへ
    if (state_ == State::kSlow) {
        if (timer_ < slowTime_) {
            return false;
        }
        state_ = State::kFreeze;
        timer_ = 0.0f;
        return true;
    }

    // 凍り付きが終わったら終わりへ
    if (timer_ < freezeTime_) {
        return false;
    }
    state_ = State::kFinished;
    timer_ = 0.0f;
    return true;
}

float DefeatSequence::GetTimeScale() const {
    if (state_ == State::kSlow) {
        return slowScale_;
    }
    return 0.0f;
}
