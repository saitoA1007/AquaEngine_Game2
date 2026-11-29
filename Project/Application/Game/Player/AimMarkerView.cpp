#include "pch.h"
#include "AimMarkerView.h"
#include "Matrix4x4.h"
#include <algorithm>
#include <stdexcept>
using namespace GameEngine;

AimMarkerView::AimMarkerView(Model* plateModel, uint32_t textureHandle) : plateModel_(plateModel) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("AimMarkerView: plate model is missing");
    }

    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(1, identity);
    transforms_.transformDatas_[0].textureHandle = textureHandle;

    RegisterDebugParameters();
}

void AimMarkerView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("color", color_, 0);
    debugParam_->Register("size", size_, 1);
    debugParam_->Apply();
}

void AimMarkerView::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

void AimMarkerView::Draw(RenderQueue* renderQueue, const Vector3& position) {
    // 板のモデルは半径1のXZ平面。XとZを広げて、指定の位置へ置く
    float halfSize = (std::max)(size_, 0.001f) * 0.5f;
    Matrix4x4 matrix = Matrix4x4::MakeIdentity();
    matrix.m[0][0] = halfSize;
    matrix.m[2][2] = halfSize;
    matrix.m[3][0] = position.x;
    matrix.m[3][1] = position.y;
    matrix.m[3][2] = position.z;

    WorldTransforms::TransformData& data = transforms_.transformDatas_[0];
    data.worldMatrix = matrix;
    data.color = color_;

    // 敵の弾と同じく、光なしの加算で光らせる
    renderQueue->SubmitInstancing(plateModel_, 1, transforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
