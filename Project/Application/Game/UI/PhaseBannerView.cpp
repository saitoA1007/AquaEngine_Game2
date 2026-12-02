#include "pch.h"
#include "PhaseBannerView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

PhaseBannerView::PhaseBannerView(FontManager* fontManager, uint32_t burstTextureHandle, const std::vector<uint32_t>& shardTextureHandles)
    : shardTextureHandles_(shardTextureHandles) {
    // フォントとかけらの画像がなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }
    if (shardTextureHandles_.empty()) {
        throw std::runtime_error("PhaseBannerView: shard textures are empty");
    }

    RegisterDebugParameters();

    // 上の小さな文字と大きな文字は中心を基準にする。分母は左端の中央を基準にして、大きな文字の右に並べる
    label_ = std::make_unique<OutlinedText>(font, kPhaseText, kMaxLength);
    label_->SetAnchor({ 0.5f, 0.5f });
    big_ = std::make_unique<OutlinedText>(font, kPhaseText, kMaxLength);
    big_->SetAnchor({ 0.5f, 0.5f });
    total_ = std::make_unique<OutlinedText>(font, "", kMaxLength);
    total_->SetAnchor({ 0.0f, 0.5f });

    // 破裂は文字の後ろに、大きな文字と同じ中心で置く
    burst_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
    burst_->textureHandle_ = burstTextureHandle;

    // かけらは割れたときに途中で作らないよう、最大数だけ先に作る。画像は割れるときに乱数で選ぶ
    for (Shard& shard : shards_) {
        shard.sprite = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
        shard.sprite->textureHandle_ = shardTextureHandles_.front();
    }
}

void PhaseBannerView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterTimeParameters();
    RegisterLayoutParameters();
    RegisterLookParameters();
    RegisterShardParameters();
    debugParam_->Apply();
}

void PhaseBannerView::RegisterTimeParameters() {
    const std::string kTimeGroup = "Time";

    debugParam_->Register("popTime", popTime_, 0, kTimeGroup);
    debugParam_->Register("popOvershoot", popOvershoot_, 1, kTimeGroup);
    debugParam_->Register("spreadTime", spreadTime_, 2, kTimeGroup);
    debugParam_->Register("holdTime", holdTime_, 3, kTimeGroup);
    debugParam_->Register("fadeTime", fadeTime_, 4, kTimeGroup);
}

void PhaseBannerView::RegisterLayoutParameters() {
    const std::string kLayoutGroup = "Layout";

    debugParam_->Register("center", center_, 0, kLayoutGroup);
    debugParam_->Register("numberFontSize", numberFontSize_, 1, kLayoutGroup);
    debugParam_->Register("finalFontSize", finalFontSize_, 2, kLayoutGroup);
    debugParam_->Register("labelFontSize", labelFontSize_, 3, kLayoutGroup);
    debugParam_->Register("totalFontSize", totalFontSize_, 4, kLayoutGroup);
    debugParam_->Register("labelOffsetRatio", labelOffsetRatio_, 5, kLayoutGroup);
    debugParam_->Register("totalOffsetRatio", totalOffsetRatio_, 6, kLayoutGroup);
    debugParam_->Register("letterSpacing", letterSpacing_, 7, kLayoutGroup);
    debugParam_->Register("spreadSpacing", spreadSpacing_, 8, kLayoutGroup);
}

void PhaseBannerView::RegisterLookParameters() {
    const std::string kLookGroup = "Look";

    debugParam_->Register("burstSizeRatio", burstSizeRatio_, 0, kLookGroup);
    debugParam_->Register("textColor", textColor_, 1, kLookGroup);
    debugParam_->Register("outlineColor", outlineColor_, 2, kLookGroup);
    debugParam_->Register("shadowColor", shadowColor_, 3, kLookGroup);
    debugParam_->Register("burstColor", burstColor_, 4, kLookGroup);
    debugParam_->Register("outlineRatio", outlineRatio_, 5, kLookGroup);
    debugParam_->Register("shadowRatio", shadowRatio_, 6, kLookGroup);
}

void PhaseBannerView::RegisterShardParameters() {
    const std::string kShardGroup = "Shard";

    debugParam_->Register("shardCount", shardCount_, 0, kShardGroup);
    debugParam_->Register("shardSpeed", shardSpeed_, 1, kShardGroup);
    debugParam_->Register("shardSize", shardSize_, 2, kShardGroup);
    debugParam_->Register("shardSpin", shardSpin_, 3, kShardGroup);
    debugParam_->Register("shardLifeTime", shardLifeTime_, 4, kShardGroup);
    debugParam_->Register("shardEndScale", shardEndScale_, 5, kShardGroup);
    debugParam_->Register("shardColorA", shardColorA_, 6, kShardGroup);
    debugParam_->Register("shardColorB", shardColorB_, 7, kShardGroup);
}

void PhaseBannerView::Show(int32_t phase, int32_t phaseCount, float delay) {
    // 最後のフェーズは「FINAL」と大きな「PHASE」、それ以外は「PHASE」と大きな数字と「/ 数」
    isFinal_ = phase >= phaseCount;
    label_->SetText(isFinal_ ? kFinalText : kPhaseText);
    big_->SetText(isFinal_ ? kPhaseText : std::to_string(phase));
    total_->SetText("/ " + std::to_string(phaseCount));

    isActive_ = true;
    hasAppeared_ = false;
    isShattered_ = false;
    activeShardCount_ = 0;
    delayTimer_ = (std::max)(delay, 0.0f);
    timer_ = 0.0f;

    // 待ち時間が0でも、次の更新までの1回の描画で前の表示の大きさが出ないよう、ここで反映しておく
    layout_ = PlaceTexts();
    PlaceBurst();
}

void PhaseBannerView::Update() {
    debugParam_->ApplyIfDirty();

    if (!isActive_) {
        return;
    }

    // 待ち時間を数え、過ぎた分から表示の時間を進める
    float deltaTime = FpsCounter::GetGameDeltaTime();
    if (delayTimer_ > 0.0f) {
        delayTimer_ -= deltaTime;
        if (delayTimer_ > 0.0f) {
            return;
        }
        deltaTime = -delayTimer_;
        delayTimer_ = 0.0f;
    }

    // 文字が出た瞬間に、足元の衝撃波などを出してもらう
    if (!hasAppeared_) {
        hasAppeared_ = true;
        if (appearCallback_) {
            appearCallback_();
        }
    }
    timer_ += deltaTime;

    // 破裂もかけらも消える時間を過ぎたら、表示を終える
    if (timer_ >= holdTime_ + (std::max)(fadeTime_, shardLifeTime_)) {
        isActive_ = false;
        return;
    }

    // とどまる時間を過ぎたら、最後に置いた文字の範囲で割る
    if (!isShattered_ && timer_ >= holdTime_) {
        Shatter();
    }

    if (!isShattered_) {
        layout_ = PlaceTexts();
    }
    PlaceBurst();
    if (isShattered_) {
        PlaceShards();
    }
}

float PhaseBannerView::CalcPopScale() const {
    // ease out back: 0から始まって1を越え、1へ戻る。越える大きさはpopOvershootで決まる
    float t = (std::clamp)(timer_ / (std::max)(popTime_, 0.01f), 0.0f, 1.0f);
    float u = t - 1.0f;
    return 1.0f + (popOvershoot_ + 1.0f) * u * u * u + popOvershoot_ * u * u;
}

float PhaseBannerView::CalcSpreadProgress() const {
    // ease out cubic: 速く詰まり始めて、ゆっくり止まる
    float t = (std::clamp)(timer_ / (std::max)(spreadTime_, 0.01f), 0.0f, 1.0f);
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

OutlinedText::Style PhaseBannerView::MakeStyle() const {
    OutlinedText::Style style;
    style.color = textColor_;
    style.outlineColor = outlineColor_;
    style.shadowColor = shadowColor_;
    style.outlineRatio = outlineRatio_;
    style.shadowRatio = shadowRatio_;
    return style;
}

PhaseBannerView::Layout PhaseBannerView::PlaceTexts() {
    OutlinedText::Style style = MakeStyle();
    float popScale = CalcPopScale();
    float spreadProgress = CalcSpreadProgress();
    float spacing = letterSpacing_ + spreadSpacing_ * (1.0f - spreadProgress);

    // 大きな文字は弾みの分だけ大きさを変える。最後のフェーズの「PHASE」は字の間も詰める。大きさが0だと幅が測れないので少しだけ残す
    float bigBaseSize = isFinal_ ? finalFontSize_ : numberFontSize_;
    float bigSize = (std::max)(bigBaseSize * popScale, 1.0f);
    big_->SetFontSize(bigSize);
    big_->SetLetterSpacing(isFinal_ ? spacing : 0.0f);
    big_->Update(center_, style, 1.0f);
    Vector2 bigTextSize = big_->GetSize();

    // 上の小さな文字は弾まず、字の間を詰めながら薄い所から濃くする。高さは弾む前の大きな文字に合わせる
    Vector2 labelCenter = { center_.x, center_.y - bigBaseSize * labelOffsetRatio_ };
    label_->SetFontSize(labelFontSize_);
    label_->SetLetterSpacing(spacing);
    label_->Update(labelCenter, style, spreadProgress);
    Vector2 labelTextSize = label_->GetSize();

    // 分母は大きな文字の右下に置き、大きな文字と一緒に弾む。破裂は大きな文字の中心に置くので、幅は左右に同じだけ足す
    float groupWidth = bigTextSize.x;
    if (!isFinal_) {
        float totalSize = (std::max)(totalFontSize_ * popScale, 1.0f);
        Vector2 totalPosition = { center_.x + bigTextSize.x * 0.5f + bigSize * totalOffsetRatio_.x, center_.y + bigSize * totalOffsetRatio_.y };
        total_->SetFontSize(totalSize);
        total_->Update(totalPosition, style, 1.0f);
        groupWidth += (bigSize * totalOffsetRatio_.x + total_->GetSize().x) * 2.0f;
    }

    // 文字のあった範囲（かけらを散らす範囲）。上は小さな文字の上端、下は大きな文字の下端
    Layout layout;
    float halfWidth = (std::max)(groupWidth, labelTextSize.x) * 0.5f;
    layout.min = { center_.x - halfWidth, labelCenter.y - labelTextSize.y * 0.5f };
    layout.max = { center_.x + halfWidth, center_.y + bigTextSize.y * 0.5f };
    layout.bigFontSize = bigSize;
    layout.groupWidth = groupWidth;
    return layout;
}

void PhaseBannerView::PlaceBurst() {
    // 割れた後は、割れたときの大きさのまま薄れる
    float alpha = 1.0f;
    if (isShattered_) {
        alpha = (std::max)(1.0f - (timer_ - holdTime_) / (std::max)(fadeTime_, 0.01f), 0.0f);
    }

    burst_->position_ = center_;
    burst_->size_ = { layout_.groupWidth * burstSizeRatio_.x, layout_.bigFontSize * burstSizeRatio_.y };
    burst_->color_ = { burstColor_.x, burstColor_.y, burstColor_.z, burstColor_.w * alpha };
    burst_->Update();
}

float PhaseBannerView::RandomRange(float min, float max) {
    std::uniform_real_distribution<float> distribution((std::min)(min, max), (std::max)(min, max));
    return distribution(random_);
}

void PhaseBannerView::Shatter() {
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    isShattered_ = true;
    activeShardCount_ = (std::clamp)(shardCount_, 0, kMaxShards);

    // 文字のあった範囲のどこかから、範囲の中心から外へ向けて飛ばす
    Vector2 rangeCenter = { (layout_.min.x + layout_.max.x) * 0.5f, (layout_.min.y + layout_.max.y) * 0.5f };
    std::uniform_int_distribution<size_t> textureIndex(0, shardTextureHandles_.size() - 1);
    for (int32_t i = 0; i < activeShardCount_; ++i) {
        Shard& shard = shards_[static_cast<size_t>(i)];
        shard.start = { RandomRange(layout_.min.x, layout_.max.x), RandomRange(layout_.min.y, layout_.max.y) };

        // 中心からの向き。中心とほぼ重なったら、向きを乱数で決める
        Vector2 offset = shard.start - rangeCenter;
        float length = std::sqrt(offset.x * offset.x + offset.y * offset.y);
        float directionAngle = (length > 1.0f) ? std::atan2(offset.y, offset.x) : RandomRange(0.0f, kTwoPi);
        float speed = RandomRange(shardSpeed_.x, shardSpeed_.y);
        shard.velocity = { std::cos(directionAngle) * speed, std::sin(directionAngle) * speed };

        shard.size = RandomRange(shardSize_.x, shardSize_.y);
        shard.angle = RandomRange(0.0f, kTwoPi);
        shard.spin = RandomRange(-shardSpin_, shardSpin_);

        // 色は水色と白を交互に、形は乱数で選ぶ
        shard.color = (i % 2 == 0) ? shardColorA_ : shardColorB_;
        shard.sprite->textureHandle_ = shardTextureHandles_[textureIndex(random_)];
    }
}

void PhaseBannerView::PlaceShards() {
    // 速さは一定の割合で落ち、消えるときに0になる。そのときの進んだ距離は 速さ×(t - t²/(2×寿命))
    float lifeTime = (std::max)(shardLifeTime_, 0.01f);
    float elapsed = (std::clamp)(timer_ - holdTime_, 0.0f, lifeTime);
    float progress = elapsed / lifeTime;
    float moved = elapsed - elapsed * elapsed / (2.0f * lifeTime);
    float scale = 1.0f + (shardEndScale_ - 1.0f) * progress;

    for (int32_t i = 0; i < activeShardCount_; ++i) {
        Shard& shard = shards_[static_cast<size_t>(i)];
        Sprite* sprite = shard.sprite.get();
        sprite->position_ = { shard.start.x + shard.velocity.x * moved, shard.start.y + shard.velocity.y * moved };
        sprite->size_ = { shard.size * scale, shard.size * scale };
        sprite->rotate_ = shard.angle + shard.spin * elapsed;
        sprite->color_ = { shard.color.x, shard.color.y, shard.color.z, shard.color.w * (1.0f - progress) };
        sprite->Update();
    }
}

void PhaseBannerView::Draw() {
    // 待ち時間の間と、隠している間は描かない
    if (!isActive_ || delayTimer_ > 0.0f || !isVisible_) {
        return;
    }

    // 破裂は文字とかけらより下に描かれる（エンジンの保証ではなく、現在の描画の順）
    renderQueue_->SubmitSprite(burst_.get());

    // 割れた後は、文字の代わりにかけらを描く
    if (isShattered_) {
        for (int32_t i = 0; i < activeShardCount_; ++i) {
            renderQueue_->SubmitSprite(shards_[static_cast<size_t>(i)].sprite.get());
        }
        return;
    }

    label_->Submit(renderQueue_);
    if (!isFinal_) {
        total_->Submit(renderQueue_);
    }
    big_->Submit(renderQueue_);
}
