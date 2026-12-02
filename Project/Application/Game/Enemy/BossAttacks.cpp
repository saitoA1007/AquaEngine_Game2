#include "pch.h"
#include "BossAttacks.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    // これより自機に近いと向きが決まらない（0除算を避ける）
    constexpr float kMinDistance = 0.0001f;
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
    float dx = context.playerPosition.x - position.x;
    float dz = context.playerPosition.z - position.z;
    float distance = std::sqrt(dx * dx + dz * dz);

    // 重なっていて向きが決まらないときは動かず撃たない。間隔だけ数える
    if (distance < kMinDistance) {
        moveDirection = { 0.0f, 0.0f, 0.0f };
        fireTimer_ += context.deltaTime;
        return false;
    }

    // 自機へゆっくり迫る
    Vector3 toPlayer = { dx / distance, 0.0f, dz / distance };
    moveDirection = toPlayer;
    float step = definition.moveSpeed * context.deltaTime;
    position.x += toPlayer.x * step;
    position.z += toPlayer.z * step;

    // 間隔が来たら撃つ
    fireTimer_ += context.deltaTime;
    if (fireTimer_ < fireInterval_) {
        return false;
    }
    fireTimer_ = 0.0f;
    Fire(context, position, definition.radius, toPlayer);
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
