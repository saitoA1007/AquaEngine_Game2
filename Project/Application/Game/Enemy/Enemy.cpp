#include "pch.h"
#include "Enemy.h"
#include <algorithm>
#include <cmath>

void Enemy::Spawn(const EnemyDefinition* definition, const Vector3& position, uint32_t serial) {
    definition_ = definition;
    serial_ = serial;
    position_ = { position.x, 0.0f, position.z };
    moveDirection_ = { 0.0f, 0.0f, 0.0f };
    facingYaw_ = 0.0f;

    // 状態を初期化して使い始める
    isActive_ = true;
    state_ = EnemyState::kNormal;
    frozenTimer_ = 0.0f;
    wallSense_ = 0;
    iceProgress_ = 0;

    OnSpawn();
}

void Enemy::Update(const EnemyContext& context) {
    // 凍っていれば、解放までの時間だけ進める
    if (state_ == EnemyState::kFrozen) {
        frozenTimer_ -= context.deltaTime;
        if (frozenTimer_ <= 0.0f) {
            Release();
        }
        return;
    }

    // 向きの指定は、そのフレームのUpdateBehaviorの中でだけ有効にする
    isFacingSet_ = false;
    UpdateBehavior(context);
    UpdateFacing();
}

void Enemy::UpdateFacing() {
    // 派生クラスが向きを指定したフレームは、その向きを保つ
    if (isFacingSet_) {
        return;
    }

    // 止まっているときは向きを変えない
    constexpr float kMinMoveLength = 0.001f;
    if (std::abs(moveDirection_.x) + std::abs(moveDirection_.z) < kMinMoveLength) {
        return;
    }

    // モデルの前は+Z。Y軸まわりの回転θで前は(sinθ, cosθ)へ向くため、atan2(x, z)で求める
    facingYaw_ = std::atan2(moveDirection_.x, moveDirection_.z);
}

void Enemy::Freeze(float frozenDuration) {
    state_ = EnemyState::kFrozen;
    frozenTimer_ = frozenDuration;
    moveDirection_ = { 0.0f, 0.0f, 0.0f };
    OnFrozen();
}

void Enemy::Release() {
    state_ = EnemyState::kNormal;
    frozenTimer_ = 0.0f;

    // 凍ったまま割れずに解けたら、凍りの進み具合は最初からやり直す
    iceProgress_ = 0;
    OnReleased();
}
