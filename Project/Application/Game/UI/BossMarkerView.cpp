#include "pch.h"
#include "BossMarkerView.h"
#include "FPSCounter.h"
#include "Application/Game/Camera/ScreenUtility.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>
using namespace GameEngine;

BossMarkerView::BossMarkerView(const Camera* camera, uint32_t faceTextureHandle, uint32_t rimTextureHandle, uint32_t glowTextureHandle) : camera_(camera) {
    if (camera_ == nullptr) {
        throw std::runtime_error("BossMarkerView: camera is null");
    }

    RegisterDebugParameters();

    // 光の輪・面・縁は同じ中心で重ねる。色はUpdateで掛ける
    glow_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, glowColor_);
    glow_->textureHandle_ = glowTextureHandle;
    face_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, faceColor_);
    face_->textureHandle_ = faceTextureHandle;
    rim_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, rimColor_);
    rim_->textureHandle_ = rimTextureHandle;
}

void BossMarkerView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterOverheadParameters();
    RegisterEdgeParameters();
    RegisterGlowParameters();
    debugParam_->Apply();
}

void BossMarkerView::RegisterOverheadParameters() {
    const std::string kOverheadGroup = "Overhead";

    debugParam_->Register("markerHeight", markerHeight_, 0, kOverheadGroup);
    debugParam_->Register("iconSize", iconSize_, 1, kOverheadGroup);
    debugParam_->Register("bobAmount", bobAmount_, 2, kOverheadGroup);
    debugParam_->Register("bobSpeed", bobSpeed_, 3, kOverheadGroup);
    debugParam_->Register("popTime", popTime_, 4, kOverheadGroup);
    debugParam_->Register("popOvershoot", popOvershoot_, 5, kOverheadGroup);
    debugParam_->Register("faceColor", faceColor_, 6, kOverheadGroup);
    debugParam_->Register("rimColor", rimColor_, 7, kOverheadGroup);
}

void BossMarkerView::RegisterEdgeParameters() {
    const std::string kEdgeGroup = "Edge";

    debugParam_->Register("outsideMargin", outsideMargin_, 0, kEdgeGroup);
    debugParam_->Register("edgeMargin", edgeMargin_, 1, kEdgeGroup);
    debugParam_->Register("edgeIconSize", edgeIconSize_, 2, kEdgeGroup);
    debugParam_->Register("hpAvoidMax", hpAvoidMax_, 3, kEdgeGroup);
    debugParam_->Register("panelAvoidMin", panelAvoidMin_, 4, kEdgeGroup);
}

void BossMarkerView::RegisterGlowParameters() {
    const std::string kGlowGroup = "Glow";

    debugParam_->Register("glowSizeRatio", glowSizeRatio_, 0, kGlowGroup);
    debugParam_->Register("glowPulseScale", glowPulseScale_, 1, kGlowGroup);
    debugParam_->Register("glowPulseAlpha", glowPulseAlpha_, 2, kGlowGroup);
    debugParam_->Register("glowPulseSpeed", glowPulseSpeed_, 3, kGlowGroup);
    debugParam_->Register("glowColor", glowColor_, 4, kGlowGroup);
}

void BossMarkerView::SetTarget(bool hasTarget, const Vector3& position, float visualScale) {
    // いなかった中ボスが出たら、弾んで出る演出を始める
    if (hasTarget && !hasTarget_) {
        popTimer_ = 0.0f;
    }

    hasTarget_ = hasTarget;
    targetPosition_ = position;
    targetVisualScale_ = visualScale;
}

void BossMarkerView::Update() {
    debugParam_->ApplyIfDirty();

    if (!hasTarget_) {
        return;
    }

    // 弾みと揺れと脈をゲームの時間で進める。位相は大きくなりすぎないよう1周で戻す
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    float deltaTime = FpsCounter::GetGameDeltaTime();
    popTimer_ += deltaTime;
    bobPhase_ = std::fmod(bobPhase_ + bobSpeed_ * deltaTime, kTwoPi);
    glowPhase_ = std::fmod(glowPhase_ + glowPulseSpeed_ * deltaTime, kTwoPi);
}

void BossMarkerView::PlaceMarker() {
    float popScale = CalcPopScale();

    // 目印を置きたい点は、中ボスの体の上端（見た目の大きさの2倍の高さ）からさらに上
    Vector3 markerPoint = { targetPosition_.x, targetVisualScale_ * 2.0f + markerHeight_, targetPosition_.z };
    Vector2 screen = ScreenUtility::WorldToScreen(*camera_, markerPoint);

    // 画面の中なら、頭の上でゆっくり上下させる
    if (!ScreenUtility::IsOutsideScreen(*camera_, markerPoint, outsideMargin_)) {
        Vector2 center = { screen.x, screen.y + std::sin(bobPhase_) * bobAmount_ };
        PlaceSprites(center, iconSize_ * popScale, 0.0f);
        return;
    }

    // 画面の外なら、画面の中心から中ボスの方へ伸ばした線が端と交わる所に置き、パネルとHPを避ける
    Vector2 screenCenter = { kScreenWidth * 0.5f, kScreenHeight * 0.5f };
    Vector2 direction = { screen.x - screenCenter.x, screen.y - screenCenter.y };
    if (direction.x == 0.0f && direction.y == 0.0f) {
        return;
    }
    Vector2 edgePoint = CalcEdgePoint(direction);
    edgePoint = PushOutOfRect(edgePoint, ExpandByIcon({ { 0.0f, 0.0f }, hpAvoidMax_ }));
    edgePoint = PushOutOfRect(edgePoint, ExpandByIcon({ panelAvoidMin_, { kScreenWidth, kScreenHeight } }));

    // 絵は先が下（画面の+Y）を向いているので、先が中ボスの方を向くように回す
    float angle = std::atan2(-direction.x, direction.y);
    PlaceSprites(edgePoint, edgeIconSize_ * popScale, angle);
}

float BossMarkerView::CalcPopScale() const {
    // ease out back: 0から始まって1を越え、1へ戻る。越える大きさはpopOvershootで決まる
    float t = (std::clamp)(popTimer_ / (std::max)(popTime_, 0.01f), 0.0f, 1.0f);
    float u = t - 1.0f;
    return 1.0f + (popOvershoot_ + 1.0f) * u * u * u + popOvershoot_ * u * u;
}

Vector2 BossMarkerView::CalcEdgePoint(const Vector2& direction) const {
    // 内側の四角の半分の大きさ。端からの距離が画面の半分を越えても、中心より内側へは行かない
    float halfWidth = (std::max)(kScreenWidth * 0.5f - edgeMargin_, 0.0f);
    float halfHeight = (std::max)(kScreenHeight * 0.5f - edgeMargin_, 0.0f);

    // 縦と横のうち、先に縁へ届く方の倍率で伸ばす
    float scaleX = (direction.x != 0.0f) ? halfWidth / std::abs(direction.x) : FLT_MAX;
    float scaleY = (direction.y != 0.0f) ? halfHeight / std::abs(direction.y) : FLT_MAX;
    float scale = (std::min)(scaleX, scaleY);
    return { kScreenWidth * 0.5f + direction.x * scale, kScreenHeight * 0.5f + direction.y * scale };
}

BossMarkerView::ScreenRect BossMarkerView::ExpandByIcon(const ScreenRect& rect) const {
    float half = edgeIconSize_ * 0.5f;
    return { { rect.min.x - half, rect.min.y - half }, { rect.max.x + half, rect.max.y + half } };
}

Vector2 BossMarkerView::PushOutOfRect(const Vector2& point, const ScreenRect& rect) const {
    // 四角の外なら、そのまま
    bool isInside = point.x > rect.min.x && point.x < rect.max.x && point.y > rect.min.y && point.y < rect.max.y;
    if (!isInside) {
        return point;
    }

    // 点が乗っている縁を調べる（上下の縁なら横へ、左右の縁なら縦へ動かす）
    float left = edgeMargin_;
    float right = kScreenWidth - edgeMargin_;
    float top = edgeMargin_;
    float bottom = kScreenHeight - edgeMargin_;
    bool isOnHorizontalEdge = std::abs(point.y - top) <= kEdgeEpsilon || std::abs(point.y - bottom) <= kEdgeEpsilon;
    bool isOnVerticalEdge = std::abs(point.x - left) <= kEdgeEpsilon || std::abs(point.x - right) <= kEdgeEpsilon;

    // 縁に沿って、四角の外の縁のうち近い方へ寄せる。内側の四角を出る候補は使わない
    Vector2 best = point;
    float bestDistance = FLT_MAX;
    if (isOnHorizontalEdge) {
        for (float x : { rect.min.x, rect.max.x }) {
            float distance = std::abs(x - point.x);
            if (x >= left && x <= right && distance < bestDistance) {
                best = { x, point.y };
                bestDistance = distance;
            }
        }
    }
    if (isOnVerticalEdge) {
        for (float y : { rect.min.y, rect.max.y }) {
            float distance = std::abs(y - point.y);
            if (y >= top && y <= bottom && distance < bestDistance) {
                best = { point.x, y };
                bestDistance = distance;
            }
        }
    }
    return best;
}

void BossMarkerView::PlaceSprites(const Vector2& center, float size, float angle) {
    // 光の輪は丸いので回さず、脈に合わせて大きさと濃さを同時に変える
    float pulse = std::sin(glowPhase_);
    float glowSize = size * glowSizeRatio_ * (1.0f + glowPulseScale_ * pulse);
    float glowAlpha = (std::clamp)(glowColor_.w + glowPulseAlpha_ * pulse, 0.0f, 1.0f);
    glow_->position_ = center;
    glow_->size_ = { glowSize, glowSize };
    glow_->color_ = { glowColor_.x, glowColor_.y, glowColor_.z, glowAlpha };
    glow_->Update();

    face_->position_ = center;
    face_->size_ = { size, size };
    face_->rotate_ = angle;
    face_->color_ = faceColor_;
    face_->Update();

    rim_->position_ = center;
    rim_->size_ = { size, size };
    rim_->rotate_ = angle;
    rim_->color_ = rimColor_;
    rim_->Update();
}

void BossMarkerView::Draw() {
    if (!isVisible_ || !hasTarget_) {
        return;
    }

    // カメラはシーンの更新の最後に動くので、描く直前の最新のカメラと中ボスの位置で置く
    PlaceMarker();

    // 光の輪、面、縁の順に上へ重なる（エンジンの保証ではなく、現在の描画の順）
    renderQueue_->SubmitSprite(glow_.get());
    renderQueue_->SubmitSprite(face_.get());
    renderQueue_->SubmitSprite(rim_.get());
}
