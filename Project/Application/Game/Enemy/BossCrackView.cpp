#include "pch.h"
#include "BossCrackView.h"
#include "FPSCounter.h"
#include "Matrix4x4.h"
#include <algorithm>
#include <stdexcept>
using namespace GameEngine;

BossCrackView::BossCrackView(Model* plateModel, uint32_t textureHandle, const Camera* camera)
    : plateModel_(plateModel), camera_(camera) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("BossCrackView: plate model is missing");
    }
    if (camera_ == nullptr) {
        throw std::runtime_error("BossCrackView: camera is missing");
    }

    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(1, identity);
    transforms_.transformDatas_[0].textureHandle = textureHandle;

    RegisterDebugParameters();
}

void BossCrackView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("color", color_, 0);
    debugParam_->Register("startSize", startSize_, 1);
    debugParam_->Register("endSize", endSize_, 2);
    debugParam_->Register("frontOffset", frontOffset_, 3);
    debugParam_->Register("pulseBoost", pulseBoost_, 4);
    debugParam_->Register("pulseTime", pulseTime_, 5);
    debugParam_->Apply();
}

void BossCrackView::Show(const Vector3& center, float shellRadius, int32_t crackCount, int32_t maxCrackCount) {
    isVisible_ = true;
    center_ = center;
    shellRadius_ = (std::max)(shellRadius, 0.001f);

    // 1回目で始めの大きさ、最後の回で終わりの大きさになるよう、回の数で等しく広げる
    float t = 1.0f;
    if (maxCrackCount > 1) {
        t = std::clamp(static_cast<float>(crackCount - 1) / static_cast<float>(maxCrackCount - 1), 0.0f, 1.0f);
    }
    sizeRatio_ = startSize_ + (endSize_ - startSize_) * t;
    pulseTimer_ = (std::max)(pulseTime_, 0.0f);
}

void BossCrackView::Update() {
    debugParam_->ApplyIfDirty();

    // スローの間も同じ速さで光が弱まるよう、止まらない時間で進める
    pulseTimer_ = (std::max)(pulseTimer_ - FpsCounter::GetDeltaTime(), 0.0f);
}

void BossCrackView::Draw() {
    if (!isVisible_) {
        return;
    }

    // カメラのワールド行列の行は、右・上・前の向き（大きさは1）。板の法線（モデルのY）をカメラへ、モデルのZを画面の上へ向ける
    Matrix4x4 cameraMatrix = camera_->GetWorldMatrix();
    Vector3 right = { cameraMatrix.m[0][0], cameraMatrix.m[0][1], cameraMatrix.m[0][2] };
    Vector3 up = { cameraMatrix.m[1][0], cameraMatrix.m[1][1], cameraMatrix.m[1][2] };
    Vector3 forward = { cameraMatrix.m[2][0], cameraMatrix.m[2][1], cameraMatrix.m[2][2] };

    // 殻に埋もれないよう、体の中心からカメラの方へ出して置く
    float halfSize = (std::max)(shellRadius_ * sizeRatio_, 0.001f);
    Vector3 position = center_ - forward * (shellRadius_ * frontOffset_);

    Matrix4x4 matrix = Matrix4x4::MakeIdentity();
    matrix.m[0][0] = right.x * halfSize;
    matrix.m[0][1] = right.y * halfSize;
    matrix.m[0][2] = right.z * halfSize;
    matrix.m[1][0] = -forward.x;
    matrix.m[1][1] = -forward.y;
    matrix.m[1][2] = -forward.z;
    matrix.m[2][0] = up.x * halfSize;
    matrix.m[2][1] = up.y * halfSize;
    matrix.m[2][2] = up.z * halfSize;
    matrix.m[3][0] = position.x;
    matrix.m[3][1] = position.y;
    matrix.m[3][2] = position.z;

    // 広がった瞬間は明るく、すぐに元の明るさへ戻す
    float pulse = (pulseTime_ > 0.0f) ? pulseTimer_ / pulseTime_ : 0.0f;
    float brightness = 1.0f + pulseBoost_ * pulse;

    WorldTransforms::TransformData& data = transforms_.transformDatas_[0];
    data.worldMatrix = matrix;
    data.color = { color_.x * brightness, color_.y * brightness, color_.z * brightness, color_.w };

    // 敵の光の板と同じく、光なしの加算で光らせる
    renderQueue_->SubmitInstancing(plateModel_, 1, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
