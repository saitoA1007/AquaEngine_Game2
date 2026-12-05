#include "pch.h"
#include "EnemyBulletPool.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace GameEngine;

EnemyBulletPool::EnemyBulletPool(Model* plateModel, uint32_t textureHandle) : plateModel_(plateModel) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("EnemyBulletPool: plate model is missing");
    }

    // 弾は上限まで事前に確保し、撃つたびに確保しない
    bullets_.resize(kMaxBullets);

    // 1発ににじみと芯の2枚を使う。テクスチャは全て同じなので、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxBullets * kLayerCount, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = textureHandle;
    }

    RegisterDebugParameters();
}

void EnemyBulletPool::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kViewGroup = "View";
    const std::string kHitGroup = "Hit";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 見た目
    debugParam_->Register("coreColor", coreColor_, 0, kViewGroup);
    debugParam_->Register("coreSize", coreSize_, 1, kViewGroup);
    debugParam_->Register("glowColor", glowColor_, 2, kViewGroup);
    debugParam_->Register("glowSize", glowSize_, 3, kViewGroup);
    debugParam_->Register("height", height_, 4, kViewGroup);

    // 当たり
    debugParam_->Register("hitRadius", hitRadius_, 0, kHitGroup);

    debugParam_->Apply();
}

void EnemyBulletPool::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

EnemyBulletPool::Bullet* EnemyBulletPool::AcquireBullet() {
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

bool EnemyBulletPool::Fire(const Vector3& position, const Vector3& direction, float speed, float range, int32_t damage) {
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
    bullet->remainingRange = range;
    bullet->damage = damage;
    bullet->isActive = true;
    return true;
}

void EnemyBulletPool::Update(float deltaTime, float fieldRadius) {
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

void EnemyBulletPool::Clear() {
    for (Bullet& bullet : bullets_) {
        bullet.isActive = false;
    }
}

int32_t EnemyBulletPool::HitPlayer(const Vector3& playerPosition, float playerRadius) {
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

Matrix4x4 EnemyBulletPool::MakePlateMatrix(const Vector3& position, float halfSize) {
    // 板のモデルは半径1のXZ平面。XとZを広げて、指定の位置へ置く
    Matrix4x4 matrix = Matrix4x4::MakeIdentity();
    matrix.m[0][0] = halfSize;
    matrix.m[2][2] = halfSize;
    matrix.m[3][0] = position.x;
    matrix.m[3][1] = position.y;
    matrix.m[3][2] = position.z;
    return matrix;
}

void EnemyBulletPool::Draw(RenderQueue* renderQueue) {
    // 1発ごとに、にじみと芯の2枚を続けて並べ、1回のインスタンス描画で登録する
    uint32_t count = 0;
    float glowHalf = (std::max)(glowSize_, 0.001f) * 0.5f;
    float coreHalf = (std::max)(coreSize_, 0.001f) * 0.5f;
    for (const Bullet& bullet : bullets_) {
        if (!bullet.isActive) {
            continue;
        }

        Vector3 glowPosition = { bullet.position.x, height_, bullet.position.z };
        WorldTransforms::TransformData& glow = transforms_.transformDatas_[count];
        glow.worldMatrix = MakePlateMatrix(glowPosition, glowHalf);
        glow.color = glowColor_;

        // 芯はにじみより少し浮かせ、同じ高さで重なってちらつかないようにする
        Vector3 corePosition = { bullet.position.x, height_ + kCoreLift, bullet.position.z };
        WorldTransforms::TransformData& core = transforms_.transformDatas_[count + 1];
        core.worldMatrix = MakePlateMatrix(corePosition, coreHalf);
        core.color = coreColor_;

        count += kLayerCount;
    }

    // 飛んでいる弾がなければ登録しない
    if (count == 0) {
        return;
    }
    renderQueue->SubmitInstancing(plateModel_, count, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
