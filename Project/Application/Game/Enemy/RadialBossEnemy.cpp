#include "pch.h"
#include "RadialBossEnemy.h"

void RadialBossEnemy::OnSpawn() {
    attack_.Load(*definition_);
    attack_.Reset();
}

void RadialBossEnemy::OnReleased() {
    // 解放されたら、撃ち始めるまで間隔をまるごと待つ
    attack_.Reset();
}

void RadialBossEnemy::UpdateBehavior(const EnemyContext& context) {
    attack_.Update(context, *definition_, position_, moveDirection_);
}
