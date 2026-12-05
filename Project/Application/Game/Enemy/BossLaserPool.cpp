#include "pch.h"
#include "BossLaserPool.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace GameEngine;

BossLaserPool::BossLaserPool(Model* plateModel, Model* beamModel, uint32_t whiteTextureHandle, uint32_t flowTextureHandle, EffectsManager* effectsManager)
    : plateModel_(plateModel), beamModel_(beamModel) {
    if (plateModel_ == nullptr || beamModel_ == nullptr) {
        throw std::runtime_error("BossLaserPool: plate or beam model is missing");
    }

    // 上限の本数を事前に確保し、毎フレーム確保しない
    beams_.reserve(kMaxBeams);
    beamSlots_.resize(kMaxBeams);
    chargeSlots_.resize(kChargeSlotCount);

    // 予告は1本に4枚の板（薄い帯・満ちる帯・左右の縁の線）を使う。四角い帯にするため白いテクスチャを、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxBeams * kLayerCount, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    // 発射は1本に芯と外側の円柱を1つずつ。芯は白一色、外側は流れる模様の絵を貼る
    coreTransforms_.Initialize(kMaxBeams, identity);
    for (WorldTransforms::TransformData& data : coreTransforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }
    outerTransforms_.Initialize(kMaxBeams, identity);
    for (WorldTransforms::TransformData& data : outerTransforms_.transformDatas_) {
        data.textureHandle = flowTextureHandle;
    }

    // 色はインスタンスごとに持つので、材質は白・光を使わない。外側だけUVの行列を毎フレーム変える
    coreMaterial_.Initialize({ 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 1.0f, false);
    outerMaterial_.Initialize({ 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 1.0f, false);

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
    debugParam_->Register("warnEdgeColor", warnEdgeColor_, 2, kWarnGroup);
    debugParam_->Register("warnEdgeWidth", warnEdgeWidth_, 3, kWarnGroup);

    // 発射
    debugParam_->Register("laserColor", laserColor_, 0, kLaserGroup);
    debugParam_->Register("coreColor", coreColor_, 1, kLaserGroup);
    debugParam_->Register("coreWidthRatio", coreWidthRatio_, 2, kLaserGroup);
    debugParam_->Register("height", height_, 3, kLaserGroup);
    debugParam_->Register("fireWidthStart", fireWidthStart_, 4, kLaserGroup);
    debugParam_->Register("fireWidthEnd", fireWidthEnd_, 5, kLaserGroup);
    debugParam_->Register("beamHeight", beamHeight_, 6, kLaserGroup);
    debugParam_->Register("flowSpeed", flowSpeed_, 7, kLaserGroup);
    debugParam_->Register("flowRepeat", flowRepeat_, 8, kLaserGroup);
    debugParam_->Register("fireFloorColor", fireFloorColor_, 9, kLaserGroup);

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

    // 当たりの太さは予告の帯と同じ（レーザーの太さで固定）。発射中に細くなるのは見た目だけ
    if (!IsTouchingPlayer(beam, beam.width)) {
        return false;
    }
    damage_ = kDamage;
    return true;
}

float BossLaserPool::CalculateFireWidthScale(const BossLaserBeam& beam) const {
    // 経過の割合を2乗して、始めは太いまま、終わりに近いほど速く細くする
    float t = (beam.duration > 0.0f) ? std::clamp(beam.elapsed / beam.duration, 0.0f, 1.0f) : 1.0f;
    float eased = t * t;
    // 始めの太さは予告の幅（1倍）を超えないよう制限する
    float startScale = (std::min)(fireWidthStart_, kMaxFireWidthScale);
    return (std::max)(startScale + (fireWidthEnd_ - startScale) * eased, 0.0f);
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

Matrix4x4 BossLaserPool::MakeCylinderMatrix(const BossLaserBeam& beam, float radius, float height) {
    // 円柱のモデルは長さ1で+Z、根元が原点、半径1。XYを半径、Zを長さに広げ、向きへ回して、根元をレーザーの根元へ置く
    float safeRadius = (std::max)(radius, 0.001f);
    Vector3 scale = { safeRadius, safeRadius, (std::max)(beam.length, 0.001f) };
    float yaw = std::atan2(beam.direction.x, beam.direction.z);
    Vector3 root = { beam.origin.x, height, beam.origin.z };
    return Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(yaw) * Matrix4x4::MakeTranslateMatrix(root);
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
        Vector3 root = { beam.origin.x, beamHeight_, beam.origin.z };
        target->isUsed = true;
        target->ownerSerial = beam.ownerSerial;
        target->index = beam.index;
        target->emberPoint = 0.0f;
        target->embers = emberEffects_->Play(root);
        target->rootFlame = flameEffects_->Play(root);
        target->tipFlame = flameEffects_->Play(root);
    }
    target->isSeen = true;

    // 根元と先端（フィールドの端）の炎の位置を、円柱の軸の高さで合わせる
    Vector3 root = { beam.origin.x, beamHeight_, beam.origin.z };
    Vector3 tip = { beam.origin.x + beam.direction.x * beam.length, beamHeight_, beam.origin.z + beam.direction.z * beam.length };
    if (target->rootFlame != nullptr) {
        target->rootFlame->SetPosition(root);
    }
    if (target->tipFlame != nullptr) {
        target->tipFlame->SetPosition(tip);
    }

    // 火の粉は、出す点を毎フレームビームの軸の上で動かして、全長に散らす
    target->emberPoint = std::fmod(target->emberPoint + kEmberPointStep, 1.0f);
    if (target->embers != nullptr) {
        float along = beam.length * target->emberPoint;
        target->embers->SetPosition({ beam.origin.x + beam.direction.x * along, beamHeight_, beam.origin.z + beam.direction.z * along });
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

    // 外側の模様をゲームの時間で流す。模様は1枚分で繰り返すので、ずらす量は0〜1で回す
    flowOffset_ = std::fmod(flowOffset_ + flowSpeed_ * deltaTime, 1.0f);
    if (flowOffset_ < 0.0f) {
        flowOffset_ += 1.0f;
    }
}

uint32_t BossLaserPool::BuildFloorInstances() {
    uint32_t count = 0;
    for (const BossLaserBeam& beam : beams_) {
        // 発射中は、予告と同じ幅の薄い帯を床に残す（当たる範囲を示す）
        if (beam.isFiring) {
            WorldTransforms::TransformData& floor = transforms_.transformDatas_[count];
            ++count;
            floor.worldMatrix = MakeBandMatrix(beam, beam.length, beam.width, height_);
            floor.color = fireFloorColor_;
            continue;
        }

        // 全長の薄い帯の上に、根元から満ちていく帯を重ねる（太さはレーザーと同じ）
        WorldTransforms::TransformData& lower = transforms_.transformDatas_[count];
        WorldTransforms::TransformData& upper = transforms_.transformDatas_[count + 1];
        WorldTransforms::TransformData& leftEdge = transforms_.transformDatas_[count + 2];
        WorldTransforms::TransformData& rightEdge = transforms_.transformDatas_[count + 3];
        count += kLayerCount;
        lower.worldMatrix = MakeBandMatrix(beam, beam.length, beam.width, height_);
        lower.color = warnBackColor_;
        upper.worldMatrix = MakeBandMatrix(beam, beam.length * CalculateWarnFill(beam), beam.width, height_ + kLayerLift);
        upper.color = warnColor_;

        // 満ちる前から範囲が見えるよう、帯の左右の縁に全長の細い線を重ねる。
        // 線の外側の縁を帯の外側の縁にそろえ、帯の内側に収める（線が帯の半分より太ければ半分に抑える）
        float edgeWidth = std::clamp(warnEdgeWidth_, 0.0f, beam.width * 0.5f);
        float edgeOffset = (beam.width - edgeWidth) * 0.5f;

        // 帯の向きに直交するXZの向き（MakeBandMatrixで板のXが向く方向）へ、中心線から左右にずらす
        Vector3 side = { beam.direction.z, 0.0f, -beam.direction.x };
        BossLaserBeam leftLine = beam;
        leftLine.origin = { beam.origin.x - side.x * edgeOffset, beam.origin.y, beam.origin.z - side.z * edgeOffset };
        BossLaserBeam rightLine = beam;
        rightLine.origin = { beam.origin.x + side.x * edgeOffset, beam.origin.y, beam.origin.z + side.z * edgeOffset };

        // 線は薄い帯と満ちる帯より上に重ねる（ちらつき防止）
        leftEdge.worldMatrix = MakeBandMatrix(leftLine, beam.length, edgeWidth, height_ + kLayerLift * 2.0f);
        leftEdge.color = warnEdgeColor_;
        rightEdge.worldMatrix = MakeBandMatrix(rightLine, beam.length, edgeWidth, height_ + kLayerLift * 2.0f);
        rightEdge.color = warnEdgeColor_;
    }
    return count;
}

uint32_t BossLaserPool::BuildBeamInstances() {
    uint32_t count = 0;
    for (const BossLaserBeam& beam : beams_) {
        if (!beam.isFiring) {
            continue;
        }

        // 外側の直径は見た目の太さ（予告の幅から細くなる。当たりは変わらない）。芯はその内側に細く通す
        float outerRadius = beam.width * CalculateFireWidthScale(beam) * 0.5f;
        WorldTransforms::TransformData& outer = outerTransforms_.transformDatas_[count];
        WorldTransforms::TransformData& core = coreTransforms_.transformDatas_[count];
        outer.worldMatrix = MakeCylinderMatrix(beam, outerRadius, beamHeight_);
        outer.color = laserColor_;
        core.worldMatrix = MakeCylinderMatrix(beam, outerRadius * coreWidthRatio_, beamHeight_);
        core.color = coreColor_;
        ++count;
    }
    return count;
}

void BossLaserPool::Draw(RenderQueue* renderQueue) {
    // 予告と発射中の床の帯があれば登録する
    uint32_t floorCount = BuildFloorInstances();
    if (floorCount > 0) {
        renderQueue->SubmitInstancing(plateModel_, floorCount, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
    }

    // 撃っているレーザーがあれば、外側（模様を流す）と芯の円柱を加算で重ねて登録する
    uint32_t beamCount = BuildBeamInstances();
    if (beamCount > 0) {
        // 円柱のVは根元0→先端1。長さ方向にflowRepeat回繰り返し、ずらす量を引いて模様を根元から先端へ流す
        Matrix4x4 uvMatrix = Matrix4x4::MakeScaleMatrix({ 1.0f, flowRepeat_, 1.0f }) * Matrix4x4::MakeTranslateMatrix({ 0.0f, -flowOffset_, 0.0f });
        outerMaterial_.SetUVMatrix(uvMatrix);
        renderQueue->SubmitInstancing(beamModel_, beamCount, outerTransforms_, 0.0f, BlendMode::kBlendModeAdd, &outerMaterial_.GetMaterialBuffer(), kAddPassName);
        renderQueue->SubmitInstancing(beamModel_, beamCount, coreTransforms_, 0.0f, BlendMode::kBlendModeAdd, &coreMaterial_.GetMaterialBuffer(), kAddPassName);
    }

    // エフェクトは発生を止めた後も粒が残るので、レーザーの有無にかかわらず描く
    chargeEffects_->Draw();
    emberEffects_->Draw();
    flameEffects_->Draw();
}
