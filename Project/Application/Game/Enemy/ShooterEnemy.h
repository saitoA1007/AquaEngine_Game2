#pragma once
#include "Application/Game/Enemy/Enemy.h"

/// <summary>
/// 射撃の敵。自機との距離を保つように遅く動き、移動中も一定の間隔で自機へ単発の弾を撃つ。本体は自機へ向ける。
/// 間隔・弾の速さ・射程・弾のダメージ・保つ距離は、敵一覧の追加の値（extras）で種類ごとに決める。
/// 凍っている間は撃たず（UpdateBehaviorが呼ばれない）、出現時と解放時は発射の間隔を最初から数える。
/// </summary>
class ShooterEnemy : public Enemy {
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
    /// 距離を保つように動き、本体を自機へ向け、間隔が来たら弾を撃つ。
    /// </summary>
    void UpdateBehavior(const EnemyContext& context) override;

private:
    /// <summary>
    /// 自機との距離が保つ距離より遠ければ近づき、近ければ離れる。保つ距離を越えては進まない。
    /// </summary>
    /// <param name="toPlayer">自機への向き（XZ、長さ1）</param>
    /// <param name="distance">自機との距離</param>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Move(const Vector3& toPlayer, float distance, float deltaTime);

    /// <summary>
    /// 発射の間隔を数え、間隔が来たら自機へ弾を1発撃つ。弾が満杯で撃てなくても、間隔は最初から数え直す。
    /// </summary>
    /// <param name="toPlayer">自機への向き（XZ、長さ1）</param>
    /// <param name="context">フレームごとの値（弾を撃つ先を含む）</param>
    void UpdateFire(const Vector3& toPlayer, const EnemyContext& context);

private:
    // 種類ごとの値（出現時に敵一覧の追加の値から読む）
    float fireInterval_ = 2.0f;    // 発射の間隔（秒）
    float bulletSpeed_ = 6.0f;     // 弾の速さ（ワールド単位/秒）
    float bulletRange_ = 16.0f;    // 弾の射程（ワールド単位）
    int32_t shotDamage_ = 1;       // 弾のダメージ
    float keepDistance_ = 10.0f;   // 自機と保つ距離（ワールド単位）

    // 定数
    static constexpr float kMinFireInterval = 0.05f; // 発射の間隔の下限（毎フレーム撃たないため）

    // 状態
    float fireTimer_ = 0.0f;       // 前に撃ってから（または出現・解放から）の経過時間（秒）
};
