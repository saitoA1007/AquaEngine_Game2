#include "pch.h"
#include "PhaseBannerView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <stdexcept>
using namespace GameEngine;

PhaseBannerView::PhaseBannerView(FontManager* fontManager, uint32_t burstTextureHandle) {
    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();

    // 文字は中心を基準にする。破裂は文字の後ろに同じ中心で置く
    text_ = std::make_unique<OutlinedText>(font, kFinalText, kMaxLength);
    text_->SetAnchor({ 0.5f, 0.5f });
    burst_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
    burst_->textureHandle_ = burstTextureHandle;
}

void PhaseBannerView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterTimeParameters();
    RegisterLookParameters();
    debugParam_->Apply();
}

void PhaseBannerView::RegisterTimeParameters() {
    const std::string kTimeGroup = "Time";

    debugParam_->Register("popTime", popTime_, 0, kTimeGroup);
    debugParam_->Register("popOvershoot", popOvershoot_, 1, kTimeGroup);
    debugParam_->Register("holdTime", holdTime_, 2, kTimeGroup);
    debugParam_->Register("fadeTime", fadeTime_, 3, kTimeGroup);
}

void PhaseBannerView::RegisterLookParameters() {
    const std::string kLookGroup = "Look";

    debugParam_->Register("center", center_, 0, kLookGroup);
    debugParam_->Register("fontSize", fontSize_, 1, kLookGroup);
    debugParam_->Register("burstSizeRatio", burstSizeRatio_, 2, kLookGroup);
    debugParam_->Register("textColor", textColor_, 3, kLookGroup);
    debugParam_->Register("outlineColor", outlineColor_, 4, kLookGroup);
    debugParam_->Register("shadowColor", shadowColor_, 5, kLookGroup);
    debugParam_->Register("burstColor", burstColor_, 6, kLookGroup);
    debugParam_->Register("outlineRatio", outlineRatio_, 7, kLookGroup);
    debugParam_->Register("shadowRatio", shadowRatio_, 8, kLookGroup);
}

std::string PhaseBannerView::MakeText(int32_t phase, int32_t phaseCount) {
    if (phase >= phaseCount) {
        return kFinalText;
    }
    return "PHASE " + std::to_string(phase) + " / " + std::to_string(phaseCount);
}

void PhaseBannerView::Show(int32_t phase, int32_t phaseCount, float delay) {
    text_->SetText(MakeText(phase, phaseCount));
    isActive_ = true;
    delayTimer_ = (std::max)(delay, 0.0f);
    timer_ = 0.0f;

    // 待ち時間が0でも、次の更新までの1回の描画で前の表示の大きさが出ないよう、ここで反映しておく
    PlaceViews(CalcPopScale(), CalcAlpha());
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
    timer_ += deltaTime;

    // 消える時間も過ぎたら、表示を終える
    if (timer_ >= holdTime_ + fadeTime_) {
        isActive_ = false;
        return;
    }

    PlaceViews(CalcPopScale(), CalcAlpha());
}

float PhaseBannerView::CalcPopScale() const {
    // ease out back: 0から始まって1を越え、1へ戻る。越える大きさはpopOvershootで決まる
    float t = (std::clamp)(timer_ / (std::max)(popTime_, 0.01f), 0.0f, 1.0f);
    float u = t - 1.0f;
    return 1.0f + (popOvershoot_ + 1.0f) * u * u * u + popOvershoot_ * u * u;
}

float PhaseBannerView::CalcAlpha() const {
    if (timer_ <= holdTime_) {
        return 1.0f;
    }
    return (std::max)(1.0f - (timer_ - holdTime_) / (std::max)(fadeTime_, 0.01f), 0.0f);
}

void PhaseBannerView::PlaceViews(float scale, float alpha) {
    // 文字（弾みの分だけ大きさを変える）。大きさが0だと文字の幅が測れないので、少しだけ残す
    float size = (std::max)(fontSize_ * scale, 1.0f);
    text_->SetFontSize(size);
    OutlinedText::Style style;
    style.color = textColor_;
    style.outlineColor = outlineColor_;
    style.shadowColor = shadowColor_;
    style.outlineRatio = outlineRatio_;
    style.shadowRatio = shadowRatio_;
    text_->Update(center_, style, alpha);

    // 破裂（横は文字の幅、縦は文字の大きさに合わせる）
    Vector2 textSize = text_->GetSize();
    burst_->position_ = center_;
    burst_->size_ = { textSize.x * burstSizeRatio_.x, size * burstSizeRatio_.y };
    burst_->color_ = { burstColor_.x, burstColor_.y, burstColor_.z, burstColor_.w * alpha };
    burst_->Update();
}

void PhaseBannerView::Draw() {
    // 待ち時間の間と、隠している間は描かない
    if (!isActive_ || delayTimer_ > 0.0f || !isVisible_) {
        return;
    }

    // 破裂は文字より下に描かれる（エンジンの保証ではなく、現在の描画の順）
    renderQueue_->SubmitSprite(burst_.get());
    text_->Submit(renderQueue_);
}
