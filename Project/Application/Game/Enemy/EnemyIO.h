#pragma once
#include <cstdint>
#include "Vector3.h"
#include "Application/Game/Enemy/Enemy.h"

/// <summary>
/// 敵が毎フレーム読むプレイヤーの情報。GameSceneが作り、EnemyManagerは保持しない。
/// </summary>
struct EnemyInput {
    Vector3 playerPosition = { 0.0f, 0.0f, 0.0f }; // プレイヤーのワールド位置
    float playerRadius = 0.5f;                     // プレイヤーの半径
    float fieldRadius = 0.0f;                      // フィールドの半径（中心は原点）
};

/// <summary>
/// 敵の更新結果。GameSceneが受け取り、Playerへ反映する。
/// </summary>
struct EnemyOutput {
    int32_t damage = 0;                      // プレイヤーが受けるダメージ（0なら被弾なし）
    Vector3 pushback = { 0.0f, 0.0f, 0.0f }; // プレイヤーを押し戻す量（凍った敵との重なり分）
    BossAttackSignal attackSignal;           // このフレームの中ボス・大ボスの攻撃の知らせ（予告と撃ち始めの音に使う）
};

/// <summary>
/// 敵への参照。プールの個体は再利用されるため、ポインタと出現ごとの連番を組にして、同じ敵かを確かめられるようにする。
/// 有効かどうかはEnemyManagerが判定する。
/// </summary>
struct EnemyTarget {
    Enemy* enemy = nullptr; // 敵の個体（EnemyManagerが所有する）
    uint32_t serial = 0;    // 取得時の出現ごとの連番
};

/// <summary>
/// 自機の弾を敵へ当てた結果。
/// </summary>
enum class ShotHitResult {
    kNone,      // 標的がもういない
    kFrozen,    // 凍らせた
    kShattered, // 凍った敵を割って撃破した
    kDeflected, // 凍っていない中ボスに自機の弾（段数0）が当たり、弾かれた
    kIceProgressed, // 凍っていない中ボスに分裂弾が当たり、凍りが進んだ（まだ凍っていない）
};

/// <summary>
/// 敵を撃破したときの通知内容。EnemyManagerが作り、コールバックで渡す。
/// </summary>
struct EnemyDefeatInfo {
    Vector3 position = { 0.0f, 0.0f, 0.0f }; // 撃破した位置（XZを使う）
    bool isBoss = false;                     // 中ボス（種類がBoss…）を倒したか
    bool isFinalBoss = false;                // 大ボス（種類がBossFinal）を倒したか（倒した大ボスは消さずに残す。C9）
    uint32_t chainId = 0;                   // 連鎖数の数え上げに使うID（発射元の自機の弾のID。分裂弾は受け継ぐ）
};
