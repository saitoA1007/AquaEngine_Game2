#include "pch.h"
#include "BossLaserPool.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

BossLaserPool::BossLaserPool(Model* plateModel, uint32_t whiteTextureHandle) : plateModel_(plateModel) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("BossLaserPool: plate model is missing");
    }

    // 上限の本数を事前に確保し、毎フレーム確保しない
    beams_.reserve(kMaxBeams);

    // 1本に帯と芯の2枚を使う。四角い帯にするため白いテクスチャを、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxBeams * kLayerCount, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    RegisterDebugParameters();
}

void BossLaserPool::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kWarnGroup = "Warn";
    const std::string kLaserGroup = "Laser";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 予告
    debugParam_->Register("warnColor", warnColor_, 0, kWarnGroup);
    debugParam_->Register("warnBlinkRate", warnBlinkRate_, 1, kWarnGroup);
    debugParam_->Register("warnBlinkMin", warnBlinkMin_, 2, kWarnGroup);

    // 発射
    debugParam_->Register("laserColor", laserColor_, 0, kLaserGroup);
    debugParam_->Register("coreColor", coreColor_, 1, kLaserGroup);
    debugParam_->Register("coreWidthRatio", coreWidthRatio_, 2, kLaserGroup);
    debugParam_->Register("height", height_, 3, kLaserGroup);

    debugParam_->Apply();
}

void BossLaserPool::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

void BossLaserPool::BeginFrame(const Vector3& playerPosition, float playerRadius) {
    beams_.clear();
    playerPosition_ = playerPosition;
    playerRadius_ = playerRadius;
    damage_ = 0;
}

bool BossLaserPool::Submit(const BossLaserBeam& beam, bool canHit) {
    // 上限を超えた分は出さない
    if (beams_.size() >= kMaxBeams) {
        return false;
    }
    beams_.push_back(beam);

    // 予告中と、この発射で当たった後は当てない
    if (!beam.isFiring || !canHit || !IsTouchingPlayer(beam)) {
        return false;
    }
    damage_ = (std::max)(damage_, beam.damage);
    return true;
}

bool BossLaserPool::IsTouchingPlayer(const BossLaserBeam& beam) const {
    // 自機の中心を、レーザーの線分（根元から長さの分）へ投影して、いちばん近い点を求める
    float toPlayerX = playerPosition_.x - beam.origin.x;
    float toPlayerZ = playerPosition_.z - beam.origin.z;
    float along = std::clamp(toPlayerX * beam.direction.x + toPlayerZ * beam.direction.z, 0.0f, beam.length);
    float dx = toPlayerX - beam.direction.x * along;
    float dz = toPlayerZ - beam.direction.z * along;

    // 自機の円と、太さの半分を広げた帯が重なれば当たり
    float reach = playerRadius_ + beam.width * 0.5f;
    return dx * dx + dz * dz <= reach * reach;
}

Matrix4x4 BossLaserPool::MakeBandMatrix(const BossLaserBeam& beam, float width, float height) {
    // 板のモデルは半径1のXZ平面。Xを太さの半分、Zを長さの半分に広げ、向きへ回して、根元から長さの半分先へ置く
    Vector3 scale = { (std::max)(width, 0.001f) * 0.5f, 1.0f, (std::max)(beam.length, 0.001f) * 0.5f };
    float yaw = std::atan2(beam.direction.x, beam.direction.z);
    Vector3 center = {
        beam.origin.x + beam.direction.x * beam.length * 0.5f,
        height,
        beam.origin.z + beam.direction.z * beam.length * 0.5f
    };
    return Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(yaw) * Matrix4x4::MakeTranslateMatrix(center);
}

Vector4 BossLaserPool::CalculateWarnColor(float elapsed) const {
    // sinを0〜1へ直し、いちばん薄いときの倍率から1倍の間でアルファを揺らす
    float wave = 0.5f + 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * warnBlinkRate_ * elapsed);
    float ratio = warnBlinkMin_ + (1.0f - warnBlinkMin_) * wave;
    return { warnColor_.x, warnColor_.y, warnColor_.z, warnColor_.w * ratio };
}

void BossLaserPool::Draw(RenderQueue* renderQueue) {
    uint32_t count = 0;
    for (const BossLaserBeam& beam : beams_) {
        // 予告はレーザーと同じ太さ・長さの帯を1枚、薄く点滅させる
        if (!beam.isFiring) {
            WorldTransforms::TransformData& warn = transforms_.transformDatas_[count];
            warn.worldMatrix = MakeBandMatrix(beam, beam.width, height_);
            warn.color = CalculateWarnColor(beam.elapsed);
            ++count;
            continue;
        }

        // 発射は濃い帯に、細い芯を少し浮かせて重ねる
        WorldTransforms::TransformData& band = transforms_.transformDatas_[count];
        band.worldMatrix = MakeBandMatrix(beam, beam.width, height_);
        band.color = laserColor_;
        WorldTransforms::TransformData& core = transforms_.transformDatas_[count + 1];
        core.worldMatrix = MakeBandMatrix(beam, beam.width * coreWidthRatio_, height_ + kCoreLift);
        core.color = coreColor_;
        count += kLayerCount;
    }

    // 出ているレーザーがなければ登録しない
    if (count == 0) {
        return;
    }
    renderQueue->SubmitInstancing(plateModel_, count, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
