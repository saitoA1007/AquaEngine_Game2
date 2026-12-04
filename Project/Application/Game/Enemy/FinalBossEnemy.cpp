#include "pch.h"
#include "FinalBossEnemy.h"
#include <algorithm>

void FinalBossEnemy::OnSpawn() {
    radialAttack_.Load(*definition_);
    laserAttack_.Load(*definition_, GetSerial());
    spiralAttack_.Load(*definition_);
    sweepAttack_.Load(*definition_, GetSerial());
    chargeAttack_.Load(*definition_, GetSerial());
    LoadSettings();

    // 出現ごとに同じシードで初期化し、リトライでも同じ順で選ぶ
    random_.seed(kRandomSeed);

    // 出現の直後は休みを挟まず全方位から始める。全方位を使わない設定なら抽選する
    isResting_ = false;
    restTimer_ = 0.0f;
    currentAttack_ = AttackKind::kRadial;
    if (weights_[static_cast<size_t>(AttackKind::kRadial)] > 0.0f) {
        StartAttack(AttackKind::kRadial);
        return;
    }
    StartAttack(ChooseAttack());
}

void FinalBossEnemy::OnFrozen() {
    ResetCurrentAttack();
}

void FinalBossEnemy::OnReleased() {
    StartRest();
}

void FinalBossEnemy::UpdateBehavior(const EnemyContext& context) {
    if (isResting_) {
        UpdateRest(context);
        return;
    }

    // 1回の攻撃が終わったら休みへ
    if (UpdateAttack(context)) {
        StartRest();
    }
}

void FinalBossEnemy::LoadSettings() {
    const std::map<std::string, float>& extras = definition_->extras;
    attackRest_ = (std::max)(extras.at("attackRest"), 0.0f);
    weights_[static_cast<size_t>(AttackKind::kRadial)] = extras.at("weightRadial");
    weights_[static_cast<size_t>(AttackKind::kLaser)] = extras.at("weightLaser");
    weights_[static_cast<size_t>(AttackKind::kSpiral)] = extras.at("weightSpiral");
    weights_[static_cast<size_t>(AttackKind::kSweep)] = extras.at("weightSweep");
    weights_[static_cast<size_t>(AttackKind::kCharge)] = extras.at("weightCharge");
}

void FinalBossEnemy::StartAttack(AttackKind kind) {
    isResting_ = false;
    currentAttack_ = kind;
    ResetCurrentAttack();
}

void FinalBossEnemy::StartRest() {
    ResetCurrentAttack();
    isResting_ = true;
    restTimer_ = 0.0f;
}

FinalBossEnemy::AttackKind FinalBossEnemy::ChooseAttack() {
    // 直前と同じ攻撃を除いた、正の重みの合計
    float total = 0.0f;
    for (size_t i = 0; i < kAttackKindCount; ++i) {
        if (static_cast<AttackKind>(i) == currentAttack_) {
            continue;
        }
        total += (std::max)(weights_[i], 0.0f);
    }

    // ほかに選べる攻撃がなければ（正の重みが直前の攻撃だけなら）、それを続ける
    if (total <= 0.0f) {
        return currentAttack_;
    }

    // 合計の中の位置を引いて、その位置を含む攻撃を選ぶ
    std::uniform_real_distribution<float> distribution(0.0f, total);
    float pick = distribution(random_);
    AttackKind chosen = currentAttack_;
    for (size_t i = 0; i < kAttackKindCount; ++i) {
        float weight = (std::max)(weights_[i], 0.0f);
        if (static_cast<AttackKind>(i) == currentAttack_ || weight <= 0.0f) {
            continue;
        }
        // 浮動小数の誤差で最後まで届かないときのため、最後に見た候補を残しておく
        chosen = static_cast<AttackKind>(i);
        if (pick < weight) {
            break;
        }
        pick -= weight;
    }
    return chosen;
}

void FinalBossEnemy::UpdateRest(const EnemyContext& context) {
    // 自機へゆっくり迫る（全方位と同じ迫り方。撃たない）
    Vector3 toPlayer = { 0.0f, 0.0f, 1.0f };
    RadialBossAttack::Approach(context, *definition_, position_, moveDirection_, toPlayer);

    // 休みが終わったら、次の攻撃を抽選して始める
    restTimer_ += context.deltaTime;
    if (restTimer_ < attackRest_) {
        return;
    }
    StartAttack(ChooseAttack());
}

bool FinalBossEnemy::UpdateAttack(const EnemyContext& context) {
    switch (currentAttack_) {
    case AttackKind::kRadial:
        return radialAttack_.Update(context, *definition_, position_, moveDirection_);
    case AttackKind::kLaser: {
        bool isFinished = laserAttack_.Update(context, *definition_, position_, moveDirection_);
        if (laserAttack_.IsAiming()) {
            SetFacingYaw(laserAttack_.GetAimYaw());
        }
        return isFinished;
    }
    case AttackKind::kSpiral: {
        bool isFinished = spiralAttack_.Update(context, *definition_, position_, moveDirection_);
        if (spiralAttack_.IsAiming()) {
            SetFacingYaw(spiralAttack_.GetAimYaw());
        }
        return isFinished;
    }
    case AttackKind::kSweep: {
        bool isFinished = sweepAttack_.Update(context, position_, moveDirection_);
        if (sweepAttack_.IsAiming()) {
            SetFacingYaw(sweepAttack_.GetAimYaw());
        }
        return isFinished;
    }
    case AttackKind::kCharge: {
        bool isFinished = chargeAttack_.Update(context, *definition_, position_, moveDirection_);
        if (chargeAttack_.IsAiming()) {
            SetFacingYaw(chargeAttack_.GetAimYaw());
        }
        return isFinished;
    }
    default:
        return true;
    }
}

void FinalBossEnemy::ResetCurrentAttack() {
    switch (currentAttack_) {
    case AttackKind::kRadial:
        radialAttack_.Reset();
        break;
    case AttackKind::kLaser:
        laserAttack_.Reset();
        break;
    case AttackKind::kSpiral:
        spiralAttack_.Reset();
        break;
    case AttackKind::kSweep:
        sweepAttack_.Reset();
        break;
    case AttackKind::kCharge:
        chargeAttack_.Reset();
        break;
    default:
        break;
    }
}
