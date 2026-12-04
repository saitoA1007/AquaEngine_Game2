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

    /// <summary>
    /// 自機へ行の移動速度でゆっくり迫る（撃たない）。全方位の動きと、大ボスの攻撃の間の休みで同じ迫り方にするために分けた。
    /// </summary>
    /// <param name="context">フレームごとの値</param>
    /// <param name="definition">ボスの行（移動速度を使う）</param>
    /// <param name="position">ボスの位置。動かした分だけ変わる</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る（自機と重なって動かなければ0）</param>
    /// <param name="toPlayer">自機への向き（XZ、長さ1）が入る。重なっているときは変えない</param>
    /// <returns>迫ったらtrue。自機と重なっていて向きが決まらず動かなければfalse</returns>
    static bool Approach(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection, Vector3& toPlayer);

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

    /// <summary>
    /// 根元から向きへ進んで、フィールドの円の縁に届くまでの長さを求める。大ボスの回転レーザーと突進でも同じ計算を使う。
    /// </summary>
    /// <param name="origin">根元（XZを使う）</param>
    /// <param name="direction">向き（XZ、長さ1）</param>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    /// <returns>長さ（根元が縁の外で届かなければ0）</returns>
    static float CalculateLengthToFieldEdge(const Vector3& origin, const Vector3& direction, float fieldRadius);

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

/// <summary>
/// 大ボスの攻撃「渦巻き弾」。止まって、spiralFireInterval秒ごとにspiralArms方向（一周に均等）へ1発ずつ炎の弾を撃ち、
/// 撃つ向きをspiralTurnDeg度/秒で回す。始めの向きの1本は自機の方向で、回る向きは1つに固定。spiralTime秒で1回の攻撃が終わる。
/// 弾は体の縁から撃つ（全方位と同じ）。連射で出し過ぎるため、炎の輪は出さない。
/// 大ボスが持つ。値は敵一覧の追加の値（spiralTime、spiralFireInterval、spiralArms、spiralTurnDeg、spiralBulletSpeed）。
/// </summary>
class SpiralBossAttack {
public:
    /// <summary>
    /// 敵一覧の行から値を読む。必須の値があることは、敵一覧の読み込み時の検証で確かめている。
    /// </summary>
    /// <param name="definition">大ボスの行</param>
    void Load(const EnemyDefinition& definition);

    /// <summary>
    /// 撃ち続けた時間を最初から数え、次のUpdateで自機の方向から撃ち始める状態へ戻す。
    /// </summary>
    void Reset();

    /// <summary>
    /// 止まったまま、間隔ごとに回る向きへ撃つ。
    /// </summary>
    /// <param name="context">フレームごとの値（弾を撃つ先を含む）</param>
    /// <param name="definition">大ボスの行（当たりの半径を使う）</param>
    /// <param name="position">大ボスの位置（動かさない）</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る（止まるので0）</param>
    /// <returns>このフレームに撃ち続ける時間が過ぎたらtrue</returns>
    bool Update(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position, Vector3& moveDirection);

    /// <summary>
    /// 今の撃つ向きの1本目の向き（Y軸まわり。モデルの前+Zが向く角度）。撃ち始めた後だけ意味がある。
    /// </summary>
    float GetAimYaw() const;

    /// <summary>
    /// 撃ち始めたか（自機の方向を始めの向きに決めたか）。撃ち始めた後は本体を撃つ向きへ向ける。
    /// </summary>
    bool IsAiming() const { return isStarted_; }

private:
    /// <summary>
    /// 今の向きを1本目にして、一周を方向の数で均等に分けて1発ずつ撃つ。
    /// </summary>
    /// <param name="context">フレームごとの値</param>
    /// <param name="position">大ボスの位置</param>
    /// <param name="radius">大ボスの当たりの半径（弾を体の縁から出す）</param>
    void Fire(const EnemyContext& context, const Vector3& position, float radius) const;

    /// <summary>
    /// 今の1本目の角度（XZ平面。atan2(z, x)の向き。ラジアン）を求める。
    /// </summary>
    float CalculateCurrentAngle() const;

private:
    // 行ごとの値（敵一覧の追加の値から読む）
    float time_ = 4.0f;             // 撃ち続ける時間（秒）
    float fireInterval_ = 0.12f;    // 撃つ間隔（秒）
    int32_t arms_ = 3;              // 同時に撃つ方向の数
    float turnSpeed_ = 1.0f;        // 撃つ向きの回る速さ（ラジアン/秒。敵一覧は度/秒）
    float bulletSpeed_ = 6.0f;      // 弾の速さ（ワールド単位/秒）

    // 定数
    static constexpr float kMinFireInterval = 0.05f; // 撃つ間隔の下限（全方位と同じ。毎フレーム撃たないため）

    // 状態
    bool isStarted_ = false;        // 撃ち始めたか
    float elapsed_ = 0.0f;          // 撃ち始めてからの時間（秒）
    float fireTimer_ = 0.0f;        // 前に撃ってからの時間（秒）
    float startAngle_ = 0.0f;       // 撃ち始めたときの1本目の角度（自機の方向。atan2(z, x)の向き）
};

/// <summary>
/// 大ボスの攻撃「回転レーザー」。止まって、sweepCount本を一周に均等に置き（1本は予告を始めたときの自機の方向）、
/// sweepChargeTime秒予告を出してから、sweepTurnDeg度/秒で回しながらsweepTime秒撃つ。回る向きは1つに固定。
/// 太さはsweepWidth（予告の帯の幅＝当たりの幅）、長さは根元からフィールドの端まで。1回の発射で受けるダメージは1回だけ。
/// 大ボスが持つ。値は敵一覧の追加の値（sweepCount、sweepChargeTime、sweepTime、sweepTurnDeg、sweepWidth）。
/// </summary>
class SweepLaserBossAttack {
public:
    /// <summary>
    /// 敵一覧の行から値を読む。必須の値があることは、敵一覧の読み込み時の検証で確かめている。
    /// </summary>
    /// <param name="definition">大ボスの行</param>
    /// <param name="ownerSerial">持ち主の大ボスの出現ごとの連番（レーザーのエフェクトを同じレーザーへ付け続けるのに使う）</param>
    void Load(const EnemyDefinition& definition, uint32_t ownerSerial);

    /// <summary>
    /// 予告・発射を取りやめ、次のUpdateで自機の方向へ予告を始める状態へ戻す。
    /// </summary>
    void Reset();

    /// <summary>
    /// 止まったまま予告と発射を進め、毎フレームレーザーを出す先へ出す。
    /// </summary>
    /// <param name="context">フレームごとの値（レーザーを出す先とフィールドの半径を含む）</param>
    /// <param name="position">大ボスの位置（動かさない）</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る（止まるので0）</param>
    /// <returns>このフレームに1回の発射を撃ち終えたらtrue</returns>
    bool Update(const EnemyContext& context, const Vector3& position, Vector3& moveDirection);

    /// <summary>
    /// 予告か発射の最中か。最中は本体を1本目のレーザーの向きへ向ける。
    /// </summary>
    bool IsAiming() const { return step_ != Step::kStart; }

    /// <summary>
    /// 1本目のレーザーの向き（Y軸まわり。モデルの前+Zが向く角度）。IsAimingのときだけ意味がある。
    /// </summary>
    float GetAimYaw() const;

private:
    // 攻撃の段階
    enum class Step {
        kStart,  // まだ予告を始めていない（自機と重なって向きが決まらない間はここで待つ）
        kCharge, // 止まって予告を出す
        kFire,   // 止まって回しながら撃つ
    };

    /// <summary>
    /// 自機の方向を1本目の向きにして、予告を始める。自機と重なって向きが決まらないときは始めない。
    /// </summary>
    /// <returns>始めたらtrue</returns>
    bool StartCharge(const EnemyContext& context, const Vector3& position);

    /// <summary>
    /// このフレームの予告か発射を、一周に均等に置いた本数だけレーザーを出す先へ出す。発射でどれかが自機に当たったら、この発射ではもう当てない。
    /// </summary>
    void SubmitBeams(const EnemyContext& context, const Vector3& position, bool isFiring);

private:
    // 行ごとの値（敵一覧の追加の値から読む）
    int32_t count_ = 4;             // レーザーの本数
    float chargeTime_ = 1.2f;       // 予告の時間（秒）
    float fireTime_ = 4.0f;         // 回しながら撃つ時間（秒）
    float turnSpeed_ = 0.5f;        // 回る速さ（ラジアン/秒。敵一覧は度/秒）
    float width_ = 1.0f;            // 太さ（ワールド単位。予告の帯の幅＝当たりの幅）

    // 状態
    uint32_t ownerSerial_ = 0;      // 持ち主の大ボスの出現ごとの連番
    Step step_ = Step::kStart;
    float stepTimer_ = 0.0f;        // 今の段階に入ってからの時間（秒）
    float angle_ = 0.0f;            // 1本目の角度（XZ平面。atan2(z, x)の向き。発射の間に回る）
    bool hasHit_ = false;           // この発射で自機に当たったか（1回の発射で1回だけ当てる）
};

/// <summary>
/// 大ボスの攻撃「突進」。止まって、予告を始めたときの自機の方向に向きを固定し、chargeWarnTime秒、体の幅（当たりの半径×2）の床の帯を
/// フィールドの端まで出す（発射は出さない）。その後その向きへchargeSpeedで進み、フィールドの端（フィールドの半径−当たりの半径）に着いたら1回の攻撃が終わる。
/// ダメージは体当たり（行のcontactDamage。EnemyManagerが調べる）。念のため、端までの距離÷速さに余裕を足した時間でも終わらせる。
/// 大ボスが持つ。値は敵一覧の追加の値（chargeWarnTime、chargeSpeed）。
/// </summary>
class ChargeBossAttack {
public:
    /// <summary>
    /// 敵一覧の行から値を読む。必須の値があることは、敵一覧の読み込み時の検証で確かめている。
    /// </summary>
    /// <param name="definition">大ボスの行</param>
    /// <param name="ownerSerial">持ち主の大ボスの出現ごとの連番（予告の帯のエフェクトを付け続けるのに使う）</param>
    void Load(const EnemyDefinition& definition, uint32_t ownerSerial);

    /// <summary>
    /// 予告・突進を取りやめ、次のUpdateで自機の方向へ予告を始める状態へ戻す。
    /// </summary>
    void Reset();

    /// <summary>
    /// 予告と突進を進める。予告の間は毎フレーム、床の帯をレーザーを出す先へ出す。
    /// </summary>
    /// <param name="context">フレームごとの値（レーザーを出す先とフィールドの半径を含む）</param>
    /// <param name="definition">大ボスの行（当たりの半径を、帯の幅と端の手前の止まる位置に使う）</param>
    /// <param name="position">大ボスの位置。突進で動いた分だけ変わる</param>
    /// <param name="moveDirection">このフレームの移動の向きが入る（予告の間は0）</param>
    /// <returns>このフレームに突進を終えたらtrue</returns>
    bool Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection);

    /// <summary>
    /// 予告か突進の最中か。最中は本体を突進の向きへ向ける。
    /// </summary>
    bool IsAiming() const { return step_ != Step::kStart; }

    /// <summary>
    /// 突進の向き（Y軸まわり。モデルの前+Zが向く角度）。IsAimingのときだけ意味がある。
    /// </summary>
    float GetAimYaw() const;

private:
    // 攻撃の段階
    enum class Step {
        kStart, // まだ予告を始めていない（自機と重なって向きが決まらない間はここで待つ）
        kWarn,  // 止まって予告の帯を出す
        kDash,  // 向きへ進む
    };

    /// <summary>
    /// 自機の方向を突進の向きにして、予告を始める。自機と重なって向きが決まらないときは始めない。
    /// </summary>
    /// <returns>始めたらtrue</returns>
    bool StartWarn(const EnemyContext& context, const Vector3& position);

    /// <summary>
    /// 予告を終えて突進を始める。今の位置からフィールドの端（半径−当たりの半径）までの距離と、終わらせる時間の上限を決める。
    /// </summary>
    void StartDash(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position);

    /// <summary>
    /// このフレームの予告の帯（体の幅、フィールドの端まで）をレーザーを出す先へ出す。
    /// </summary>
    void SubmitWarnBand(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position) const;

private:
    // 行ごとの値（敵一覧の追加の値から読む）
    float warnTime_ = 0.8f;         // 予告の時間（秒）
    float speed_ = 18.0f;           // 突進の速さ（ワールド単位/秒）

    // 定数
    static constexpr float kMinSpeed = 0.1f;        // 突進の速さの下限（0で端に着かず止まり続けないため）
    static constexpr float kDashTimeMargin = 0.5f;  // 突進の時間の上限に足す余裕（秒。端に着けないときに必ず終わらせる）

    // 状態
    uint32_t ownerSerial_ = 0;      // 持ち主の大ボスの出現ごとの連番
    Step step_ = Step::kStart;
    float stepTimer_ = 0.0f;        // 今の段階に入ってからの時間（秒）
    Vector3 direction_ = { 0.0f, 0.0f, 1.0f }; // 突進の向き（XZ、長さ1。予告を始めたときに決める）
    float dashRemaining_ = 0.0f;    // 端まで残りの距離（ワールド単位）
    float dashTimeLimit_ = 0.0f;    // 突進を必ず終わらせる時間（秒）
};
