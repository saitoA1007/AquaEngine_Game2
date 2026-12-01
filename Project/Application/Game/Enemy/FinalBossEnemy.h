#pragma once
#include "Application/Game/Enemy/Enemy.h"
#include "Application/Game/Enemy/BossAttacks.h"

/// <summary>
/// 大ボス（種類BossFinal）。型1「全方位」と型2「レーザー」を交互に使う。
/// 全方位で1回撃ったらレーザーの動きへ、レーザーを1回撃ち終えたら全方位の動きへ切り替える。出現したときは全方位から始める。
/// 凍ったらレーザーの予告・発射を取りやめ、解放されたら今の型の間隔を最初から数える。
/// </summary>
class FinalBossEnemy : public Enemy {
protected:
    /// <summary>
    /// 敵一覧の追加の値を両方の型へ読み、全方位から始める。
    /// </summary>
    void OnSpawn() override;

    /// <summary>
    /// レーザーの予告・発射を取りやめる。
    /// </summary>
    void OnFrozen() override;

    /// <summary>
    /// 今の型の間隔を最初から数える。
    /// </summary>
    void OnReleased() override;

    /// <summary>
    /// 今の型の動きと攻撃を進め、1回撃ち終えたらもう一方の型へ切り替える。
    /// </summary>
    void UpdateBehavior(const EnemyContext& context) override;

private:
    RadialBossAttack radialAttack_; // 全方位の動きと攻撃
    LaserBossAttack laserAttack_;   // レーザーの動きと攻撃
    bool isLaserTurn_ = false;      // 今がレーザーの番か（falseなら全方位の番）
};
