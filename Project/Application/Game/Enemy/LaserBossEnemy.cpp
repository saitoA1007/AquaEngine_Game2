#include "pch.h"
#include "LaserBossEnemy.h"

void LaserBossEnemy::OnSpawn() {
    attack_.Load(*definition_, GetSerial());
    attack_.Reset();
}

void LaserBossEnemy::OnFrozen() {
    attack_.Reset();
}

void LaserBossEnemy::OnReleased() {
    attack_.Reset();
}

void LaserBossEnemy::UpdateBehavior(const EnemyContext& context) {
    attack_.Update(context, *definition_, position_, moveDirection_);

    // 予告と発射の間は、本体をレーザーの向きへ向ける
    if (attack_.IsAiming()) {
        SetFacingYaw(attack_.GetAimYaw());
    }
}
