#include "pch.h"
#include "TitleView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

TitleView::TitleView(FontManager* fontManager, uint32_t burstTextureHandle) {
    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();
    CreateViews(font, burstTextureHandle);
}

void TitleView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("TitleView");
    RegisterTitleParameters();
    RegisterBurstParameters();
    RegisterPromptParameters();
    debugParam_->Apply();
}

void TitleView::RegisterTitleParameters() {
    const std::string kTitleGroup = "Title";
    debugParam_->Register("titlePosition", titlePosition_, 0, kTitleGroup);
    debugParam_->Register("titleSize", titleSize_, 1, kTitleGroup);
    debugParam_->Register("titleColor", titleColor_, 2, kTitleGroup);
    debugParam_->Register("titleOutlineColor", titleOutlineColor_, 3, kTitleGroup);
    debugParam_->Register("titleShadowColor", titleShadowColor_, 4, kTitleGroup);
    debugParam_->Register("titleOutlineRatio", titleOutlineRatio_, 5, kTitleGroup);
    debugParam_->Register("appearDelay", appearDelay_, 6, kTitleGroup);
    debugParam_->Register("appearTime", appearTime_, 7, kTitleGroup);
    debugParam_->Register("letterSpacing", letterSpacing_, 8, kTitleGroup);
    debugParam_->Register("spreadSpacing", spreadSpacing_, 9, kTitleGroup);
}

void TitleView::RegisterBurstParameters() {
    const std::string kBurstGroup = "Burst";
    debugParam_->Register("burstSizeRatio", burstSizeRatio_, 0, kBurstGroup);
    debugParam_->Register("burstColor", burstColor_, 1, kBurstGroup);
    debugParam_->Register("burstFadeTime", burstFadeTime_, 2, kBurstGroup);
    debugParam_->Register("burstPulsePeriod", burstPulsePeriod_, 3, kBurstGroup);
    debugParam_->Register("burstPulseScale", burstPulseScale_, 4, kBurstGroup);
    debugParam_->Register("burstPulseAlpha", burstPulseAlpha_, 5, kBurstGroup);
}

void TitleView::RegisterPromptParameters() {
    const std::string kPromptGroup = "Prompt";
    debugParam_->Register("promptPosition", promptPosition_, 0, kPromptGroup);
    debugParam_->Register("promptSize", promptSize_, 1, kPromptGroup);
    debugParam_->Register("promptColor", promptColor_, 2, kPromptGroup);
    debugParam_->Register("blinkPeriod", blinkPeriod_, 3, kPromptGroup);
    debugParam_->Register("blinkMinAlpha", blinkMinAlpha_, 4, kPromptGroup);
    debugParam_->Register("decideBlinkPeriod", decideBlinkPeriod_, 5, kPromptGroup);
}

void TitleView::CreateViews(const Font* font, uint32_t burstTextureHandle) {
    // 作品名の後ろの破裂は中心を基準にする。色と大きさはUpdateで決める
    burstSprite_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
    burstSprite_->textureHandle_ = burstTextureHandle;

    titleText_ = std::make_unique<OutlinedText>(font, kTitleText, kTitleMaxLength);
    titleText_->SetAnchor({ 0.5f, 0.5f });
    // 案内は、前のシーンから引き継いだ最後の入力に合わせて始める
    promptDevice_ = InputDeviceTracker::GetLastDevice();
    promptText_ = std::make_unique<OutlinedText>(font, GetPromptText(promptDevice_), kPromptMaxLength);
    promptText_->SetAnchor({ 0.5f, 0.5f });
}

void TitleView::PlayDecide() {
    isDecided_ = true;
    decideTimer_ = 0.0f;
}

void TitleView::UpdatePromptText() {
    // 文字の作り直しを毎フレームしないよう、入力が変わったときだけ切り替える
    InputDevice device = InputDeviceTracker::GetLastDevice();
    if (device == promptDevice_) {
        return;
    }
    promptDevice_ = device;
    promptText_->SetText(GetPromptText(promptDevice_));
}

const char* TitleView::GetPromptText(InputDevice device) {
    if (device == InputDevice::kPad) {
        return kPadPromptText;
    }
    return kKeyboardMousePromptText;
}

float TitleView::CalcAppearProgress() const {
    // ease out cubic: 速く詰まり始めて、ゆっくり止まる
    float t = (std::clamp)((timer_ - appearDelay_) / (std::max)(appearTime_, 0.01f), 0.0f, 1.0f);
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

void TitleView::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で進める
    float deltaTime = FpsCounter::GetDeltaTime();
    timer_ += deltaTime;
    if (isDecided_) {
        decideTimer_ += deltaTime;
    }

    UpdatePromptText();

    // 破裂は作品名の幅に合わせるため、作品名を先に置く
    float appear = CalcAppearProgress();
    UpdateTitle(appear);
    UpdateBurst(appear);
    UpdatePrompt();
}

void TitleView::UpdateTitle(float appear) {
    // 字の間が広い所から詰まりながら、薄い所から濃くなる（凍りながら現れる）
    OutlinedText::Style style;
    style.color = titleColor_;
    style.outlineColor = titleOutlineColor_;
    style.shadowColor = titleShadowColor_;
    style.outlineRatio = titleOutlineRatio_;
    titleText_->SetFontSize(titleSize_);

    // 字の間の調整値はpxで持つが、Textは文字の大きさを1とした単位(em)で受け取るため、文字の大きさで割って渡す
    float spacingPx = letterSpacing_ + spreadSpacing_ * (1.0f - appear);
    titleText_->SetLetterSpacing(spacingPx / (std::max)(titleSize_, 1.0f));
    titleText_->Update(titlePosition_, style, appear * textAlpha_);
}

void TitleView::UpdateBurst(float appear) {
    // 作品名が現れ切ってから、少しずつ出す
    float timeSinceAppeared = timer_ - appearDelay_ - appearTime_;
    float fade = (appear < 1.0f) ? 0.0f : (std::clamp)(timeSinceAppeared / (std::max)(burstFadeTime_, 0.01f), 0.0f, 1.0f);

    // ゆっくり脈打つ（大きくなるときに少し薄くなる）。wave は 0〜1
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    float wave = 0.5f + 0.5f * std::sin(kTwoPi * timer_ / (std::max)(burstPulsePeriod_, 0.01f));
    float scale = 1.0f + burstPulseScale_ * wave;
    float alpha = burstColor_.w * (1.0f - burstPulseAlpha_ * wave) * fade * textAlpha_;

    Vector2 titleSize = titleText_->GetSize();
    burstSprite_->position_ = titlePosition_;
    burstSprite_->size_ = { titleSize.x * burstSizeRatio_.x * scale, titleSize_ * burstSizeRatio_.y * scale };
    burstSprite_->color_ = { burstColor_.x, burstColor_.y, burstColor_.z, alpha };
    burstSprite_->Update();
}

void TitleView::UpdatePrompt() {
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

    // ふだんはゆっくり明滅する（一番濃い所から始める）
    float blink = 0.5f + 0.5f * std::cos(kTwoPi * timer_ / (std::max)(blinkPeriod_, 0.01f));
    float alpha = blinkMinAlpha_ + (1.0f - blinkMinAlpha_) * blink;

    // 決定の後は、周期の前半だけ出す速い点滅にする
    if (isDecided_) {
        float period = (std::max)(decideBlinkPeriod_, 0.01f);
        alpha = (std::fmod(decideTimer_, period) < period * 0.5f) ? 1.0f : 0.0f;
    }

    OutlinedText::Style style;
    style.color = promptColor_;
    promptText_->SetFontSize(promptSize_);
    promptText_->Update(promptPosition_, style, alpha * textAlpha_);
}

void TitleView::Draw() {
    // 絵は文字より先に描かれる（2Dは絵→文字の順）
    renderQueue_->SubmitSprite(burstSprite_.get());
    titleText_->Submit(renderQueue_);
    promptText_->Submit(renderQueue_);
}
