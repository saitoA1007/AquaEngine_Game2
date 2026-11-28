#include "pch.h"
#include "ShooterEnemy.h"
#include <algorithm>
#include <cmath>

void ShooterEnemy::OnSpawn() {
    // 必須の値があることは、敵一覧の読み込み時の検証で確かめている
    const std::map<std::string, float>& extras = definition_->extras;
    fireInterval_ = (std::max)(extras.at("fireInterval"), kMinFireInterval);
    bulletSpeed_ = extras.at("bulletSpeed");
    bulletRange_ = extras.at("bulletRange");
    shotDamage_ = static_cast<int32_t>(extras.at("shotDamage"));
    keepDistance_ = extras.at("keepDistance");

    fireTimer_ = 0.0f;
}

void ShooterEnemy::OnReleased() {
    // 解放されたら、撃ち始めるまで間隔をまるごと待つ
    fireTimer_ = 0.0f;
}

void ShooterEnemy::UpdateBehavior(const EnemyContext& context) {
    float dx = context.playerPosition.x - position_.x;
    float dz = context.playerPosition.z - position_.z;
    float distance = std::sqrt(dx * dx + dz * dz);

    // 重なっていて向きが決まらないときは動かず撃たない（0除算を避ける）。間隔だけ数える
    if (distance < 0.0001f) {
        moveDirection_ = { 0.0f, 0.0f, 0.0f };
        fireTimer_ += context.deltaTime;
        return;
    }

    Vector3 toPlayer = { dx / distance, 0.0f, dz / distance };
    Move(toPlayer, distance, context.deltaTime);

    // 本体は動く向きによらず自機へ向ける。モデルの前は+Zなので、atan2(x, z)で求める
    SetFacingYaw(std::atan2(toPlayer.x, toPlayer.z));

    UpdateFire(toPlayer, context);
}

void ShooterEnemy::Move(const Vector3& toPlayer, float distance, float deltaTime) {
    // 遠ければ近づき（+1）、近ければ離れる（-1）
    float gap = distance - keepDistance_;
    float sign = (gap > 0.0f) ? 1.0f : -1.0f;

    // 保つ距離を越えて進まないよう、1フレームの移動量を差の大きさまでにする（境目で行き来しない）
    float step = (std::min)(definition_->moveSpeed * deltaTime, std::abs(gap));
    if (step <= 0.0f) {
        moveDirection_ = { 0.0f, 0.0f, 0.0f };
        return;
    }

    moveDirection_ = { toPlayer.x * sign, 0.0f, toPlayer.z * sign };
    position_.x += moveDirection_.x * step;
    position_.z += moveDirection_.z * step;
}

void ShooterEnemy::UpdateFire(const Vector3& toPlayer, const EnemyContext& context) {
    fireTimer_ += context.deltaTime;
    if (fireTimer_ < fireInterval_) {
        return;
    }
    fireTimer_ = 0.0f;

    // 弾を撃つ先がなければ撃たない
    if (context.bulletPool == nullptr) {
        return;
    }

    // 弾は本体の縁（自機の側）から撃ち出す
    float radius = definition_->radius;
    Vector3 muzzle = { position_.x + toPlayer.x * radius, 0.0f, position_.z + toPlayer.z * radius };
    context.bulletPool->Fire(muzzle, toPlayer, bulletSpeed_, bulletRange_, shotDamage_);
}
