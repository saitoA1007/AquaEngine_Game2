#include "pch.h"
#include "PhaseDirector.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cstdio>
using namespace GameEngine;

PhaseDirector::PhaseDirector(const std::vector<EnemyDefinition>& definitions) {
    // フェーズ表を読み込む（不正なら例外）
    table_ = PhaseTableIO::Load(PhaseTableIO::kPhaseTablePath, definitions);

    RegisterDebugParameters();

    // 1フェーズ目の始まりから、中ボスの待ち時間を数える
    StartBossWait();

#ifdef USE_IMGUI
    editor_ = std::make_unique<PhaseTableEditor>(PhaseTableIO::kPhaseTablePath, definitions);

    // 編集画面で反映（Apply、Save、Reload）されたら、今のフェーズにすぐ反映する
    editor_->SetApplyCallback([this](const PhaseTable& applied) {
        table_ = applied;
        NotifyRuleChanged();
        });
    editor_->SetJumpCallback([this](int32_t phase) { JumpToPhase(phase); });
#endif
}

void PhaseDirector::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kBossGroup = "Boss";

    debugParam_ = std::make_unique<DebugParameter>("Phase");

    // 中ボス
    debugParam_->Register("bossDelay", bossDelay_, 0, kBossGroup);

    debugParam_->Apply();
}

void PhaseDirector::Update() {
    debugParam_->ApplyIfDirty();

    // 止めている間（開始のワンクッション）は数えない
    if (isPaused_) {
        return;
    }

    // 中ボスを待っている間だけ数える。クリア後は出さない
    if (isCleared_ || bossState_ != BossState::kWaiting) {
        return;
    }

    // ゲームの時間で数える（ゲームオーバー中は止まる）
    bossTimer_ += FpsCounter::GetGameDeltaTime();
    if (bossTimer_ < bossDelay_) {
        return;
    }

    // 出せなかったときは待ったままにして、次のフレームにまた出す
    if (bossSpawnCallback_ && bossSpawnCallback_(GetCurrentRow().bossId)) {
        bossState_ = BossState::kAppeared;
    }
}

void PhaseDirector::DebugUpdate() {
#ifdef USE_IMGUI
    editor_->Draw(GetPhase(), activeEnemyCount_, MakeBossStatusText());
#endif
}

void PhaseDirector::OnBossDefeated() {
    // 中ボスが出ている間だけ受け付ける（飛び先で消した中ボスなどの通知を数えない）
    if (isCleared_ || bossState_ != BossState::kAppeared) {
        return;
    }

    // 最後のフェーズの中ボス（大ボス）を倒したらクリア
    int32_t maxPhase = static_cast<int32_t>(table_.phases.size());
    if (phase_ >= maxPhase) {
        isCleared_ = true;
        return;
    }

    // 次のフェーズへ進め、雑魚の出方を変えて、中ボスの待ち時間を数え直す
    ++phase_;
    NotifyRuleChanged();
    StartBossWait();
}

void PhaseDirector::JumpToPhase(int32_t phase) {
    // 出ている中ボスを消してから飛ぶ（中ボスが2体にならないように）
    if (bossRemoveCallback_) {
        bossRemoveCallback_();
    }

    int32_t maxPhase = static_cast<int32_t>(table_.phases.size());
    phase_ = std::clamp(phase, 1, maxPhase);
    isCleared_ = false;

    NotifyRuleChanged();
    StartBossWait();
}

void PhaseDirector::StartAtFinalBoss() {
    phase_ = GetPhaseCount();
    isCleared_ = false;

    // 待ち時間は終えたことにして、数え始めた最初の更新で大ボスを出す
    StartBossWait();
    bossTimer_ = bossDelay_;
}

void PhaseDirector::StartBossWait() {
    bossState_ = BossState::kWaiting;
    bossTimer_ = 0.0f;
}

void PhaseDirector::NotifyRuleChanged() {
    if (ruleChangedCallback_) {
        ruleChangedCallback_();
    }
}

#ifdef USE_IMGUI
std::string PhaseDirector::MakeBossStatusText() const {
    const std::string& bossId = GetCurrentRow().bossId;
    if (isCleared_) {
        return "boss: cleared";
    }
    if (bossState_ == BossState::kAppeared) {
        return "boss: appeared (" + bossId + ")";
    }

    // 待っている間は、出るまでの残り時間を出す
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.1f", (std::max)(bossDelay_ - bossTimer_, 0.0f));
    return "boss: waiting " + std::string(buffer) + "s (" + bossId + ")";
}
#endif
