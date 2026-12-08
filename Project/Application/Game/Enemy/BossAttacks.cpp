#include "pch.h"
#include "BossAttacks.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    // これより自機に近いと向きが決まらない（0除算を避ける）
    constexpr float kMinDistance = 0.0001f;

    // 度をラジアンへ直す倍率（敵一覧の角度と回る速さは度で書く）
    constexpr float kRadiansPerDegree = std::numbers::pi_v<float> / 180.0f;

    /// <summary>
    /// XZ平面の角度（atan2(z, x)の向き）を、モデルの前+Zがその向きへ向くY軸まわりの回転に直す。
    /// </summary>
    /// <param name="angle">XZ平面の角度（ラジアン）</param>
    float AngleToYaw(float angle) {
        // 向きは(cos, sin)。Y軸まわりの回転θで前は(sinθ, cosθ)へ向くため、atan2(x, z)で求める
        return std::atan2(std::cos(angle), std::sin(angle));
    }

    /// <summary>
    /// ボスから自機への向き（XZ、長さ1）を求める。
    /// </summary>
    /// <param name="context">フレームごとの値（自機の位置を使う）</param>
    /// <param name="position">ボスの位置</param>
    /// <param name="direction">向きが入る。重なっているときは変えない</param>
    /// <returns>向きが決まったらtrue。自機と重なっていて決まらなければfalse</returns>
    bool CalculateDirectionToPlayer(const EnemyContext& context, const Vector3& position, Vector3& direction) {
        float dx = context.playerPosition.x - position.x;
        float dz = context.playerPosition.z - position.z;
        float distance = std::sqrt(dx * dx + dz * dz);
        if (distance < kMinDistance) {
            return false;
        }
        direction = { dx / distance, 0.0f, dz / distance };
        return true;
    }

    /// <summary>
    /// 予告の帯が出たことを知らせる。
    /// </summary>
    void NotifyWarningStarted(const EnemyContext& context) {
        if (context.attackSignal != nullptr) {
            context.attackSignal->isWarningStarted = true;
        }
    }

    /// <summary>
    /// レーザーを撃ち始めたことを知らせる。
    /// </summary>
    void NotifyLaserStarted(const EnemyContext& context) {
        if (context.attackSignal != nullptr) {
            context.attackSignal->isLaserStarted = true;
        }
    }
}

//==============================================================================
// 型1「全方位」
//==============================================================================

void RadialBossAttack::Load(const EnemyDefinition& definition) {
    const std::map<std::string, float>& extras = definition.extras;
    fireInterval_ = (std::max)(extras.at("fireInterval"), kMinFireInterval);
    bulletCount_ = (std::max)(static_cast<int32_t>(extras.at("bulletCount")), 1);
    bulletSpeed_ = extras.at("bulletSpeed");
}

bool RadialBossAttack::Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection) {
    // 自機へゆっくり迫る。重なっていて向きが決まらないときは動かず撃たない。間隔だけ数える
    Vector3 toPlayer = { 0.0f, 0.0f, 1.0f };
    if (!Approach(context, definition, position, moveDirection, toPlayer)) {
        fireTimer_ += context.deltaTime;
        return false;
    }

    // 間隔が来たら撃つ
    fireTimer_ += context.deltaTime;
    if (fireTimer_ < fireInterval_) {
        return false;
    }
    fireTimer_ = 0.0f;
    Fire(context, position, definition.radius, toPlayer);
    return true;
}

bool RadialBossAttack::Approach(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection, Vector3& toPlayer) {
    float dx = context.playerPosition.x - position.x;
    float dz = context.playerPosition.z - position.z;
    float distance = std::sqrt(dx * dx + dz * dz);

    // 重なっていて向きが決まらないときは動かない
    if (distance < kMinDistance) {
        moveDirection = { 0.0f, 0.0f, 0.0f };
        return false;
    }

    // 自機へゆっくり迫る
    toPlayer = { dx / distance, 0.0f, dz / distance };
    moveDirection = toPlayer;
    float step = definition.moveSpeed * context.deltaTime;
    position.x += toPlayer.x * step;
    position.z += toPlayer.z * step;
    return true;
}

void RadialBossAttack::Fire(const EnemyContext& context, const Vector3& position, float radius, const Vector3& toPlayer) const {
    // 弾を撃つ先がなければ撃たない
    if (context.bossBulletPool == nullptr) {
        return;
    }

    // 撃つ瞬間に、中ボスから炎の輪を広げる
    context.bossBulletPool->PlayFireRing(position);

    // 1発目を自機の方向にして、一周を弾の数で均等に分ける
    float baseAngle = std::atan2(toPlayer.z, toPlayer.x);
    float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(bulletCount_);
    for (int32_t i = 0; i < bulletCount_; ++i) {
        float angle = baseAngle + step * static_cast<float>(i);
        Vector3 direction = { std::cos(angle), 0.0f, std::sin(angle) };

        // 弾は体の縁から撃ち出す
        Vector3 muzzle = { position.x + direction.x * radius, 0.0f, position.z + direction.z * radius };
        context.bossBulletPool->Fire(muzzle, direction, bulletSpeed_);
    }
}

//==============================================================================
// 型2「レーザー」
//==============================================================================

void LaserBossAttack::Load(const EnemyDefinition& definition, uint32_t ownerSerial) {
    const std::map<std::string, float>& extras = definition.extras;
    keepDistance_ = extras.at("keepDistance");
    attackInterval_ = (std::max)(extras.at("attackInterval"), 0.0f);
    chargeTime_ = (std::max)(extras.at("chargeTime"), 0.0f);
    fireTime_ = (std::max)(extras.at("fireTime"), 0.0f);
    laserCount_ = (std::max)(static_cast<int32_t>(extras.at("laserCount")), 1);
    laserAngleDeg_ = extras.at("laserAngleDeg");
    laserWidth_ = (std::max)(extras.at("laserWidth"), 0.0f);
    ownerSerial_ = ownerSerial;
}

void LaserBossAttack::Reset() {
    step_ = Step::kMove;
    stepTimer_ = 0.0f;
    hasHit_ = false;
}

float LaserBossAttack::GetAimYaw() const {
    // モデルの前は+Z。Y軸まわりの回転θで前は(sinθ, cosθ)へ向くため、atan2(x, z)で求める
    return std::atan2(aimDirection_.x, aimDirection_.z);
}

bool LaserBossAttack::Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection) {
    stepTimer_ += context.deltaTime;

    // 回りながら攻撃の間隔を数え、間隔が来たら止まって予告を始める
    if (step_ == Step::kMove) {
        Move(context, definition, position, moveDirection);
        if (stepTimer_ >= attackInterval_ && StartCharge(context, position)) {
            moveDirection = { 0.0f, 0.0f, 0.0f };
            SubmitBeams(context, position, false);
            NotifyWarningStarted(context);
        }
        return false;
    }

    // 予告と発射の間は止まる
    moveDirection = { 0.0f, 0.0f, 0.0f };

    // 予告の時間が過ぎたら、同じ向きのまま撃ち始める
    if (step_ == Step::kCharge) {
        if (stepTimer_ >= chargeTime_) {
            step_ = Step::kFire;
            stepTimer_ = 0.0f;
            hasHit_ = false;
            NotifyLaserStarted(context);
        }
        SubmitBeams(context, position, step_ == Step::kFire);
        return false;
    }

    // 発射の時間が過ぎたら、また回り始める
    if (stepTimer_ >= fireTime_) {
        Reset();
        return true;
    }
    SubmitBeams(context, position, true);
    return false;
}

void LaserBossAttack::Move(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection) const {
    float dx = context.playerPosition.x - position.x;
    float dz = context.playerPosition.z - position.z;
    float distance = std::sqrt(dx * dx + dz * dz);

    // 重なっていて向きが決まらないときは動かない
    if (distance < kMinDistance) {
        moveDirection = { 0.0f, 0.0f, 0.0f };
        return;
    }
    Vector3 toPlayer = { dx / distance, 0.0f, dz / distance };

    // 保つ距離より遠ければ近づき、近ければ離れる。保つ距離を越えて進まないよう、差の大きさまでにする
    float step = definition.moveSpeed * context.deltaTime;
    float gap = distance - keepDistance_;
    float sign = (gap > 0.0f) ? 1.0f : -1.0f;
    float radialStep = sign * (std::min)(step, std::abs(gap));

    // 自機の周りを、移動速度で円周に沿って回る（回る向きは1つに固定）
    Vector3 tangent = { -toPlayer.z, 0.0f, toPlayer.x };

    Vector3 move = {
        toPlayer.x * radialStep + tangent.x * step,
        0.0f,
        toPlayer.z * radialStep + tangent.z * step
    };
    position.x += move.x;
    position.z += move.z;

    // 移動の向きは長さ1にする。動いていなければ0
    float length = std::sqrt(move.x * move.x + move.z * move.z);
    if (length < kMinDistance) {
        moveDirection = { 0.0f, 0.0f, 0.0f };
        return;
    }
    moveDirection = { move.x / length, 0.0f, move.z / length };
}

bool LaserBossAttack::StartCharge(const EnemyContext& context, const Vector3& position) {
    float dx = context.playerPosition.x - position.x;
    float dz = context.playerPosition.z - position.z;
    float distance = std::sqrt(dx * dx + dz * dz);
    if (distance < kMinDistance) {
        return false;
    }

    // 予告を始めたときの自機の方向に固定する
    aimDirection_ = { dx / distance, 0.0f, dz / distance };
    step_ = Step::kCharge;
    stepTimer_ = 0.0f;
    return true;
}

float LaserBossAttack::CalculateLengthToFieldEdge(const Vector3& origin, const Vector3& direction, float fieldRadius) {
    // 根元+向き×長さ が半径の円に乗る長さを、2次方程式 長さ^2 + 2b長さ + c = 0 の大きい方の解で求める
    float b = origin.x * direction.x + origin.z * direction.z;
    float c = origin.x * origin.x + origin.z * origin.z - fieldRadius * fieldRadius;
    float discriminant = b * b - c;
    if (discriminant < 0.0f) {
        return 0.0f;
    }
    return (std::max)(-b + std::sqrt(discriminant), 0.0f);
}

void LaserBossAttack::SubmitBeams(const EnemyContext& context, const Vector3& position, bool isFiring) {
    // レーザーを出す先がなければ出さない
    if (context.bossLaserPool == nullptr) {
        return;
    }

    // 扇の中央が自機の方向になるよう、番号を中央からのずれに直して回す
    float radiansPerDegree = std::numbers::pi_v<float> / 180.0f;
    float center = static_cast<float>(laserCount_ - 1) * 0.5f;
    for (int32_t i = 0; i < laserCount_; ++i) {
        float angle = (static_cast<float>(i) - center) * laserAngleDeg_ * radiansPerDegree;
        float cosine = std::cos(angle);
        float sine = std::sin(angle);

        BossLaserBeam beam;
        beam.origin = { position.x, 0.0f, position.z };
        beam.direction = {
            aimDirection_.x * cosine - aimDirection_.z * sine,
            0.0f,
            aimDirection_.x * sine + aimDirection_.z * cosine
        };
        beam.width = laserWidth_;
        beam.length = CalculateLengthToFieldEdge(beam.origin, beam.direction, context.fieldRadius);
        beam.isFiring = isFiring;
        beam.elapsed = stepTimer_;
        beam.duration = isFiring ? fireTime_ : chargeTime_;
        beam.ownerSerial = ownerSerial_;
        beam.index = i;

        // 1回の発射で1回だけ当てる（扇のどれかが当たったら、残りの本とこの後のフレームは当てない）
        if (context.bossLaserPool->Submit(beam, !hasHit_)) {
            hasHit_ = true;
        }
    }
}

//==============================================================================
// 大ボス「渦巻き弾」
//==============================================================================

void SpiralBossAttack::Load(const EnemyDefinition& definition) {
    const std::map<std::string, float>& extras = definition.extras;
    time_ = (std::max)(extras.at("spiralTime"), 0.0f);
    fireInterval_ = (std::max)(extras.at("spiralFireInterval"), kMinFireInterval);
    arms_ = (std::max)(static_cast<int32_t>(extras.at("spiralArms")), 1);
    turnSpeed_ = extras.at("spiralTurnDeg") * kRadiansPerDegree;
    bulletSpeed_ = extras.at("spiralBulletSpeed");
}

void SpiralBossAttack::Reset() {
    isStarted_ = false;
    elapsed_ = 0.0f;
    fireTimer_ = 0.0f;
}

float SpiralBossAttack::CalculateCurrentAngle() const {
    // 回る向きは1つに固定（角度が増える向き）。速さが負なら逆に回る
    return startAngle_ + turnSpeed_ * elapsed_;
}

float SpiralBossAttack::GetAimYaw() const {
    return AngleToYaw(CalculateCurrentAngle());
}

bool SpiralBossAttack::Update(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position, Vector3& moveDirection) {
    // 撃っている間は止まる
    moveDirection = { 0.0f, 0.0f, 0.0f };

    // 撃ち始めは、1本目を自機の方向にしてすぐ撃つ。自機と重なって向きが決まらない間は待つ
    if (!isStarted_) {
        Vector3 toPlayer = { 0.0f, 0.0f, 1.0f };
        if (!CalculateDirectionToPlayer(context, position, toPlayer)) {
            return false;
        }
        isStarted_ = true;
        startAngle_ = std::atan2(toPlayer.z, toPlayer.x);
        Fire(context, position, definition.radius);
        return false;
    }

    // 撃ち続ける時間が過ぎたら終わり
    elapsed_ += context.deltaTime;
    if (elapsed_ >= time_) {
        Reset();
        return true;
    }

    // 間隔が来たら、今の向きで撃つ（1フレームに1回まで。止まった後に溜まった分を一度に撃たない）
    fireTimer_ += context.deltaTime;
    if (fireTimer_ < fireInterval_) {
        return false;
    }
    fireTimer_ = (std::min)(fireTimer_ - fireInterval_, fireInterval_);
    Fire(context, position, definition.radius);
    return false;
}

void SpiralBossAttack::Fire(const EnemyContext& context, const Vector3& position, float radius) const {
    // 弾を撃つ先がなければ撃たない
    if (context.bossBulletPool == nullptr) {
        return;
    }

    // 今の向きを1本目にして、一周を方向の数で均等に分ける
    float baseAngle = CalculateCurrentAngle();
    float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(arms_);
    for (int32_t i = 0; i < arms_; ++i) {
        float angle = baseAngle + step * static_cast<float>(i);
        Vector3 direction = { std::cos(angle), 0.0f, std::sin(angle) };

        // 弾は体の縁から撃ち出す（全方位と同じ）
        Vector3 muzzle = { position.x + direction.x * radius, 0.0f, position.z + direction.z * radius };
        context.bossBulletPool->Fire(muzzle, direction, bulletSpeed_);
    }
}

//==============================================================================
// 大ボス「回転レーザー」
//==============================================================================

void SweepLaserBossAttack::Load(const EnemyDefinition& definition, uint32_t ownerSerial) {
    const std::map<std::string, float>& extras = definition.extras;
    count_ = (std::max)(static_cast<int32_t>(extras.at("sweepCount")), 1);
    chargeTime_ = (std::max)(extras.at("sweepChargeTime"), 0.0f);
    fireTime_ = (std::max)(extras.at("sweepTime"), 0.0f);
    turnSpeed_ = extras.at("sweepTurnDeg") * kRadiansPerDegree;
    width_ = (std::max)(extras.at("sweepWidth"), 0.0f);
    ownerSerial_ = ownerSerial;
}

void SweepLaserBossAttack::Reset() {
    step_ = Step::kStart;
    stepTimer_ = 0.0f;
    hasHit_ = false;
}

float SweepLaserBossAttack::GetAimYaw() const {
    return AngleToYaw(angle_);
}

bool SweepLaserBossAttack::Update(const EnemyContext& context, const Vector3& position, Vector3& moveDirection) {
    // 予告と発射の間は止まる
    moveDirection = { 0.0f, 0.0f, 0.0f };

    // 予告を始める。自機と重なって向きが決まらない間は待つ
    if (step_ == Step::kStart) {
        if (StartCharge(context, position)) {
            SubmitBeams(context, position, false);
            NotifyWarningStarted(context);
        }
        return false;
    }

    stepTimer_ += context.deltaTime;

    // 予告の時間が過ぎたら、同じ向きから撃ち始める
    if (step_ == Step::kCharge) {
        if (stepTimer_ >= chargeTime_) {
            step_ = Step::kFire;
            stepTimer_ = 0.0f;
            hasHit_ = false;
            NotifyLaserStarted(context);
        }
        SubmitBeams(context, position, step_ == Step::kFire);
        return false;
    }

    // 発射の時間が過ぎたら終わり
    if (stepTimer_ >= fireTime_) {
        Reset();
        return true;
    }

    // 回しながら撃つ（回る向きは1つに固定。角度が増える向き。速さが負なら逆に回る）
    angle_ += turnSpeed_ * context.deltaTime;
    SubmitBeams(context, position, true);
    return false;
}

bool SweepLaserBossAttack::StartCharge(const EnemyContext& context, const Vector3& position) {
    Vector3 toPlayer = { 0.0f, 0.0f, 1.0f };
    if (!CalculateDirectionToPlayer(context, position, toPlayer)) {
        return false;
    }

    // 1本目を、予告を始めたときの自機の方向にする
    angle_ = std::atan2(toPlayer.z, toPlayer.x);
    step_ = Step::kCharge;
    stepTimer_ = 0.0f;
    return true;
}

void SweepLaserBossAttack::SubmitBeams(const EnemyContext& context, const Vector3& position, bool isFiring) {
    // レーザーを出す先がなければ出さない
    if (context.bossLaserPool == nullptr) {
        return;
    }

    // 1本目を今の角度にして、一周を本数で均等に分ける
    float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(count_);
    for (int32_t i = 0; i < count_; ++i) {
        float angle = angle_ + step * static_cast<float>(i);

        BossLaserBeam beam;
        beam.origin = { position.x, 0.0f, position.z };
        beam.direction = { std::cos(angle), 0.0f, std::sin(angle) };
        beam.width = width_;
        beam.length = LaserBossAttack::CalculateLengthToFieldEdge(beam.origin, beam.direction, context.fieldRadius);
        beam.isFiring = isFiring;
        beam.elapsed = stepTimer_;
        beam.duration = isFiring ? fireTime_ : chargeTime_;
        beam.ownerSerial = ownerSerial_;
        beam.index = i;

        // 1回の発射で1回だけ当てる（どれかが当たったら、残りの本とこの後のフレームは当てない）
        if (context.bossLaserPool->Submit(beam, !hasHit_)) {
            hasHit_ = true;
        }
    }
}

//==============================================================================
// 大ボス「突進」
//==============================================================================

void ChargeBossAttack::Load(const EnemyDefinition& definition, uint32_t ownerSerial) {
    const std::map<std::string, float>& extras = definition.extras;
    warnTime_ = (std::max)(extras.at("chargeWarnTime"), 0.0f);
    speed_ = (std::max)(extras.at("chargeSpeed"), kMinSpeed);
    ownerSerial_ = ownerSerial;
}

void ChargeBossAttack::Reset() {
    step_ = Step::kStart;
    stepTimer_ = 0.0f;
    dashRemaining_ = 0.0f;
    dashTimeLimit_ = 0.0f;
}

float ChargeBossAttack::GetAimYaw() const {
    // モデルの前は+Z。Y軸まわりの回転θで前は(sinθ, cosθ)へ向くため、atan2(x, z)で求める
    return std::atan2(direction_.x, direction_.z);
}

bool ChargeBossAttack::Update(const EnemyContext& context, const EnemyDefinition& definition, Vector3& position, Vector3& moveDirection) {
    // 予告の間は止まる
    moveDirection = { 0.0f, 0.0f, 0.0f };

    // 予告を始める。自機と重なって向きが決まらない間は待つ
    if (step_ == Step::kStart) {
        if (StartWarn(context, position)) {
            SubmitWarnBand(context, definition, position);
            NotifyWarningStarted(context);
        }
        return false;
    }

    stepTimer_ += context.deltaTime;

    // 予告の時間が過ぎたら突進を始める（突進は帯を出さない）。過ぎるまでは帯を出し続ける
    if (step_ == Step::kWarn) {
        if (stepTimer_ < warnTime_) {
            SubmitWarnBand(context, definition, position);
            return false;
        }
        StartDash(context, definition, position);
    }

    // 向きへ進む。端を越えないよう、残りの距離までにする
    float move = (std::min)(speed_ * context.deltaTime, dashRemaining_);
    position.x += direction_.x * move;
    position.z += direction_.z * move;
    dashRemaining_ -= move;
    moveDirection = direction_;

    // 端に着いたか、時間の上限が来たら終わり
    if (dashRemaining_ <= 0.0f || stepTimer_ >= dashTimeLimit_) {
        Reset();
        return true;
    }
    return false;
}

bool ChargeBossAttack::StartWarn(const EnemyContext& context, const Vector3& position) {
    Vector3 toPlayer = { 0.0f, 0.0f, 1.0f };
    if (!CalculateDirectionToPlayer(context, position, toPlayer)) {
        return false;
    }

    // 予告を始めたときの自機の方向に固定する
    direction_ = toPlayer;
    step_ = Step::kWarn;
    stepTimer_ = 0.0f;
    return true;
}

void ChargeBossAttack::StartDash(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position) {
    // 体の縁がフィールドの端に着く所（中心がフィールドの半径−当たりの半径の円の上）まで進む
    float limitRadius = (std::max)(context.fieldRadius - definition.radius, 0.0f);
    dashRemaining_ = LaserBossAttack::CalculateLengthToFieldEdge(position, direction_, limitRadius);

    // 念のため、端までの距離÷速さに余裕を足した時間で必ず終わらせる
    dashTimeLimit_ = dashRemaining_ / speed_ + kDashTimeMargin;
    step_ = Step::kDash;
    stepTimer_ = 0.0f;
}

void ChargeBossAttack::SubmitWarnBand(const EnemyContext& context, const EnemyDefinition& definition, const Vector3& position) const {
    // レーザーを出す先がなければ出さない
    if (context.bossLaserPool == nullptr) {
        return;
    }

    // 体の幅（当たりの半径×2）の帯を、中心からフィールドの端まで出す。予告だけで、発射は出さない
    BossLaserBeam beam;
    beam.origin = { position.x, 0.0f, position.z };
    beam.direction = direction_;
    beam.width = definition.radius * 2.0f;
    beam.length = LaserBossAttack::CalculateLengthToFieldEdge(beam.origin, beam.direction, context.fieldRadius);
    beam.isFiring = false;
    beam.elapsed = stepTimer_;
    beam.duration = warnTime_;
    beam.ownerSerial = ownerSerial_;
    beam.index = 0;
    context.bossLaserPool->Submit(beam, false);
}
