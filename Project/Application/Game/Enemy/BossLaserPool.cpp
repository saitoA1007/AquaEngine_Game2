#include "pch.h"
#include "BossLaserPool.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace GameEngine;

BossLaserPool::BossLaserPool(Model* plateModel, uint32_t whiteTextureHandle, EffectsManager* effectsManager) : plateModel_(plateModel) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("BossLaserPool: plate model is missing");
    }

    // 上限の本数を事前に確保し、毎フレーム確保しない
    beams_.reserve(kMaxBeams);
    beamSlots_.resize(kMaxBeams);
    chargeSlots_.resize(kChargeSlotCount);

    // 1本に2枚の帯を使う。四角い帯にするため白いテクスチャを、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxBeams * kLayerCount, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    // エフェクトはゲームの途中で作らないよう、ここでまとめて作る（アセットがなければ何も出さない）
    chargeEffects_ = std::make_unique<EffectPool>(effectsManager, kChargeEffectName, kChargeCount);
    emberEffects_ = std::make_unique<EffectPool>(effectsManager, kEmberEffectName, kEmberCount);
    flameEffects_ = std::make_unique<EffectPool>(effectsManager, kFlameEffectName, kFlameCount);

    RegisterDebugParameters();
}

void BossLaserPool::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kWarnGroup = "Warn";
    const std::string kLaserGroup = "Laser";
    const std::string kEffectGroup = "Effect";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 予告
    debugParam_->Register("warnColor", warnColor_, 0, kWarnGroup);
    debugParam_->Register("warnBackColor", warnBackColor_, 1, kWarnGroup);

    // 発射
    debugParam_->Register("laserColor", laserColor_, 0, kLaserGroup);
    debugParam_->Register("coreColor", coreColor_, 1, kLaserGroup);
    debugParam_->Register("coreWidthRatio", coreWidthRatio_, 2, kLaserGroup);
    debugParam_->Register("height", height_, 3, kLaserGroup);
    debugParam_->Register("fireWidthStart", fireWidthStart_, 4, kLaserGroup);
    debugParam_->Register("fireWidthEnd", fireWidthEnd_, 5, kLaserGroup);

    // エフェクト
    debugParam_->Register("chargeHeight", chargeHeight_, 0, kEffectGroup);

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
    if (!beam.isFiring || !canHit) {
        return false;
    }

    // 当たりの太さは見た目の太さと同じにする（太く出て細くなる）
    float width = beam.width * CalculateFireWidthScale(beam);
    if (!IsTouchingPlayer(beam, width)) {
        return false;
    }
    damage_ = kDamage;
    return true;
}

float BossLaserPool::CalculateFireWidthScale(const BossLaserBeam& beam) const {
    // 経過の割合を2乗して、始めは太いまま、終わりに近いほど速く細くする
    float t = (beam.duration > 0.0f) ? std::clamp(beam.elapsed / beam.duration, 0.0f, 1.0f) : 1.0f;
    float eased = t * t;
    return (std::max)(fireWidthStart_ + (fireWidthEnd_ - fireWidthStart_) * eased, 0.0f);
}

float BossLaserPool::CalculateWarnFill(const BossLaserBeam& beam) {
    // 予告の時間が0なら、始めから満ちている
    if (beam.duration <= 0.0f) {
        return 1.0f;
    }
    return std::clamp(beam.elapsed / beam.duration, 0.0f, 1.0f);
}

bool BossLaserPool::IsTouchingPlayer(const BossLaserBeam& beam, float width) const {
    // 自機の中心を、レーザーの線分（根元から長さの分）へ投影して、いちばん近い点を求める
    float toPlayerX = playerPosition_.x - beam.origin.x;
    float toPlayerZ = playerPosition_.z - beam.origin.z;
    float along = std::clamp(toPlayerX * beam.direction.x + toPlayerZ * beam.direction.z, 0.0f, beam.length);
    float dx = toPlayerX - beam.direction.x * along;
    float dz = toPlayerZ - beam.direction.z * along;

    // 自機の円と、太さの半分を広げた帯が重なれば当たり
    float reach = playerRadius_ + width * 0.5f;
    return dx * dx + dz * dz <= reach * reach;
}

Matrix4x4 BossLaserPool::MakeBandMatrix(const BossLaserBeam& beam, float length, float width, float height) {
    // 板のモデルは半径1のXZ平面。Xを太さの半分、Zを長さの半分に広げ、向きへ回して、根元から長さの半分先へ置く
    Vector3 scale = { (std::max)(width, 0.001f) * 0.5f, 1.0f, (std::max)(length, 0.001f) * 0.5f };
    float yaw = std::atan2(beam.direction.x, beam.direction.z);
    Vector3 center = {
        beam.origin.x + beam.direction.x * length * 0.5f,
        height,
        beam.origin.z + beam.direction.z * length * 0.5f
    };
    return Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(yaw) * Matrix4x4::MakeTranslateMatrix(center);
}

void BossLaserPool::StopEffect(EffectObject*& effect) {
    if (effect == nullptr) {
        return;
    }
    effect->Stop();
    effect = nullptr;
}

void BossLaserPool::SyncChargeEffect(const BossLaserBeam& beam) {
    Vector3 position = { beam.origin.x, chargeHeight_, beam.origin.z };

    // 同じ中ボスに付けていれば位置だけ合わせる（扇の2本目以降もここで終わる）
    for (ChargeEffectSlot& slot : chargeSlots_) {
        if (slot.isUsed && slot.ownerSerial == beam.ownerSerial) {
            slot.isSeen = true;
            if (slot.charge != nullptr) {
                slot.charge->SetPosition(position);
            }
            return;
        }
    }

    // 空いている枠に新しく付ける（エフェクトの空きがなければ、枠だけ使ってエフェクトなし）
    for (ChargeEffectSlot& slot : chargeSlots_) {
        if (slot.isUsed) {
            continue;
        }
        slot.isUsed = true;
        slot.isSeen = true;
        slot.ownerSerial = beam.ownerSerial;
        slot.charge = chargeEffects_->Play(position);
        return;
    }
}

void BossLaserPool::SyncBeamEffect(const BossLaserBeam& beam) {
    // 付けている枠を探す。なければ空いている枠に新しく付ける
    BeamEffectSlot* target = nullptr;
    for (BeamEffectSlot& slot : beamSlots_) {
        if (slot.isUsed && slot.ownerSerial == beam.ownerSerial && slot.index == beam.index) {
            target = &slot;
            break;
        }
    }
    if (target == nullptr) {
        for (BeamEffectSlot& slot : beamSlots_) {
            if (!slot.isUsed) {
                target = &slot;
                break;
            }
        }
        if (target == nullptr) {
            return;
        }
        Vector3 root = { beam.origin.x, height_, beam.origin.z };
        target->isUsed = true;
        target->ownerSerial = beam.ownerSerial;
        target->index = beam.index;
        target->emberPoint = 0.0f;
        target->embers = emberEffects_->Play(root);
        target->rootFlame = flameEffects_->Play(root);
        target->tipFlame = flameEffects_->Play(root);
    }
    target->isSeen = true;

    // 根元と先端（フィールドの端）の炎の位置を合わせる
    Vector3 root = { beam.origin.x, height_, beam.origin.z };
    Vector3 tip = { beam.origin.x + beam.direction.x * beam.length, height_, beam.origin.z + beam.direction.z * beam.length };
    if (target->rootFlame != nullptr) {
        target->rootFlame->SetPosition(root);
    }
    if (target->tipFlame != nullptr) {
        target->tipFlame->SetPosition(tip);
    }

    // 火の粉は、出す点を毎フレーム帯の上で動かして、帯の全長に散らす
    target->emberPoint = std::fmod(target->emberPoint + kEmberPointStep, 1.0f);
    if (target->embers != nullptr) {
        float along = beam.length * target->emberPoint;
        target->embers->SetPosition({ beam.origin.x + beam.direction.x * along, height_, beam.origin.z + beam.direction.z * along });
    }
}

void BossLaserPool::ReleaseUnseenEffects() {
    for (BeamEffectSlot& slot : beamSlots_) {
        if (!slot.isUsed || slot.isSeen) {
            continue;
        }
        StopEffect(slot.embers);
        StopEffect(slot.rootFlame);
        StopEffect(slot.tipFlame);
        slot.isUsed = false;
    }
    for (ChargeEffectSlot& slot : chargeSlots_) {
        if (!slot.isUsed || slot.isSeen) {
            continue;
        }
        StopEffect(slot.charge);
        slot.isUsed = false;
    }
}

void BossLaserPool::UpdateEffects(float deltaTime) {
    // このフレームに出たレーザーに印を付け直す
    for (BeamEffectSlot& slot : beamSlots_) {
        slot.isSeen = false;
    }
    for (ChargeEffectSlot& slot : chargeSlots_) {
        slot.isSeen = false;
    }
    for (const BossLaserBeam& beam : beams_) {
        if (beam.isFiring) {
            SyncBeamEffect(beam);
        } else {
            SyncChargeEffect(beam);
        }
    }

    // 予告から発射へ移った、凍った、消えた中ボスのエフェクトは発生を止める
    ReleaseUnseenEffects();

    chargeEffects_->Update(deltaTime);
    emberEffects_->Update(deltaTime);
    flameEffects_->Update(deltaTime);
}

void BossLaserPool::Draw(RenderQueue* renderQueue) {
    uint32_t count = 0;
    for (const BossLaserBeam& beam : beams_) {
        WorldTransforms::TransformData& lower = transforms_.transformDatas_[count];
        WorldTransforms::TransformData& upper = transforms_.transformDatas_[count + 1];
        count += kLayerCount;

        // 予告は、全長の薄い帯の上に、根元から満ちていく帯を重ねる（太さはレーザーと同じ）
        if (!beam.isFiring) {
            lower.worldMatrix = MakeBandMatrix(beam, beam.length, beam.width, height_);
            lower.color = warnBackColor_;
            upper.worldMatrix = MakeBandMatrix(beam, beam.length * CalculateWarnFill(beam), beam.width, height_ + kLayerLift);
            upper.color = warnColor_;
            continue;
        }

        // 発射は帯に細い芯を少し浮かせて重ね、時間とともに細くする
        float width = beam.width * CalculateFireWidthScale(beam);
        lower.worldMatrix = MakeBandMatrix(beam, beam.length, width, height_);
        lower.color = laserColor_;
        upper.worldMatrix = MakeBandMatrix(beam, beam.length, width * coreWidthRatio_, height_ + kLayerLift);
        upper.color = coreColor_;
    }

    // 出ているレーザーがあれば登録する
    if (count > 0) {
        renderQueue->SubmitInstancing(plateModel_, count, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
    }

    // エフェクトは発生を止めた後も粒が残るので、レーザーの有無にかかわらず描く
    chargeEffects_->Draw();
    emberEffects_->Draw();
    flameEffects_->Draw();
}
