#pragma once
#include <array>
#include <cstdint>
#include <random>
#include "Application/Game/Enemy/Enemy.h"
#include "Application/Game/Enemy/BossAttacks.h"

/// <summary>
/// 大ボス（種類BossFinal）。5種の攻撃（全方位、レーザー扇、渦巻き弾、回転レーザー、突進）を重みつきの抽選で選んで使う。
/// 流れ: 休み（attackRest秒、自機へゆっくり迫る。撃たない）→ 抽選（重み0は選ばない。直前と同じ攻撃は除く）→ 攻撃（1回終わったら休みへ）。
/// 出現の直後は休みを挟まず全方位から始める（全方位の重みが0なら抽選）。凍ったら今の攻撃を取りやめ、解放されたら休みから。
/// 乱数はシード固定（出現ごとに同じシードで初期化し、リトライでも同じ順になる）。凍った雑魚の壁はすり抜ける（EnemyManagerが種類で見分ける）。
/// </summary>
class FinalBossEnemy : public Enemy {
protected:
    /// <summary>
    /// 敵一覧の追加の値を5種の攻撃と休み・重みへ読み、乱数を初期化して全方位から始める。
    /// </summary>
    void OnSpawn() override;

    /// <summary>
    /// 今の攻撃を取りやめる。
    /// </summary>
    void OnFrozen() override;

    /// <summary>
    /// 休みから始め直す。
    /// </summary>
    void OnReleased() override;

    /// <summary>
    /// 休みか今の攻撃を進める。休みが終わったら次の攻撃を抽選し、攻撃が1回終わったら休みへ戻る。
    /// </summary>
    void UpdateBehavior(const EnemyContext& context) override;

private:
    // 攻撃の種類（並びは重みの配列の並びと同じ）
    enum class AttackKind {
        kRadial, // 全方位
        kLaser,  // レーザー扇
        kSpiral, // 渦巻き弾
        kSweep,  // 回転レーザー
        kCharge, // 突進
        kCount,  // 種類の数
    };

    // 種類の数（重みの配列の大きさ）
    static constexpr size_t kAttackKindCount = static_cast<size_t>(AttackKind::kCount);

    /// <summary>
    /// 休みの時間と5種の重みを敵一覧の行から読む。
    /// </summary>
    void LoadSettings();

    /// <summary>
    /// 攻撃を最初の状態から始める。
    /// </summary>
    /// <param name="kind">始める攻撃</param>
    void StartAttack(AttackKind kind);

    /// <summary>
    /// 休みに入る。今の攻撃は取りやめる。
    /// </summary>
    void StartRest();

    /// <summary>
    /// 重みで次の攻撃を選ぶ。重み0以下は選ばない。直前と同じ攻撃は除く（正の重みがそれ1つだけなら、それを続ける）。
    /// </summary>
    /// <returns>選んだ攻撃</returns>
    AttackKind ChooseAttack();

    /// <summary>
    /// 休みを進める。自機へゆっくり迫り（撃たない）、時間が来たら次の攻撃を抽選して始める。
    /// </summary>
    void UpdateRest(const EnemyContext& context);

    /// <summary>
    /// 今の攻撃のUpdateだけを進める。予告・発射・突進の間は本体を攻撃の向きへ向ける。
    /// </summary>
    /// <returns>1回の攻撃が終わったらtrue</returns>
    bool UpdateAttack(const EnemyContext& context);

    /// <summary>
    /// 今の攻撃を取りやめる（その攻撃のResetを呼ぶ）。
    /// </summary>
    void ResetCurrentAttack();

private:
    // 攻撃（それぞれの動きと値を持つ）
    RadialBossAttack radialAttack_;      // 全方位
    LaserBossAttack laserAttack_;        // レーザー扇
    SpiralBossAttack spiralAttack_;      // 渦巻き弾
    SweepLaserBossAttack sweepAttack_;   // 回転レーザー
    ChargeBossAttack chargeAttack_;      // 突進

    // 行ごとの値（敵一覧の追加の値から読む）
    float attackRest_ = 1.0f;                              // 攻撃の間の休み（秒）
    std::array<float, kAttackKindCount> weights_ = {};     // 攻撃ごとの選ばれやすさ（AttackKindの並び。0以下は選ばない）

    // 定数
    static constexpr uint32_t kRandomSeed = 20261202;      // 抽選の乱数のシード（固定。リトライでも同じ順になる）

    // 状態
    bool isResting_ = false;                               // 休みの最中か
    float restTimer_ = 0.0f;                               // 休みに入ってからの時間（秒）
    AttackKind currentAttack_ = AttackKind::kRadial;       // 今の攻撃（休みの間は直前の攻撃）
    std::mt19937 random_;                                  // 抽選の乱数
};
