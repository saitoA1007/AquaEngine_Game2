#include "pch.h"
#include "PlayerShadowView.h"
#include "Matrix4x4.h"
#include <algorithm>
#include <stdexcept>
using namespace GameEngine;

PlayerShadowView::PlayerShadowView(Model* plateModel, uint32_t discTextureHandle, uint32_t ringTextureHandle) : plateModel_(plateModel) {
    if (plateModel_ == nullptr) {
        throw std::runtime_error("PlayerShadowView: plate model is missing");
    }

    // 円と輪は画像が違うため、1枚ずつ別の領域を作る
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    discTransforms_.Initialize(1, identity);
    discTransforms_.transformDatas_[0].textureHandle = discTextureHandle;
    ringTransforms_.Initialize(1, identity);
    ringTransforms_.transformDatas_[0].textureHandle = ringTextureHandle;

    RegisterDebugParameters();
}

void PlayerShadowView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    debugParam_->Register("discColor", discColor_, 0);
    debugParam_->Register("ringColor", ringColor_, 1);
    debugParam_->Register("height", height_, 2);
    debugParam_->Apply();
}

void PlayerShadowView::ApplyDebugParameters() {
    debugParam_->ApplyIfDirty();
}

void PlayerShadowView::WritePlate(WorldTransforms& transforms, const Vector3& position, float radius, const Vector4& color) {
    // 板のモデルは半径1のXZ平面。XとZを半径倍にして、指定の位置へ置く
    Matrix4x4 matrix = Matrix4x4::MakeIdentity();
    matrix.m[0][0] = radius;
    matrix.m[2][2] = radius;
    matrix.m[3][0] = position.x;
    matrix.m[3][1] = position.y;
    matrix.m[3][2] = position.z;

    WorldTransforms::TransformData& data = transforms.transformDatas_[0];
    data.worldMatrix = matrix;
    data.color = color;
}

void PlayerShadowView::Draw(RenderQueue* renderQueue, const Vector3& position, float radius) {
    // 自機の高さによらず、地面のすぐ上に置く
    Vector3 groundPosition = { position.x, height_, position.z };
    float plateRadius = (std::max)(radius, kMinRadius);

    // 暗い円は通常の半透明で描く（アルファに1以外を渡すと半透明のキューへ入る）。輪より先に登録して下に敷く
    WritePlate(discTransforms_, groundPosition, plateRadius, discColor_);
    renderQueue->SubmitInstancing(plateModel_, 1, discTransforms_, 0.0f, BlendMode::kBlendModeNormal, nullptr, kPassName);

    // 水色の輪は照準と同じく、光なしの加算で光らせる
    WritePlate(ringTransforms_, groundPosition, plateRadius, ringColor_);
    renderQueue->SubmitInstancing(plateModel_, 1, ringTransforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kPassName);
}
