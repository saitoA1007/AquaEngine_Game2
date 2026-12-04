#include "pch.h"
#include "SceneCurtainView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>
using namespace GameEngine;

namespace {
    // 辺の番号
    constexpr uint32_t kTopEdge = 0;
    constexpr uint32_t kBottomEdge = 1;
    constexpr uint32_t kLeftEdge = 2;
    constexpr uint32_t kRightEdge = 3;

    // 幕の画像の名前（Resources/Textures/UI/Curtain）と、かけらに流用する画像の名前（Resources/Textures/UI/PhaseBanner）
    const char* kWhiteTextureName = "white2x2.png";
    const char* kFrostEdgeTextureName = "CurtainFrostEdge.png";
    const char* kFrostFaceTextureName = "CurtainFrostFace.png";
    const char* kCrackTextureName = "CurtainCrack.png";
    const std::array<const char*, 4> kShardTextureNames = { "PhaseShard01.png", "PhaseShard02.png", "PhaseShard03.png", "PhaseShard04.png" };
}

SceneCurtainView::SceneCurtainView(const SceneCurtainTextures& textures)
    : shardTextureHandles_(textures.shards) {
    if (shardTextureHandles_.empty()) {
        throw std::runtime_error("SceneCurtainView: shard textures are empty");
    }

    RegisterDebugParameters();
    CreateSprites(textures);

    // 前のシーンが閉じたまま切り替わっていれば、閉じた幕から始める（開くのはシーンが決める）
    if (isCarriedClosed_) {
        state_ = State::kClosed;
        progress_ = 1.0f;
        PlaceFrost(progress_);
    }
}

SceneCurtainTextures SceneCurtainView::LoadTextures(TextureManager* textureManager) {
    SceneCurtainTextures textures;
    // 白い画像はエンジンが最初に読み込むため、ハンドルが0になりうる（0を失敗と判定できない）ので確認しない
    textures.white = textureManager->GetHandleByName(kWhiteTextureName);
    textures.frostEdge = textureManager->GetHandleByName(kFrostEdgeTextureName);
    textures.frostFace = textureManager->GetHandleByName(kFrostFaceTextureName);
    textures.crack = textureManager->GetHandleByName(kCrackTextureName);
    for (const char* name : kShardTextureNames) {
        textures.shards.push_back(textureManager->GetHandleByName(name));
    }

    // 画像は取得できないと0が返るため、0でないことを確認する
    assert(textures.frostEdge != 0);
    assert(textures.frostFace != 0);
    assert(textures.crack != 0);
    for (uint32_t handle : textures.shards) {
        assert(handle != 0);
    }
    return textures;
}

void SceneCurtainView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterTimeParameters();
    RegisterLookParameters();
    RegisterShardParameters();
    debugParam_->Apply();
}

void SceneCurtainView::RegisterTimeParameters() {
    const std::string kTimeGroup = "Time";
    debugParam_->Register("closeTime", closeTime_, 0, kTimeGroup);
    debugParam_->Register("openTime", openTime_, 1, kTimeGroup);
    debugParam_->Register("crackTime", crackTime_, 2, kTimeGroup);
}

void SceneCurtainView::RegisterLookParameters() {
    const std::string kLookGroup = "Look";
    debugParam_->Register("curtainColor", curtainColor_, 0, kLookGroup);
    debugParam_->Register("frostColor", frostColor_, 1, kLookGroup);
    debugParam_->Register("faceColor", faceColor_, 2, kLookGroup);
    debugParam_->Register("crackColor", crackColor_, 3, kLookGroup);
    debugParam_->Register("frostHeight", frostHeight_, 4, kLookGroup);
    debugParam_->Register("fillRatio", fillRatio_, 5, kLookGroup);
    debugParam_->Register("faceStart", faceStart_, 6, kLookGroup);
}

void SceneCurtainView::RegisterShardParameters() {
    const std::string kShardGroup = "Shard";
    debugParam_->Register("shardCount", shardCount_, 0, kShardGroup);
    debugParam_->Register("shardSize", shardSize_, 1, kShardGroup);
    debugParam_->Register("shardSpeed", shardSpeed_, 2, kShardGroup);
    debugParam_->Register("shardSpin", shardSpin_, 3, kShardGroup);
    debugParam_->Register("shardEndScale", shardEndScale_, 4, kShardGroup);
    debugParam_->Register("shardColorA", shardColorA_, 5, kShardGroup);
    debugParam_->Register("shardColorB", shardColorB_, 6, kShardGroup);
}

void SceneCurtainView::CreateSprites(const SceneCurtainTextures& textures) {
    // 辺の絵は、辺の中央を基準に置き、回して内側へ伸ばす
    for (Edge& edge : edges_) {
        edge.fill = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.0f }, curtainColor_);
        edge.fill->textureHandle_ = textures.white;
        edge.frost = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.0f }, frostColor_);
        edge.frost->textureHandle_ = textures.frostEdge;
    }

    // 全面の地・模様・割れ目は画面の中心を基準にする
    Vector2 center = { kScreenWidth * 0.5f, kScreenHeight * 0.5f };
    Vector2 screenSize = { kScreenWidth, kScreenHeight };
    fullFill_ = std::make_unique<Sprite>(center, screenSize, Vector2{ 0.5f, 0.5f }, curtainColor_);
    fullFill_->textureHandle_ = textures.white;
    face_ = std::make_unique<Sprite>(center, screenSize, Vector2{ 0.5f, 0.5f }, faceColor_);
    face_->textureHandle_ = textures.frostFace;
    crack_ = std::make_unique<Sprite>(center, screenSize, Vector2{ 0.5f, 0.5f }, crackColor_);
    crack_->textureHandle_ = textures.crack;

    // かけらは開くときに途中で作らないよう、最大数だけ先に作る
    for (Shard& shard : shards_) {
        shard.sprite = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
        shard.sprite->textureHandle_ = shardTextureHandles_.front();
    }
}

void SceneCurtainView::Close() {
    if (state_ == State::kClosed) {
        return;
    }

    // 開いていく途中なら、何もない所から閉じ直す
    if (state_ == State::kOpening) {
        progress_ = 0.0f;
    }

    // 残りの進み具合の分だけの時間で閉じ切る
    StartClosing(1.0f, closeTime_ * (1.0f - progress_));
}

void SceneCurtainView::CloseTo(float progress, float time) {
    float target = (std::clamp)(progress, 0.0f, 1.0f);
    if (state_ == State::kClosed || state_ == State::kOpening || target <= progress_) {
        return;
    }
    StartClosing(target, time);
}

void SceneCurtainView::StartClosing(float target, float time) {
    state_ = State::kClosing;
    segmentStart_ = progress_;
    segmentTarget_ = target;
    segmentTime_ = (std::max)(time, 0.01f);
    segmentTimer_ = 0.0f;
    activeShardCount_ = 0;
}

void SceneCurtainView::Open() {
    if (state_ != State::kClosed) {
        return;
    }

    // 開き始めたら、次のシーン切り替えまで「閉じたまま」ではなくなる
    state_ = State::kOpening;
    openTimer_ = 0.0f;
    isCarriedClosed_ = false;
    StartShards();
}

float SceneCurtainView::GetRemainingCloseTime() const {
    if (state_ != State::kClosing) {
        return 0.0f;
    }
    return (std::max)(segmentTime_ - segmentTimer_, 0.0f);
}

float SceneCurtainView::GetTextAlpha() const {
    switch (state_) {
    case State::kOpened:
        return 1.0f;
    case State::kClosing:
    case State::kHolding:
        return (std::clamp)(1.0f - progress_, 0.0f, 1.0f);
    default:
        // 閉じ切っている間と開いていく間は、文字を幕の上に出さない
        return 0.0f;
    }
}

void SceneCurtainView::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で進める（ヒットストップやゲームオーバーの停止中も動く）
    float deltaTime = FpsCounter::GetDeltaTime();
    switch (state_) {
    case State::kClosing:
        UpdateClosing(deltaTime);
        PlaceFrost(progress_);
        break;
    case State::kHolding:
    case State::kClosed:
        PlaceFrost(progress_);
        break;
    case State::kOpening:
        UpdateOpening(deltaTime);
        PlaceFrost(1.0f);
        PlaceCrack();
        PlaceShards();
        break;
    default:
        break;
    }
}

void SceneCurtainView::UpdateClosing(float deltaTime) {
    segmentTimer_ += deltaTime;
    float t = (std::min)(segmentTimer_ / segmentTime_, 1.0f);
    progress_ = segmentStart_ + (segmentTarget_ - segmentStart_) * EaseInOut(t);
    if (t < 1.0f) {
        return;
    }

    // 目標に届いた。閉じ切りなら、次のシーンへ「閉じたまま」を引き継ぐ
    progress_ = segmentTarget_;
    if (progress_ >= 1.0f) {
        state_ = State::kClosed;
        isCarriedClosed_ = true;
        return;
    }
    state_ = State::kHolding;
}

void SceneCurtainView::UpdateOpening(float deltaTime) {
    openTimer_ += deltaTime;
    if (openTimer_ < openTime_) {
        return;
    }
    state_ = State::kOpened;
    progress_ = 0.0f;
    activeShardCount_ = 0;
}

float SceneCurtainView::EaseInOut(float t) {
    float clamped = (std::clamp)(t, 0.0f, 1.0f);
    if (clamped < 0.5f) {
        return 4.0f * clamped * clamped * clamped;
    }
    float u = -2.0f * clamped + 2.0f;
    return 1.0f - u * u * u * 0.5f;
}

void SceneCurtainView::PlaceFrost(float progress) {
    // 霜の模様は閉じ切りの近くで濃くなり、そのぶん四辺の霜の帯は薄れる（閉じ切ると中央に帯が残らないように）
    float faceRange = (std::max)(1.0f - faceStart_, 0.01f);
    float faceRatio = (std::clamp)((progress - faceStart_) / faceRange, 0.0f, 1.0f);

    // 霜の先端の深さ。進み具合1で、紺の地が画面の中央まで届く
    float fillOffset = frostHeight_ * fillRatio_;
    float verticalDepth = progress * (kScreenHeight * 0.5f + fillOffset);
    float horizontalDepth = progress * (kScreenWidth * 0.5f + fillOffset);
    constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;
    PlaceEdge(edges_[kTopEdge], { kScreenWidth * 0.5f, 0.0f }, 0.0f, kScreenWidth, verticalDepth);
    PlaceEdge(edges_[kBottomEdge], { kScreenWidth * 0.5f, kScreenHeight }, std::numbers::pi_v<float>, kScreenWidth, verticalDepth);
    PlaceEdge(edges_[kLeftEdge], { 0.0f, kScreenHeight * 0.5f }, -kHalfPi, kScreenHeight, horizontalDepth);
    PlaceEdge(edges_[kRightEdge], { kScreenWidth, kScreenHeight * 0.5f }, kHalfPi, kScreenHeight, horizontalDepth);
    for (Edge& edge : edges_) {
        edge.frost->color_ = { frostColor_.x, frostColor_.y, frostColor_.z, frostColor_.w * (1.0f - faceRatio) };
        edge.frost->Update();
    }

    fullFill_->color_ = curtainColor_;
    fullFill_->Update();
    face_->color_ = { faceColor_.x, faceColor_.y, faceColor_.z, faceColor_.w * faceRatio };
    face_->Update();
}

void SceneCurtainView::PlaceEdge(Edge& edge, const Vector2& origin, float rotate, float length, float depth) {
    // 回した絵の下向き（0, 1）が内側を向く。その向きへずらして霜の帯を置く
    Vector2 inward = { -std::sin(rotate), std::cos(rotate) };
    float fillDepth = (std::max)(depth - frostHeight_ * fillRatio_, 0.0f);
    float frostStart = depth - frostHeight_;

    edge.fill->position_ = origin;
    edge.fill->rotate_ = rotate;
    edge.fill->size_ = { length, fillDepth };
    edge.fill->color_ = curtainColor_;
    edge.fill->Update();

    edge.frost->position_ = { origin.x + inward.x * frostStart, origin.y + inward.y * frostStart };
    edge.frost->rotate_ = rotate;
    edge.frost->size_ = { length, frostHeight_ };
}

void SceneCurtainView::PlaceCrack() {
    // 割れ目は中央から外へ走る。小さい所から画面の大きさまで広げる（走り終えたら幕と一緒に消える）
    constexpr float kCrackStartScale = 0.2f; // 走り始めの大きさの倍率（中央の小さな割れから始める）
    float t = (std::clamp)(openTimer_ / (std::max)(crackTime_, 0.01f), 0.0f, 1.0f);
    float scale = kCrackStartScale + (1.0f - kCrackStartScale) * (1.0f - (1.0f - t) * (1.0f - t));
    crack_->size_ = { kScreenWidth * scale, kScreenHeight * scale };
    crack_->color_ = crackColor_;
    crack_->Update();
}

float SceneCurtainView::RandomRange(float min, float max) {
    std::uniform_real_distribution<float> distribution((std::min)(min, max), (std::max)(min, max));
    return distribution(random_);
}

void SceneCurtainView::StartShards() {
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    constexpr float kCenterRadius = 1.0f; // 中心とほぼ重なったと見なす距離（px）。向きを乱数で決める
    activeShardCount_ = (std::clamp)(shardCount_, 0, kMaxShards);

    // 画面全体のどこかから、画面の中心から外へ向けて飛ばす
    Vector2 center = { kScreenWidth * 0.5f, kScreenHeight * 0.5f };
    std::uniform_int_distribution<size_t> textureIndex(0, shardTextureHandles_.size() - 1);
    for (int32_t i = 0; i < activeShardCount_; ++i) {
        Shard& shard = shards_[static_cast<size_t>(i)];
        shard.start = { RandomRange(0.0f, kScreenWidth), RandomRange(0.0f, kScreenHeight) };

        Vector2 offset = shard.start - center;
        float length = std::sqrt(offset.x * offset.x + offset.y * offset.y);
        float directionAngle = (length > kCenterRadius) ? std::atan2(offset.y, offset.x) : RandomRange(0.0f, kTwoPi);
        float speed = RandomRange(shardSpeed_.x, shardSpeed_.y);
        shard.velocity = { std::cos(directionAngle) * speed, std::sin(directionAngle) * speed };

        shard.size = RandomRange(shardSize_.x, shardSize_.y);
        shard.angle = RandomRange(0.0f, kTwoPi);
        shard.spin = RandomRange(-shardSpin_, shardSpin_);

        // 色は幕の紺と霜の水色を交互に、形は乱数で選ぶ
        shard.color = (i % 2 == 0) ? shardColorA_ : shardColorB_;
        shard.sprite->textureHandle_ = shardTextureHandles_[textureIndex(random_)];
    }
}

void SceneCurtainView::PlaceShards() {
    // 幕が消えてから、かけらが消えるまでの時間で進める
    float lifeTime = (std::max)(openTime_ - crackTime_, 0.01f);
    float elapsed = (std::clamp)(openTimer_ - crackTime_, 0.0f, lifeTime);
    float progress = elapsed / lifeTime;
    float scale = 1.0f + (shardEndScale_ - 1.0f) * progress;

    for (int32_t i = 0; i < activeShardCount_; ++i) {
        Shard& shard = shards_[static_cast<size_t>(i)];
        Sprite* sprite = shard.sprite.get();
        sprite->position_ = { shard.start.x + shard.velocity.x * elapsed, shard.start.y + shard.velocity.y * elapsed };
        sprite->size_ = { shard.size * scale, shard.size * scale };
        sprite->rotate_ = shard.angle + shard.spin * elapsed;
        sprite->color_ = { shard.color.x, shard.color.y, shard.color.z, shard.color.w * (1.0f - progress) };
        sprite->Update();
    }
}

void SceneCurtainView::Draw() {
    if (state_ == State::kOpened) {
        return;
    }

    // 幕が消えた後は、飛び散るかけらだけを描く
    if (state_ == State::kOpening && IsCrackFinished()) {
        for (int32_t i = 0; i < activeShardCount_; ++i) {
            renderQueue_->SubmitSprite(shards_[static_cast<size_t>(i)].sprite.get());
        }
        return;
    }

    // 閉じ切っていれば全面の地、途中なら四辺の地と霜。その上に霜の模様を重ねる
    if (progress_ >= 1.0f) {
        renderQueue_->SubmitSprite(fullFill_.get());
    } else {
        for (Edge& edge : edges_) {
            renderQueue_->SubmitSprite(edge.fill.get());
        }
        for (Edge& edge : edges_) {
            renderQueue_->SubmitSprite(edge.frost.get());
        }
    }
    renderQueue_->SubmitSprite(face_.get());

    // 開き始めは、閉じた幕の上に割れ目が走る
    if (state_ == State::kOpening) {
        renderQueue_->SubmitSprite(crack_.get());
    }
}
