#include "pch.h"
#include "BossBulletPool.h"
#include "Matrix4x4.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace GameEngine;

BossBulletPool::BossBulletPool(Model* bulletModel, uint32_t whiteTextureHandle, Model* glowPlateModel, uint32_t glowTextureHandle)
    : bulletModel_(bulletModel), glowPlateModel_(glowPlateModel) {
    if (bulletModel_ == nullptr || glowPlateModel_ == nullptr) {
        throw std::runtime_error("BossBulletPool: bullet model or glow plate model is missing");
    }

    // 弾は上限まで事前に確保し、撃つたびに確保しない
    bullets_.resize(kMaxBullets);

    // 光を使わない白い材質。色はインスタンスごとに持つ。テクスチャは全て同じなので、ここで1度だけ入れておく
    material_.Initialize({ 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 1.0f, false);
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxBullets, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    // 光の板は1発に1枚。丸い絵も全て同じなので、ここで1度だけ入れておく
    glowTransforms_.Initialize(kMaxBullets, identity);
    for (WorldTransforms::TransformData& data : glowTransforms_.transformDatas_) {
        data.textureHandle = glowTextureHandle;
    }

    RegisterDebugParameters();
}

void BossBulletPool::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kViewGroup = "View";
    const std::string kHitGroup = "Hit";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 見た目
    debugParam_->Register("modelScale", modelScale_, 0, kViewGroup);
    debugParam_->Register("color", color_, 1, kViewGroup);
    debugParam_->Register("glowSize", glowSize_, 2, kViewGroup);
    debugParam_->Register("glowColor", glowColor_, 3, kViewGroup);
    debugParam_->Register("height", height_, 4, kViewGroup);
    debugParam_->Register("glowHeight", glowHeight_, 5, kViewGroup);

    // 当たり
    debugParam_->Register("hitRadius", hitRadius_, 0, kHitGroup);

    debugParam_->Apply();
}

void BossBulletPool::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

BossBulletPool::Bullet* BossBulletPool::AcquireBullet() {
    size_t count = bullets_.size();
    for (size_t i = 0; i < count; ++i) {
        size_t index = (searchStart_ + i) % count;
        if (!bullets_[index].isActive) {
            searchStart_ = index + 1;
            return &bullets_[index];
        }
    }
    return nullptr;
}

bool BossBulletPool::Fire(const Vector3& position, const Vector3& direction, float speed, float range, int32_t damage) {
    // 向きが決まらない弾は撃たない（0除算を避ける）
    float length = std::sqrt(direction.x * direction.x + direction.z * direction.z);
    if (length < 0.0001f) {
        return false;
    }

    // 満杯なら撃たない
    Bullet* bullet = AcquireBullet();
    if (bullet == nullptr) {
        return false;
    }

    bullet->position = { position.x, 0.0f, position.z };
    bullet->velocity = { direction.x / length * speed, 0.0f, direction.z / length * speed };
    // モデルの前は+Z。Y軸まわりの回転θで前は(sinθ, cosθ)へ向くため、atan2(x, z)で求める
    bullet->yaw = std::atan2(direction.x, direction.z);
    bullet->remainingRange = range;
    bullet->damage = damage;
    bullet->isActive = true;
    return true;
}

void BossBulletPool::Update(float deltaTime, float fieldRadius) {
    for (Bullet& bullet : bullets_) {
        if (!bullet.isActive) {
            continue;
        }

        bullet.position.x += bullet.velocity.x * deltaTime;
        bullet.position.z += bullet.velocity.z * deltaTime;

        // 射程を使い切ったら消える
        float speed = std::sqrt(bullet.velocity.x * bullet.velocity.x + bullet.velocity.z * bullet.velocity.z);
        bullet.remainingRange -= speed * deltaTime;
        if (bullet.remainingRange <= 0.0f) {
            bullet.isActive = false;
            continue;
        }

        // フィールドの外へ出たら消える
        float x = bullet.position.x;
        float z = bullet.position.z;
        if (x * x + z * z > fieldRadius * fieldRadius) {
            bullet.isActive = false;
        }
    }
}

int32_t BossBulletPool::HitPlayer(const Vector3& playerPosition, float playerRadius) {
    int32_t damage = 0;
    float reach = playerRadius + hitRadius_;

    for (Bullet& bullet : bullets_) {
        if (!bullet.isActive) {
            continue;
        }

        float dx = bullet.position.x - playerPosition.x;
        float dz = bullet.position.z - playerPosition.z;
        if (dx * dx + dz * dz > reach * reach) {
            continue;
        }

        // 当たった弾は消える。無敵時間中かどうかはPlayerが判断する
        damage = (std::max)(damage, bullet.damage);
        bullet.isActive = false;
    }
    return damage;
}

uint32_t BossBulletPool::BuildBulletInstances() {
    Vector3 scale = { modelScale_, modelScale_, modelScale_ };

    uint32_t count = 0;
    for (const Bullet& bullet : bullets_) {
        if (!bullet.isActive) {
            continue;
        }

        // 火の玉の前（+Z）を進む向きへ向け、尾を後ろへたなびかせる
        Vector3 position = { bullet.position.x, height_, bullet.position.z };
        WorldTransforms::TransformData& data = transforms_.transformDatas_[count];
        data.worldMatrix = Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(bullet.yaw) * Matrix4x4::MakeTranslateMatrix(position);
        data.color = color_;
        ++count;
    }
    return count;
}

uint32_t BossBulletPool::BuildGlowInstances() {
    // 板のモデルは半径1のXZ平面なので、直径の半分を掛ける
    float half = (std::max)(glowSize_, 0.001f) * 0.5f;
    Vector3 scale = { half, 1.0f, half };

    uint32_t count = 0;
    for (const Bullet& bullet : bullets_) {
        if (!bullet.isActive) {
            continue;
        }

        Vector3 position = { bullet.position.x, glowHeight_, bullet.position.z };
        WorldTransforms::TransformData& data = glowTransforms_.transformDatas_[count];
        data.worldMatrix = Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeTranslateMatrix(position);
        data.color = glowColor_;
        ++count;
    }
    return count;
}

void BossBulletPool::Draw(RenderQueue* renderQueue) {
    uint32_t bulletCount = BuildBulletInstances();

    // 飛んでいる弾がなければ登録しない
    if (bulletCount == 0) {
        return;
    }
    renderQueue->SubmitInstancing(bulletModel_, bulletCount, transforms_, 1.0f, BlendMode::kBlendModeNormal, &material_.GetMaterialBuffer());

    // 光の板は敵の弾のにじみと同じく、加算のパスで描く
    uint32_t glowCount = BuildGlowInstances();
    renderQueue->SubmitInstancing(glowPlateModel_, glowCount, glowTransforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
