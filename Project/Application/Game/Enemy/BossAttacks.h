#pragma once
#include <cstdint>
#include "Vector3.h"
#include "Application/Game/Enemy/Enemy.h"

/// <summary>
/// 中ボスの型1「全方位」の動きと攻撃。自機へゆっくり迫り、間隔ごとに全方位へ均等に弾を撃つ。
/// 全方位の中ボスと大ボスが持つ。値は敵一覧の追加の値（fireInterval、bulletCount、bulletSpeed）と、行の移動速度（moveSpeed）。
/// 弾は画面の外へ出るまで飛び、ダメージは1で固定（BossBulletPoolが持つ）。
/// </summary>
class RadialBossAttack {
public:
    /// <summary>
    /// 敵一覧の行から値を読む。必須の値があることは、敵一覧の読み込み時の検証で確かめている。
    /// </summary>
    /// <param name="definition">中ボスの行</param>
    void Load(const EnemyDefinition& definition);

    /// <summary>
    /// 発射の間隔を最初から数える。
    /// </summary>
    void Reset() { fireTimer_ = 0.0f; }

    /// <summary>
    /// 自機へ迫り、間隔が来たら全方位へ撃つ。
    /// </summary>
    /// <param name="context">フレームごとの値（弾を撃つ先を含む）</param>
    /// <param name="definition">中ボスの行（移動速度と当たりの半径を使う）</param>
    /// <param name="position">中ボスの位置。動かした分だけ変わる</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る</param>
    /// <returns>このフレームに撃ったらtrue</returns>
    bool Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection);

private:
    /// <summary>
    /// 全方位へ均等に撃ち、中ボスから炎の輪を広げる。1発目は自機の方向へ向ける。
    /// </summary>
    /// <param name="context">フレームごとの値</param>
    /// <param name="position">中ボスの位置</param>
    /// <param name="radius">中ボスの当たりの半径（弾を体の縁から出す）</param>
    /// <param name="toPlayer">自機への向き（XZ、長さ1）</param>
    void Fire(const EnemyContext& context, const Vector3& position, float radius, const Vector3& toPlayer) const;

private:
    // 行ごとの値（敵一覧の追加の値から読む）
    float fireInterval_ = 2.5f;     // 発射の間隔（秒）
    int32_t bulletCount_ = 12;      // 1回に撃つ弾の数
    float bulletSpeed_ = 5.0f;      // 弾の速さ（ワールド単位/秒）

    // 定数
    static constexpr float kMinFireInterval = 0.05f; // 発射の間隔の下限（毎フレーム撃たないため）

    // 状態
    float fireTimer_ = 0.0f;        // 前に撃ってから（または出現・解放から）の経過時間（秒）
};

/// <summary>
/// 中ボスの型2「レーザー」の動きと攻撃。自機から保つ距離で周りを回り、間隔ごとに止まって自機の方向へ予告を出し、
/// 向きを固定したままレーザーを撃つ。予告の向きは予告を始めたときの自機の方向で、予告の間は変えない（予告を見て避けられるように）。
/// レーザーはlaserCount本を、自機の方向を中心にlaserAngleDeg度ずつの扇に並べる。1回の発射で受けるダメージは1回だけ。
/// レーザーの長さは根元からフィールドの端まで、ダメージは1で固定（BossLaserPoolが持つ）。回る速さは行の移動速度（moveSpeed）。
/// レーザーの中ボスと大ボスが持つ。値は敵一覧の追加の値（keepDistance、attackInterval、chargeTime、fireTime、laserCount、laserAngleDeg、laserWidth）。
/// </summary>
class LaserBossAttack {
public:
    /// <summary>
    /// 敵一覧の行から値を読む。必須の値があることは、敵一覧の読み込み時の検証で確かめている。
    /// </summary>
    /// <param name="definition">中ボスの行</param>
    /// <param name="ownerSerial">持ち主の中ボスの出現ごとの連番（レーザーのエフェクトを同じレーザーへ付け続けるのに使う）</param>
    void Load(const EnemyDefinition& definition, uint32_t ownerSerial);

    /// <summary>
    /// 予告・発射を取りやめ、回りながら攻撃の間隔を最初から数える状態へ戻す。
    /// </summary>
    void Reset();

    /// <summary>
    /// 回る・予告・発射を進める。予告と発射の間は、レーザーを出す先へ毎フレーム出す。
    /// </summary>
    /// <param name="context">フレームごとの値（レーザーを出す先とフィールドの半径を含む）</param>
    /// <param name="definition">中ボスの行（移動速度を、近づく・離れる速さと周りを回る速さに使う）</param>
    /// <param name="position">中ボスの位置。動かした分だけ変わる</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る（予告と発射の間は止まるので0）</param>
    /// <returns>このフレームに1回の発射を撃ち終えたらtrue</returns>
    bool Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection);

    /// <summary>
    /// 予告か発射の最中か。最中は本体をレーザーの向きへ向ける。
    /// </summary>
    bool IsAiming() const { return step_ != Step::kMove; }

    /// <summary>
    /// レーザーの向き（Y軸まわり。モデルの前+Zが向く角度。扇の中央）。IsAimingのときだけ意味がある。
    /// </summary>
    float GetAimYaw() const;

private:
    // 攻撃の段階
    enum class Step {
        kMove,   // 回りながら攻撃の間隔を数える
        kCharge, // 止まって予告を出す
        kFire,   // 止まってレーザーを撃つ
    };

    /// <summary>
    /// 自機から保つ距離へ近づくか離れながら、自機の周りを移動速度で回る。
    /// </summary>
    void Move(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection) const;

    /// <summary>
    /// 自機の方向を向きにして、予告を始める。自機と重なって向きが決まらないときは始めない。
    /// </summary>
    /// <returns>始めたらtrue</returns>
    bool StartCharge(const EnemyContext& context, const Vector3& position);

    /// <summary>
    /// このフレームの予告か発射を、扇に並べた本数だけレーザーを出す先へ出す。発射でどれかが自機に当たったら、この発射ではもう当てない。
    /// </summary>
    void SubmitBeams(const EnemyContext& context, const Vector3& position, bool isFiring);

    /// <summary>
    /// 根元から向きへ進んで、フィールドの円の縁に届くまでの長さを求める。
    /// </summary>
    /// <param name="origin">根元（XZを使う）</param>
    /// <param name="direction">向き（XZ、長さ1）</param>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    /// <returns>長さ（根元が縁の外で届かなければ0）</returns>
    static float CalculateLengthToFieldEdge(const Vector3& origin, const Vector3& direction, float fieldRadius);

private:
    // 行ごとの値（敵一覧の追加の値から読む）
    float keepDistance_ = 8.0f;     // 自機と保つ距離（ワールド単位）
    float attackInterval_ = 3.0f;   // 攻撃の間隔（回り始めてから予告を始めるまで。秒）
    float chargeTime_ = 1.0f;       // 予告の時間（秒）
    float fireTime_ = 0.6f;         // 発射の時間（秒）
    int32_t laserCount_ = 1;        // 1回に撃つレーザーの本数
    float laserAngleDeg_ = 30.0f;   // 扇に並べるレーザーの、隣との角度（度）
    float laserWidth_ = 0.8f;       // レーザーの太さ（ワールド単位。発射中はBossLaserPoolが時間で太さを変える）

    // 状態
    uint32_t ownerSerial_ = 0;      // 持ち主の中ボスの出現ごとの連番
    Step step_ = Step::kMove;
    float stepTimer_ = 0.0f;        // 今の段階に入ってからの時間（秒）
    Vector3 aimDirection_ = { 0.0f, 0.0f, 1.0f }; // 予告と発射の扇の中央の向き（XZ、長さ1。予告を始めたときに決める）
    bool hasHit_ = false;           // この発射で自機に当たったか（1回の発射で1回だけ当てる）
};
