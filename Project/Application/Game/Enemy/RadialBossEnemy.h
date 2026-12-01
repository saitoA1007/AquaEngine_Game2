#pragma once
#include "Application/Game/Enemy/Enemy.h"
#include "Application/Game/Enemy/BossAttacks.h"

/// <summary>
/// 型1「全方位」の中ボス（種類BossRadial）。自機へゆっくり迫り、間隔ごとに全方位へ均等に炎の弾を撃つ。
/// 凍っている間は撃たず（UpdateBehaviorが呼ばれない）、出現時と解放時は発射の間隔を最初から数える。
/// </summary>
class RadialBossEnemy : public Enemy {
protected:
    /// <summary>
    /// 敵一覧の追加の値を読み、発射の間隔を最初から数える。
    /// </summary>
    void OnSpawn() override;

    /// <summary>
    /// 発射の間隔を最初から数える。
    /// </summary>
    void OnReleased() override;

    /// <summary>
    /// 自機へ迫り、間隔が来たら全方位へ撃つ。
    /// </summary>
    void UpdateBehavior(const EnemyContext& context) override;

private:
    RadialBossAttack attack_; // 全方位の動きと攻撃
};
