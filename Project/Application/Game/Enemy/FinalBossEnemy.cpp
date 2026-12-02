#include "pch.h"
#include "FinalBossEnemy.h"

void FinalBossEnemy::OnSpawn() {
    radialAttack_.Load(*definition_);
    laserAttack_.Load(*definition_, GetSerial());
    radialAttack_.Reset();
    laserAttack_.Reset();
    isLaserTurn_ = false;
}

void FinalBossEnemy::OnFrozen() {
    laserAttack_.Reset();
}

void FinalBossEnemy::OnReleased() {
    radialAttack_.Reset();
    laserAttack_.Reset();
}

void FinalBossEnemy::UpdateBehavior(const EnemyContext& context) {
    // 全方位の番: 1回撃ったらレーザーの番へ
    if (!isLaserTurn_) {
        if (radialAttack_.Update(context, *definition_, position_, moveDirection_)) {
            isLaserTurn_ = true;
            laserAttack_.Reset();
        }
        return;
    }

    // レーザーの番: 予告と発射の間は本体をレーザーの向きへ向け、撃ち終えたら全方位の番へ
    bool isFinished = laserAttack_.Update(context, *definition_, position_, moveDirection_);
    if (laserAttack_.IsAiming()) {
        SetFacingYaw(laserAttack_.GetAimYaw());
    }
    if (isFinished) {
        isLaserTurn_ = false;
        radialAttack_.Reset();
    }
}
