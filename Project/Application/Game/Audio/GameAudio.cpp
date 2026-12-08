#include "pch.h"
#include "GameAudio.h"
#include "AudioManager.h"
#include "FPSCounter.h"
#include "LogManager.h"
#include <algorithm>
#include <filesystem>
#include <string>
using namespace GameEngine;

GameAudio::GameAudio() {
    LoadSounds();
    RegisterDebugParameters();

    // グループは同じ名前なら音量の更新だけになるため、シーンごとに登録してよい。
    // 前のシーンで小さくした曲の音量は、StartBgmで戻す
    AudioManager& audio = AudioManager::GetInstance();
    if (!audio.HasGroup(kBgmGroup)) {
        audio.RegisterGroup(kBgmGroup, bgmGroupVolume_);
    }
    audio.RegisterGroup(kSeGroup, seGroupVolume_);
}

void GameAudio::RegisterDebugParameters() {
    const std::string kGroupVolumeGroup = "GroupVolume";
    const std::string kEffectVolumeGroup = "SeVolume";
    const std::string kTrackVolumeGroup = "BgmVolume";
    const std::string kBgmFadeGroup = "BgmFade";
    const std::string kShatterGroup = "Shatter";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // グループの音量
    debugParam_->Register("bgm", bgmGroupVolume_, 0, kGroupVolumeGroup);
    debugParam_->Register("se", seGroupVolume_, 1, kGroupVolumeGroup);

    // 音ごとの音量（キーはファイル名）
    for (size_t i = 0; i < kEffectCount; ++i) {
        debugParam_->Register(kEffectNames[i], effectVolumes_[i], static_cast<int>(i), kEffectVolumeGroup);
    }
    for (size_t i = 0; i < kTrackCount; ++i) {
        debugParam_->Register(kTrackNames[i], trackVolumes_[i], static_cast<int>(i), kTrackVolumeGroup);
    }

    // 曲の小ささと時間
    debugParam_->Register("pauseRatio", pauseBgmRatio_, 0, kBgmFadeGroup);
    debugParam_->Register("endingRatio", endingBgmRatio_, 1, kBgmFadeGroup);
    debugParam_->Register("pauseFadeTime", pauseFadeTime_, 2, kBgmFadeGroup);
    debugParam_->Register("endingFadeTime", endingFadeTime_, 3, kBgmFadeGroup);

    // 割れる音の間引き
    debugParam_->Register("interval", shatterInterval_, 0, kShatterGroup);

    debugParam_->Apply();
}

void GameAudio::LoadSounds() {
    for (size_t i = 0; i < kEffectCount; ++i) {
        effectHandles_[i] = FindSound(kEffectFolder, kEffectNames[i]);
    }
    for (size_t i = 0; i < kTrackCount; ++i) {
        trackHandles_[i] = FindSound(kTrackFolder, kTrackNames[i]);
    }
}

std::optional<uint32_t> GameAudio::FindSound(const char* folder, const char* fileName) {
    std::string path = std::string(kSoundDirectory) + folder + "/" + fileName;
    if (!std::filesystem::exists(path)) {
        LogManager::GetInstance().Log("Sound file not found: " + path);
        return std::nullopt;
    }
    return AudioManager::GetInstance().GetHandleByName(fileName);
}

void GameAudio::Update() {
    debugParam_->ApplyIfDirty();

    // ゲームの世界が止まっていても進むよう、止まらない時間を使う
    float deltaTime = FpsCounter::GetDeltaTime();
    shatterWaitTimer_ = (std::max)(shatterWaitTimer_ - deltaTime, 0.0f);
    UpdateBgmRatio(deltaTime);
    ApplyGroupVolumes();
}

void GameAudio::StartBgm(BgmTrack track) {
    AudioManager& audio = AudioManager::GetInstance();

    // 前のシーンの曲が鳴ったままなので、先に全ての曲を止める
    for (const std::optional<uint32_t>& handle : trackHandles_) {
        if (handle) {
            audio.Stop(*handle);
        }
    }

    // 小さくした音量が残らないよう、普通の大きさへ戻してから鳴らす
    bgmState_ = BgmState::kNormal;
    bgmRatio_ = 1.0f;
    fadeStartRatio_ = 1.0f;
    fadeDuration_ = 0.0f;
    fadeTimer_ = 0.0f;
    shatterWaitTimer_ = 0.0f;
    ApplyGroupVolumes();

    // 曲ごとの音量は鳴り始めに決まる（鳴っている間は変えられない）
    size_t index = static_cast<size_t>(track);
    if (trackHandles_[index]) {
        audio.Play(*trackHandles_[index], trackVolumes_[index], true, kBgmGroup);
    }
}

void GameAudio::LowerBgmForPause() {
    ChangeBgmState(BgmState::kPaused, pauseFadeTime_);
}

void GameAudio::RestoreBgm() {
    ChangeBgmState(BgmState::kNormal, pauseFadeTime_);
}

void GameAudio::LowerBgmForEnding() {
    // 撃破の演出の途中でゲームオーバーになったときなど、小さくし始めた後はそのまま続ける
    if (bgmState_ == BgmState::kEnding) {
        return;
    }
    ChangeBgmState(BgmState::kEnding, endingFadeTime_);
}

void GameAudio::FadeOutBgm(float time) {
    ChangeBgmState(BgmState::kSilent, time);
}

void GameAudio::ChangeBgmState(BgmState state, float time) {
    bgmState_ = state;
    fadeStartRatio_ = bgmRatio_;
    fadeDuration_ = (std::max)(time, 0.0f);
    fadeTimer_ = 0.0f;
}

float GameAudio::GetBgmTargetRatio() const {
    switch (bgmState_) {
    case BgmState::kPaused:
        return pauseBgmRatio_;
    case BgmState::kEnding:
        return endingBgmRatio_;
    case BgmState::kSilent:
        return 0.0f;
    default:
        return 1.0f;
    }
}

void GameAudio::UpdateBgmRatio(float deltaTime) {
    fadeTimer_ = (std::min)(fadeTimer_ + deltaTime, fadeDuration_);
    float progress = (fadeDuration_ > 0.0f) ? fadeTimer_ / fadeDuration_ : 1.0f;
    bgmRatio_ = fadeStartRatio_ + (GetBgmTargetRatio() - fadeStartRatio_) * progress;
}

void GameAudio::ApplyGroupVolumes() const {
    AudioManager& audio = AudioManager::GetInstance();
    audio.SetGroupVolume(kBgmGroup, bgmGroupVolume_ * bgmRatio_);
    audio.SetGroupVolume(kSeGroup, seGroupVolume_);
}

void GameAudio::PlaySe(SoundEffect effect) {
    size_t index = static_cast<size_t>(effect);
    if (!effectHandles_[index]) {
        return;
    }
    AudioManager::GetInstance().Play(*effectHandles_[index], effectVolumes_[index], false, kSeGroup);
}

void GameAudio::PlayShatter() {
    // 同じ瞬間に何体割れても、重ねて大きくならないように間引く
    if (shatterWaitTimer_ > 0.0f) {
        return;
    }
    shatterWaitTimer_ = shatterInterval_;
    PlaySe(SoundEffect::kShatter);
}
