#include "pch.h"
#include "BossBarrierView.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

BossBarrierView::BossBarrierView(Model* hexModel, uint32_t whiteTextureHandle) : hexModel_(hexModel) {
    if (hexModel_ == nullptr) {
        throw std::runtime_error("BossBarrierView: hex model is missing");
    }

    // 光の数を事前に確保し、弾かれるたびに確保しない
    flashes_.resize(kMaxFlashes);

    // 板の色はインスタンスごとに持つので、材質は白・光を使わない
    material_.Initialize({ 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 1.0f, false);

    // 1回の光は中心の板1枚と周りの板（上限まで）。1色で描くため白いテクスチャを、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxFlashes * (1 + kMaxRingCount), identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    RegisterDebugParameters();
}

void BossBarrierView::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kShapeGroup = "Shape";
    const std::string kFlashGroup = "Flash";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 形（保存済みのJSONにキーがなければ、ここの初期値が使われる）
    debugParam_->Register("radiusScale", radiusScale_, 0, kShapeGroup);
    debugParam_->Register("hexSize", hexSize_, 1, kShapeGroup);
    debugParam_->Register("hexSpacing", hexSpacing_, 2, kShapeGroup);
    debugParam_->Register("ringCount", ringCount_, 3, kShapeGroup);

    // 光り方
    debugParam_->Register("color", color_, 0, kFlashGroup);
    debugParam_->Register("flashTime", flashTime_, 1, kFlashGroup);
    debugParam_->Register("ringDelay", ringDelay_, 2, kFlashGroup);
    debugParam_->Register("ringAlpha", ringAlpha_, 3, kFlashGroup);
    debugParam_->Register("growStart", growStart_, 4, kFlashGroup);

    debugParam_->Apply();
}

void BossBarrierView::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

void BossBarrierView::Play(const Enemy& boss, const Vector3& hitPosition) {
    // 中ボスの中心から弾へのXZの向き。重なっていて向きが決まらなければ、中ボスの前（+Z）にする
    float dx = hitPosition.x - boss.GetPosition().x;
    float dz = hitPosition.z - boss.GetPosition().z;
    float length = std::sqrt(dx * dx + dz * dz);
    Vector3 normal = { 0.0f, 0.0f, 1.0f };
    if (length > 0.0001f) {
        normal = { dx / length, 0.0f, dz / length };
    }

    // 空いている光を使う。なければ、いちばん古い（経過時間の長い）光を置き換える
    Flash* target = &flashes_[0];
    for (Flash& flash : flashes_) {
        if (!flash.isActive) {
            target = &flash;
            break;
        }
        if (flash.elapsed > target->elapsed) {
            target = &flash;
        }
    }
    target->owner = &boss;
    target->ownerSerial = boss.GetSerial();
    target->normal = normal;
    target->elapsed = 0.0f;
    target->isActive = true;
}

bool BossBarrierView::IsOwnerAlive(const Flash& flash) {
    return flash.owner != nullptr && flash.owner->IsActive() && flash.owner->GetSerial() == flash.ownerSerial;
}

float BossBarrierView::GetFlashDuration() const {
    // 周りの板が遅れて光り始める分だけ長い
    return (std::max)(flashTime_, 0.0f) + (std::max)(ringDelay_, 0.0f);
}

uint32_t BossBarrierView::GetRingCount() const {
    return static_cast<uint32_t>(std::clamp(ringCount_, 0, static_cast<int32_t>(kMaxRingCount)));
}

void BossBarrierView::Update(float deltaTime) {
    float duration = GetFlashDuration();
    for (Flash& flash : flashes_) {
        if (!flash.isActive) {
            continue;
        }

        // 光り終えたか、中ボスが割れた・消えた・別の個体になったら止める
        flash.elapsed += deltaTime;
        if (flash.elapsed >= duration || !IsOwnerAlive(flash)) {
            flash.isActive = false;
            flash.owner = nullptr;
        }
    }
}

Matrix4x4 BossBarrierView::MakePlateMatrix(const Vector3& center, const Vector3& direction, const Vector3& tangent, float sphereRadius, float size) {
    // 板の+Xは、基準の接線を板の面へ写した向き（周りの板も中心の板とそろった向きになり、蜂の巣に並ぶ）
    Vector3 right = tangent - direction * Vector3::Dot(tangent, direction);
    right = Vector3::Normalize(right);
    Vector3 forward = Vector3::Normalize(Vector3::Cross(right, direction));

    // 行ベクトルの並び: 1行目が板の+X、2行目が+Y（法線）、3行目が+Z、4行目が位置
    Vector3 position = center + direction * sphereRadius;
    Vector3 x = right * size;
    Vector3 y = direction * size;
    Vector3 z = forward * size;
    Matrix4x4 result = {
        x.x, x.y, x.z, 0.0f,
        y.x, y.y, y.z, 0.0f,
        z.x, z.y, z.z, 0.0f,
        position.x, position.y, position.z, 1.0f
    };
    return result;
}

uint32_t BossBarrierView::BuildInstances() {
    uint32_t count = 0;
    uint32_t ringCount = GetRingCount();
    float flashTime = (std::max)(flashTime_, 0.0001f);

    for (const Flash& flash : flashes_) {
        if (!flash.isActive || !IsOwnerAlive(flash)) {
            continue;
        }

        // 球は中ボスの体の中心（見た目の大きさの高さ）を中心にする。大ボスは見た目の大きさに比例して大きくする
        float scale = flash.owner->GetVisualScale();
        Vector3 center = { flash.owner->GetPosition().x, scale, flash.owner->GetPosition().z };
        float sphereRadius = (std::max)(scale * radiusScale_, 0.001f);

        // 当たった向きのまわりの接線。向きはXZなので、真上との外積で横の接線が決まる
        Vector3 up = { 0.0f, 1.0f, 0.0f };
        Vector3 tangent = Vector3::Normalize(Vector3::Cross(up, flash.normal));
        Vector3 bitangent = Vector3::Cross(flash.normal, tangent);
        float ringAngle = (scale * hexSpacing_) / sphereRadius; // 表面に沿った距離を球の中心の角度へ直す

        // 0番は中心の板、1番から周りの板
        for (uint32_t plate = 0; plate <= ringCount; ++plate) {
            bool isCenter = (plate == 0);
            float time = flash.elapsed - (isCenter ? 0.0f : ringDelay_);
            if (time < 0.0f || time >= flashTime) {
                continue;
            }

            // 周りの板は中心の板を囲む向きへ、表面に沿ってhexSpacingだけ離す
            Vector3 direction = flash.normal;
            if (!isCenter) {
                float around = 2.0f * std::numbers::pi_v<float> * static_cast<float>(plate - 1) / static_cast<float>(ringCount);
                Vector3 side = tangent * std::cos(around) + bitangent * std::sin(around);
                direction = Vector3::Normalize(flash.normal * std::cos(ringAngle) + side * std::sin(ringAngle));
            }

            // 光り始めは明るく少し小さく、時間とともに広がりながら消える
            float progress = time / flashTime;
            float size = scale * hexSize_ * (growStart_ + (1.0f - growStart_) * progress);
            Vector4 color = color_;
            color.w *= (1.0f - progress) * (isCenter ? 1.0f : ringAlpha_);

            WorldTransforms::TransformData& data = transforms_.transformDatas_[count];
            data.worldMatrix = MakePlateMatrix(center, direction, tangent, sphereRadius, (std::max)(size, 0.001f));
            data.color = color;
            ++count;
        }
    }
    return count;
}

void BossBarrierView::Draw(RenderQueue* renderQueue) {
    uint32_t count = BuildInstances();
    if (count == 0) {
        return;
    }
    renderQueue->SubmitInstancing(hexModel_, count, transforms_, 0.0f, BlendMode::kBlendModeAdd, &material_.GetMaterialBuffer(), kAddPassName);
}
