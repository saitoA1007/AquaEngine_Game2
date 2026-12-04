#include "pch.h"
#include "PlayerView.h"
#include "Matrix4x4.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace GameEngine;

PlayerView::PlayerView(const PlayerViewAssets& assets)
    : core_(RequireModel(assets.core)), frameA_(RequireModel(assets.frame)), frameB_(RequireModel(assets.frame)) {

    RegisterDebugParameters();

    // 核と枠は光を使う通常の材質で描く（氷の材質は使わない）
    core_.materialData_->enableLighting = 1;
    frameA_.materialData_->enableLighting = 1;
    frameB_.materialData_->enableLighting = 1;
    ApplyColors();
}

Model* PlayerView::RequireModel(Model* model) {
    if (model == nullptr) {
        throw std::runtime_error("PlayerView: core or frame model is missing");
    }
    return model;
}

void PlayerView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 大きさ・位置
    const std::string kLayoutGroup = "Layout";
    debugParam_->Register("viewScale", viewScale_, 0, kLayoutGroup);
    debugParam_->Register("liftHeight", liftHeight_, 1, kLayoutGroup);
    debugParam_->Register("frameScaleA", frameScaleA_, 2, kLayoutGroup);
    debugParam_->Register("frameScaleB", frameScaleB_, 3, kLayoutGroup);
    debugParam_->Register("frameOffsetA", frameOffsetA_, 4, kLayoutGroup);
    debugParam_->Register("frameOffsetB", frameOffsetB_, 5, kLayoutGroup);

    // 回転
    const std::string kSpinGroup = "Spin";
    debugParam_->Register("spinSpeedA", spinSpeedA_, 0, kSpinGroup);
    debugParam_->Register("spinSpeedB", spinSpeedB_, 1, kSpinGroup);
    debugParam_->Register("minChargeSpinScale", minChargeSpinScale_, 2, kSpinGroup);
    debugParam_->Register("chainSpinScale", chainSpinScale_, 3, kSpinGroup);
    debugParam_->Register("spinFollowSpeed", spinFollowSpeed_, 4, kSpinGroup);

    // 向き
    const std::string kFacingGroup = "Facing";
    debugParam_->Register("turnFollowSpeed", turnFollowSpeed_, 0, kFacingGroup);

    // 氷霧の拡縮
    const std::string kPulseGroup = "Pulse";
    debugParam_->Register("pulseScale", pulseScale_, 0, kPulseGroup);
    debugParam_->Register("pulseTime", pulseTime_, 1, kPulseGroup);

    // 色
    const std::string kColorGroup = "Color";
    debugParam_->Register("coreColor", coreColor_, 0, kColorGroup);
    debugParam_->Register("frameColor", frameColor_, 1, kColorGroup);

    // 被弾の閃光
    const std::string kFlashGroup = "Flash";
    debugParam_->Register("flashColor", flashColor_, 0, kFlashGroup);
    debugParam_->Register("flashTime", flashTime_, 1, kFlashGroup);

    // 開始のワンクッションの出現
    const std::string kAppearGroup = "Appear";
    debugParam_->Register("appearDelay", appearDelay_, 0, kAppearGroup);
    debugParam_->Register("appearTime", appearTime_, 1, kAppearGroup);
    debugParam_->Register("appearOvershoot", appearOvershoot_, 2, kAppearGroup);
    debugParam_->Register("appearSpinScale", appearSpinScale_, 3, kAppearGroup);
    debugParam_->Register("appearSpinTime", appearSpinTime_, 4, kAppearGroup);

    debugParam_->Apply();
}

void PlayerView::Update(float deltaTime, float chargeRatio, bool isChainActive, const Vector2& aimDirection) {
    debugParam_->ApplyIfDirty();

    // 閃光の残り時間を進めてから色を決める
    UpdateFlash(deltaTime);
    ApplyColors();

    UpdateFacing(deltaTime, aimDirection);

    // 出現の大きさと回転の倍率を先に決める
    UpdateAppear(deltaTime);

    // 回転の速さを目標へ近づけてから、枠を回す（出現の間は速く回す）
    UpdateSpinSpeed(deltaTime, chargeRatio, isChainActive);
    float spin = spinScale_ * appearSpinMultiplier_;
    angleA_ = std::fmod(angleA_ + spinSpeedA_ * spin * deltaTime, kTwoPi);
    angleB_ = std::fmod(angleB_ + spinSpeedB_ * spin * deltaTime, kTwoPi);

    UpdatePulse(deltaTime);
}

void PlayerView::UpdateSpinSpeed(float deltaTime, float chargeRatio, bool isChainActive) {
    // チャージが溜まるほど遅くなる。連鎖中は速くなり、重なったら掛け合わせる
    float ratio = std::clamp(chargeRatio, 0.0f, 1.0f);
    float targetScale = 1.0f + (minChargeSpinScale_ - 1.0f) * ratio;
    if (isChainActive) {
        targetScale *= chainSpinScale_;
    }

    // フレームレートによらず同じ速さで追いつくよう、指数で近づける
    float follow = 1.0f - std::exp(-(std::max)(spinFollowSpeed_, 0.0f) * deltaTime);
    spinScale_ += (targetScale - spinScale_) * follow;
}

void PlayerView::UpdateFacing(float deltaTime, const Vector2& aimDirection) {
    // 狙いの向きが決まっていなければ、今の向きのまま
    if (aimDirection.x == 0.0f && aimDirection.y == 0.0f) {
        return;
    }

    // 先端はモデルの+Zなので、+Zを0とした角度にする（Y回転で+Zは(sin, cos)へ向く）
    float targetAngle = std::atan2(aimDirection.x, aimDirection.y);

    // 最短の回り方で追うため、差を-π〜πに巻く
    float difference = std::remainder(targetAngle - facingAngle_, kTwoPi);

    // フレームレートによらず同じ速さで追いつくよう、指数で近づける
    float follow = 1.0f - std::exp(-(std::max)(turnFollowSpeed_, 0.0f) * deltaTime);
    facingAngle_ = std::remainder(facingAngle_ + difference * follow, kTwoPi);
}

void PlayerView::PlayPulse() {
    pulseTimer_ = (std::max)(pulseTime_, 0.01f);
}

void PlayerView::UpdatePulse(float deltaTime) {
    // 出ていなければ元の大きさ
    if (pulseTimer_ <= 0.0f) {
        pulseMultiplier_ = 1.0f;
        return;
    }

    // 1 → pulseScale → 1 を、sinの山で滑らかにつなぐ
    pulseTimer_ = (std::max)(pulseTimer_ - deltaTime, 0.0f);
    float time = (std::max)(pulseTime_, 0.01f);
    float progress = 1.0f - pulseTimer_ / time;
    pulseMultiplier_ = 1.0f + (pulseScale_ - 1.0f) * std::sin(kPi * progress);
}

void PlayerView::PlayFlash() {
    flashTimer_ = (std::max)(flashTime_, 0.0f);

    // 被弾はUpdateの後に起きるため、すぐに色を変えてその瞬間から白く描く
    ApplyColors();
}

void PlayerView::UpdateFlash(float deltaTime) {
    flashTimer_ = (std::max)(flashTimer_ - deltaTime, 0.0f);
}

void PlayerView::PlayAppear() {
    isAppearing_ = true;
    appearTimer_ = 0.0f;

    // 最初の描画から大きさ0にする（Updateより先に描かれても見えないように）
    appearScale_ = 0.0f;
    appearSpinMultiplier_ = appearSpinScale_;
}

void PlayerView::UpdateAppear(float deltaTime) {
    if (!isAppearing_) {
        appearScale_ = 1.0f;
        appearSpinMultiplier_ = 1.0f;
        return;
    }
    appearTimer_ += deltaTime;

    // 大きさ: 待ち時間の後、ease out backで0から1を越えて1へ戻る
    float scaleT = (std::clamp)((appearTimer_ - appearDelay_) / (std::max)(appearTime_, 0.01f), 0.0f, 1.0f);
    float u = scaleT - 1.0f;
    appearScale_ = 1.0f + (appearOvershoot_ + 1.0f) * u * u * u + appearOvershoot_ * u * u;

    // 回転の速さ: 速い倍率から、ease out cubicで1へ落ち着く
    float spinT = (std::clamp)(appearTimer_ / (std::max)(appearSpinTime_, 0.01f), 0.0f, 1.0f);
    float v = 1.0f - spinT;
    appearSpinMultiplier_ = 1.0f + (appearSpinScale_ - 1.0f) * v * v * v;

    // 大きさも回転も落ち着いたら終える
    if (scaleT >= 1.0f && spinT >= 1.0f) {
        isAppearing_ = false;
        appearScale_ = 1.0f;
        appearSpinMultiplier_ = 1.0f;
    }
}

void PlayerView::ApplyColors() {
    // 閃光の間は、核と枠をまとめて閃光の色にする
    if (IsFlashing()) {
        core_.materialData_->color = flashColor_;
        frameA_.materialData_->color = flashColor_;
        frameB_.materialData_->color = flashColor_;
        return;
    }
    core_.materialData_->color = coreColor_;
    frameA_.materialData_->color = frameColor_;
    frameB_.materialData_->color = frameColor_;
}

void PlayerView::ApplyTransforms(const Vector3& position) {
    // 描く高さだけを上げる。位置そのものは変えない
    Vector3 center = { position.x, position.y + liftHeight_, position.z };
    Matrix4x4 move = Matrix4x4::MakeTranslateMatrix(center);
    Matrix4x4 facing = Matrix4x4::MakeRotateYMatrix(facingAngle_);
    float baseScale = viewScale_ * pulseMultiplier_ * appearScale_;

    // 核は狙いの向きへ向けるだけで、揺らさない（行列は左から順に適用される）
    core_.worldTransform_.SetWorldMatrix(Matrix4x4::MakeScaleMatrix({ baseScale, baseScale, baseScale }) * facing * move);

    // 枠の輪はXY平面なので、そのまま前後の軸（Z）に直交する。前後の軸まわりに回し、前後へずらしてから向ける
    frameA_.worldTransform_.SetWorldMatrix(MakeFrameMatrix(baseScale * frameScaleA_, angleA_, frameOffsetA_ * baseScale) * facing * move);
    frameB_.worldTransform_.SetWorldMatrix(MakeFrameMatrix(baseScale * frameScaleB_, angleB_, frameOffsetB_ * baseScale) * facing * move);
}

Matrix4x4 PlayerView::MakeFrameMatrix(float scale, float spinAngle, float offset) {
    return Matrix4x4::MakeScaleMatrix({ scale, scale, scale }) * Matrix4x4::MakeRotateZMatrix(spinAngle) *
        Matrix4x4::MakeTranslateMatrix({ 0.0f, 0.0f, offset });
}

void PlayerView::Draw(RenderQueue* renderQueue, const Vector3& position) {
    // 出現の前（大きさ0）は描かない。大きさ0の行列をレイトレーシングへ渡さないため
    constexpr float kMinVisibleScale = 0.001f;
    if (appearScale_ < kMinVisibleScale) {
        return;
    }

    ApplyTransforms(position);

    core_.DrawRaytracing(renderQueue);
    frameA_.DrawRaytracing(renderQueue);
    frameB_.DrawRaytracing(renderQueue);
}
