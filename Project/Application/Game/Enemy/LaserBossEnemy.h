#pragma once
#include "Application/Game/Enemy/Enemy.h"
#include "Application/Game/Enemy/BossAttacks.h"

/// <summary>
/// 型2「レーザー」の中ボス（種類BossLaser）。自機から距離を保って周りを回り、間隔ごとに止まって予告を出してからレーザーを撃つ。
/// 凍ったら予告・発射を取りやめる（凍っている間はUpdateBehaviorが呼ばれず、レーザーも出さないので消える）。
/// </summary>
class LaserBossEnemy : public Enemy {
protected:
    /// <summary>
    /// 敵一覧の追加の値を読み、回りながら攻撃の間隔を最初から数える。
    /// </summary>
    void OnSpawn() override;

    /// <summary>
    /// 予告・発射を取りやめる。
    /// </summary>
    void OnFrozen() override;

    /// <summary>
    /// 攻撃の間隔を最初から数える。
    /// </summary>
    void OnReleased() override;

    /// <summary>
    /// 回る・予告・発射を進め、予告と発射の間は本体をレーザーの向きへ向ける。
    /// </summary>
    void UpdateBehavior(const EnemyContext& context) override;

private:
    LaserBossAttack attack_; // レーザーの動きと攻撃
};
