#include "pch.h"
#include "PadVibration.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
using namespace GameEngine;

PadVibration::PadVibration(InputCommand* inputCommand) : inputCommand_(inputCommand) {
    RegisterDebugParameters();
}

PadVibration::~PadVibration() {
    Stop();
}

void PadVibration::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("PadVibration");
    debugParam_->Register("isEnabled", isEnabled_, 0);
    debugParam_->Register("hitStrength", hitStrength_, 3);
    debugParam_->Register("hitTime", hitTime_, 5);
    debugParam_->Register("damageStrength", damageStrength_, 6);
    debugParam_->Register("damageTime", damageTime_, 7);
    debugParam_->Register("splitStrength", splitStrength_, 8);
    debugParam_->Register("splitTime", splitTime_, 9);
    debugParam_->Register("splitInterval", splitInterval_, 10);
    debugParam_->Register("impactStrength", impactStrength_, 11);
    debugParam_->Register("impactTime", impactTime_, 12);
    debugParam_->Apply();
}

void PadVibration::PlaySplit() {
    // 最低間隔が空いていなければ鳴らさない（連鎖で分裂が続いても鳴りっぱなしにしない）
    if (splitIntervalTimer_ > 0.0f) {
        return;
    }

    splitTimer_ = splitTime_;
    splitIntervalTimer_ = splitInterval_;
}

void PadVibration::Update() {
    debugParam_->ApplyIfDirty();

    // 短い振動の残り時間を進める
    float deltaTime = FpsCounter::GetGameDeltaTime();
    hitTimer_ = (std::max)(hitTimer_ - deltaTime, 0.0f);
    damageTimer_ = (std::max)(damageTimer_ - deltaTime, 0.0f);
    splitTimer_ = (std::max)(splitTimer_ - deltaTime, 0.0f);
    splitIntervalTimer_ = (std::max)(splitIntervalTimer_ - deltaTime, 0.0f);

    // 大ボスの演出の振動は、世界が止まっている間も止まるよう、止まらない時間で進める
    impactTimer_ = (std::max)(impactTimer_ - FpsCounter::GetDeltaTime(), 0.0f);

    // 無効のときは何も出さない
    if (!isEnabled_) {
        Apply(0.0f);
        return;
    }

    // 続いている振動のうち、一番強いものを出す
    float strength = 0.0f;
    if (hitTimer_ > 0.0f) {
        strength = (std::max)(strength, hitStrength_);
    }
    if (damageTimer_ > 0.0f) {
        strength = (std::max)(strength, damageStrength_);
    }
    if (splitTimer_ > 0.0f) {
        strength = (std::max)(strength, splitStrength_);
    }
    if (impactTimer_ > 0.0f) {
        strength = (std::max)(strength, impactStrength_);
    }
    Apply(strength);
}

void PadVibration::Stop() {
    hitTimer_ = 0.0f;
    damageTimer_ = 0.0f;
    splitTimer_ = 0.0f;
    splitIntervalTimer_ = 0.0f;
    impactTimer_ = 0.0f;
    Apply(0.0f);
}

void PadVibration::Apply(float strength) {
    // 値が変わっていなければ送らない（エンジンの振動は次に呼ぶまで続くため）
    if (std::abs(strength - lastStrength_) < 0.0001f) {
        return;
    }

    lastStrength_ = strength;
    inputCommand_->PlayPadVibration(strength, strength);
}
