#pragma once
#include "Vector3.h"
#include "Application/Game/Enemy/EnemyDefinition.h"
#include "Application/Game/Enemy/EnemyBulletPool.h"
#include "Application/Game/Enemy/BossBulletPool.h"
#include "Application/Game/Enemy/BossLaserPool.h"

/// <summary>
/// 敵の状態。
/// </summary>
enum class EnemyState {
    kNormal, // 通常（動く）
    kFrozen, // 凍結（完全に停止し、壁になる）
};

/// <summary>
/// このフレームに起きた、中ボス・大ボスの攻撃の知らせ。攻撃が立て、EnemyOutputでGameSceneへ返す。
/// </summary>
struct BossAttackSignal {
    bool isWarningStarted = false; // 予告の帯が出た（レーザー、回転レーザー、突進）
    bool isLaserStarted = false;   // レーザーを撃ち始めた（レーザー、回転レーザー）
};

/// <summary>
/// 個体の更新に必要な、フレームごとの値。EnemyManagerが作る。
/// </summary>
struct EnemyContext {
    float deltaTime = 0.0f;                          // 経過時間（秒）
    Vector3 playerPosition = { 0.0f, 0.0f, 0.0f };   // プレイヤーの位置
    float fieldRadius = 0.0f;                        // フィールドの半径（中心は原点。中ボスのレーザーの長さに使う）
    EnemyBulletPool* bulletPool = nullptr;           // 弾を撃つ先（EnemyManagerが所有する）
    BossBulletPool* bossBulletPool = nullptr;        // 中ボスの弾を撃つ先（EnemyManagerが所有する）
    BossLaserPool* bossLaserPool = nullptr;          // 中ボスのレーザーと予告を出す先（EnemyManagerが所有する）
    BossAttackSignal* attackSignal = nullptr;        // 攻撃の予告と撃ち始めを知らせる先（EnemyManagerがフレームの間だけ渡す）
};

/// <summary>
/// 敵の基底クラス。共通のデータと凍結の進行を持ち、行動は派生クラスが決める。
/// IGameObjectではなく、EnemyManagerが配列で持つ。
/// </summary>
class Enemy {
public:
    virtual ~Enemy() = default;

    /// <summary>
    /// 個体を使い始める。プールから取り出したときに呼ぶ。
    /// </summary>
    /// <param name="definition">この個体の種類。EnemyManagerが所有し、個体より長く生存する。</param>
    /// <param name="position">出現位置（XZ平面。Yは使わない）</param>
    /// <param name="serial">出現ごとの連番。プール再利用で別の敵になったことを、外から見分けるために使う</param>
    void Spawn(const EnemyDefinition* definition, const Vector3& position, uint32_t serial);

    /// <summary>
    /// 1フレーム分更新する。凍っていれば解放までの時間だけ進め、凍っていなければ行動を更新する。
    /// </summary>
    /// <param name="context">フレームごとの値</param>
    void Update(const EnemyContext& context);

    /// <summary>
    /// 位置を押し出し量だけ動かす。壁との重なりの解消に使う。
    /// </summary>
    void AddPosition(const Vector3& offset) {
        position_.x += offset.x;
        position_.z += offset.z;
    }

    /// <summary>
    /// 位置を設定する。
    /// </summary>
    void SetPosition(const Vector3& position) {
        position_.x = position.x;
        position_.z = position.z;
    }

    /// <summary>
    /// 凍らせる。弾が当たったときにEnemyManagerが呼ぶ（凍っていない敵に使う）。
    /// </summary>
    /// <param name="frozenDuration">凍ってから解放までの時間（秒）</param>
    void Freeze(float frozenDuration);

    /// <summary>
    /// 氷を砕いて撃破し、個体を使い終える。凍った敵に弾が当たったときにEnemyManagerが呼ぶ。
    /// </summary>
    void Shatter() { isActive_ = false; }

    /// <summary>
    /// 凍結の残り時間を取得する（秒。凍っていなければ0）。解放前の溶ける表現に使う。
    /// </summary>
    float GetFrozenTimeRemaining() const { return state_ == EnemyState::kFrozen ? frozenTimer_ : 0.0f; }

    /// <summary>
    /// 凍りの進み具合（凍る前に当たった分裂弾の数）を1つ進める。中ボスだけがEnemyManagerから呼ばれる。
    /// </summary>
    void AddIceProgress() { ++iceProgress_; }

    /// <summary>
    /// 凍りの進み具合（凍る前に当たった分裂弾の数）を取得する。出現時と、凍ったまま割れずに解けたときに0へ戻る。
    /// </summary>
    int32_t GetIceProgress() const { return iceProgress_; }

    const Vector3& GetPosition() const { return position_; }
    float GetRadius() const { return definition_->radius; }
    float GetVisualScale() const { return definition_->visualScale; }
    const EnemyDefinition* GetDefinition() const { return definition_; }
    bool IsActive() const { return isActive_; }
    bool IsFrozen() const { return state_ == EnemyState::kFrozen; }
    uint32_t GetSerial() const { return serial_; }

    /// <summary>
    /// 直近の移動の向き（長さ1のXZ方向。動いていなければ0）。壁を避ける動きに使う。
    /// </summary>
    const Vector3& GetMoveDirection() const { return moveDirection_; }

    /// <summary>
    /// 見た目の向き（Y軸まわりの回転。ラジアン）。モデルの前（+Z）が移動の向きへ向く角度で、止まっている間は直前の向きを保つ。
    /// 派生クラスがSetFacingYawで指定したフレームは、その向きになる。
    /// </summary>
    float GetFacingYaw() const { return facingYaw_; }

    /// <summary>
    /// 壁を回り込む向き（+1か-1。まだ決まっていなければ0）。一度決めたら個体ごとに固定する。
    /// </summary>
    int32_t GetWallSense() const { return wallSense_; }
    void SetWallSense(int32_t sense) { wallSense_ = sense; }

protected:
    /// <summary>
    /// 出現したときの処理。
    /// </summary>
    virtual void OnSpawn() {}

    /// <summary>
    /// 凍っていない間、毎フレームの行動を行う。
    /// </summary>
    virtual void UpdateBehavior(const EnemyContext& context) = 0;

    /// <summary>
    /// 凍った瞬間の処理。
    /// </summary>
    virtual void OnFrozen() {}

    /// <summary>
    /// 凍結の残り時間が尽きて解放された瞬間の処理。
    /// </summary>
    virtual void OnReleased() {}

    /// <summary>
    /// このフレームの見た目の向きを指定する。指定したフレームは、移動の向きから向きを求め直さない。
    /// 本体を移動の向きではなく自機などへ向ける派生クラスが、UpdateBehaviorの中で呼ぶ。
    /// </summary>
    /// <param name="yaw">Y軸まわりの回転（ラジアン）。モデルの前（+Z）が向く角度</param>
    void SetFacingYaw(float yaw) {
        facingYaw_ = yaw;
        isFacingSet_ = true;
    }

private:
    /// <summary>
    /// 動いているときだけ、移動の向きから見た目の向きを求め直す。止まっていれば直前の向きを保つ。
    /// </summary>
    void UpdateFacing();

    /// <summary>
    /// 凍結の残り時間が尽きて解放される。
    /// </summary>
    void Release();

protected:
    // 状態
    Vector3 position_ = { 0.0f, 0.0f, 0.0f };       // XZ平面上の位置
    Vector3 moveDirection_ = { 0.0f, 0.0f, 0.0f };  // 直近の移動の向き

    // 参照（所有しない）
    const EnemyDefinition* definition_ = nullptr;

private:
    // 状態
    bool isActive_ = false;                // プールから取り出されているか
    uint32_t serial_ = 0;                  // 出現ごとの連番（0は未使用）
    EnemyState state_ = EnemyState::kNormal;
    float frozenTimer_ = 0.0f;             // 凍結の残り時間（秒）
    float facingYaw_ = 0.0f;               // 見た目の向き（Y軸まわり。ラジアン）
    bool isFacingSet_ = false;             // このフレームの向きを派生クラスが指定したか
    int32_t wallSense_ = 0;                // 壁を回り込む向き
    int32_t iceProgress_ = 0;              // 凍りの進み具合（凍る前に当たった分裂弾の数。中ボスだけが使う）
};
