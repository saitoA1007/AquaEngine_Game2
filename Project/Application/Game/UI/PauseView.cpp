#include "pch.h"
#include "PauseView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <stdexcept>
#include <string>
using namespace GameEngine;

PauseView::PauseView(InputCommand* inputCommand, FontManager* fontManager, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures)
    : inputCommand_(inputCommand) {
    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();
    CreateViews(font, whiteTextureHandle, guideTextures);
}

void PauseView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterTimeParameters();
    RegisterTitleParameters();
    RegisterOptionParameters();
    RegisterScreenParameters();
    debugParam_->Apply();
}

void PauseView::RegisterTimeParameters() {
    const std::string kTimeGroup = "Time";
    debugParam_->Register("fadeTime", fadeTime_, 0, kTimeGroup);
}

void PauseView::RegisterTitleParameters() {
    const std::string kTitleGroup = "Title";
    debugParam_->Register("titlePosition", titlePosition_, 0, kTitleGroup);
    debugParam_->Register("titleSize", titleSize_, 1, kTitleGroup);
    debugParam_->Register("titleColor", titleColor_, 2, kTitleGroup);
    debugParam_->Register("titleOutlineColor", titleOutlineColor_, 3, kTitleGroup);
    debugParam_->Register("titleShadowColor", titleShadowColor_, 4, kTitleGroup);
    debugParam_->Register("titleOutlineRatio", titleOutlineRatio_, 5, kTitleGroup);
}

void PauseView::RegisterOptionParameters() {
    const std::string kOptionGroup = "Option";
    debugParam_->Register("optionPosition", optionPosition_, 0, kOptionGroup);
    debugParam_->Register("optionSpacing", optionSpacing_, 1, kOptionGroup);
    debugParam_->Register("optionSize", optionSize_, 2, kOptionGroup);
    debugParam_->Register("selectedColor", selectedColor_, 3, kOptionGroup);
    debugParam_->Register("unselectedColor", unselectedColor_, 4, kOptionGroup);
    debugParam_->Register("panelSize", panelSize_, 5, kOptionGroup);
    debugParam_->Register("panelOffset", panelOffset_, 6, kOptionGroup);
    debugParam_->Register("panelColor", panelColor_, 7, kOptionGroup);
    debugParam_->Register("panelEdgeColor", panelEdgeColor_, 8, kOptionGroup);
    debugParam_->Register("markerSize", markerSize_, 9, kOptionGroup);
    debugParam_->Register("markerGap", markerGap_, 10, kOptionGroup);
    debugParam_->Register("markerFaceColor", markerFaceColor_, 11, kOptionGroup);
    debugParam_->Register("markerRimColor", markerRimColor_, 12, kOptionGroup);
    debugParam_->Register("stickThreshold", stickThreshold_, 13, kOptionGroup);
}

void PauseView::RegisterScreenParameters() {
    const std::string kScreenGroup = "Screen";
    debugParam_->Register("dimColor", dimColor_, 0, kScreenGroup);
}

void PauseView::CreateViews(const Font* font, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures) {
    // 画面全体を覆う暗い紺の板。色はUpdateで決める
    Vector2 screenSize = { kScreenWidth, kScreenHeight };
    dimSprite_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, screenSize, Vector2{ 0.0f, 0.0f }, Vector4{ 0.0f, 0.0f, 0.0f, 0.0f });
    dimSprite_->textureHandle_ = whiteTextureHandle;

    // 選択肢の後ろの板と、選んでいる項目の印は中心を基準にする
    panelFace_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    panelFace_->textureHandle_ = guideTextures.panelFace;
    panelEdge_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    panelEdge_->textureHandle_ = guideTextures.panelEdge;
    markerFace_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    markerFace_->textureHandle_ = guideTextures.keyFace;
    markerRim_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    markerRim_->textureHandle_ = guideTextures.keyRim;

    // 文字はすべて中心を基準にする
    titleText_ = std::make_unique<OutlinedText>(font, kTitleLabel, kTitleMaxLength);
    titleText_->SetAnchor({ 0.5f, 0.5f });
    for (uint32_t i = 0; i < kOptionCount; ++i) {
        optionTexts_[i] = std::make_unique<OutlinedText>(font, kOptionLabels[i], kOptionMaxLength);
        optionTexts_[i]->SetAnchor({ 0.5f, 0.5f });
    }
}

void PauseView::Open() {
    isOpen_ = true;
    choice_ = PauseChoice::kNone;
    selectedIndex_ = 0;
    isTextFading_ = false;

    // 開いた時点のスティックの状態を覚える。倒したまま開いても、すぐには動かさない
    previousStickY_ = inputCommand_->GetLeftStick().y;
}

void PauseView::Close() {
    isOpen_ = false;
}

void PauseView::FadeOutTexts(float time) {
    isTextFading_ = true;
    textFadeTime_ = time;
    textFadeTimer_ = 0.0f;
}

void PauseView::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で進める（ポーズ中はゲームの時間が止まっている）
    float deltaTime = FpsCounter::GetDeltaTime();
    if (isTextFading_) {
        textFadeTimer_ += deltaTime;
    }
    UpdateVisibility(deltaTime);

    if (isOpen_) {
        UpdateSelection();
    }

    // 閉じてフェードアウトし切ったら、置き直さない
    if (visibility_ <= 0.0f) {
        return;
    }
    float textAlpha = CalcTextAlpha();
    UpdateTitle(textAlpha);
    UpdateOptions(textAlpha);
}

void PauseView::UpdateVisibility(float deltaTime) {
    // 開いていれば1へ、閉じていれば0へ近づける。途中で開閉が変わっても今の濃さから続ける
    float step = deltaTime / (std::max)(fadeTime_, 0.01f);
    if (isOpen_) {
        visibility_ = (std::min)(visibility_ + step, 1.0f);
    } else {
        visibility_ = (std::max)(visibility_ - step, 0.0f);
    }
}

void PauseView::UpdateSelection() {
    // スティックの前の状態は、確定後も毎フレーム更新する
    bool isStickUp = false;
    bool isStickDown = false;
    ReadStickEdge(isStickUp, isStickDown);

    if (choice_ != PauseChoice::kNone) {
        return;
    }

    bool isUp = isStickUp || inputCommand_->IsCommandActive(kMenuUpCommand);
    bool isDown = isStickDown || inputCommand_->IsCommandActive(kMenuDownCommand);

    // 1回の入力で1段だけ動かす。端では反対の端へ回り込む（つづけるで上ならタイトルへ）
    if (isUp) {
        selectedIndex_ = (selectedIndex_ + kOptionCount - 1) % kOptionCount;
    } else if (isDown) {
        selectedIndex_ = (selectedIndex_ + 1) % kOptionCount;
    }

    // 項目は端で回り込むので、上下の入力があれば必ず変わる
    if ((isUp || isDown) && moveCallback_) {
        moveCallback_();
    }

    // 決定で、選んでいる項目を確定する
    if (inputCommand_->IsCommandActive(kDecideCommand)) {
        choice_ = kOptionChoices[selectedIndex_];
    }
}

void PauseView::ReadStickEdge(bool& isUp, bool& isDown) {
    float stickY = inputCommand_->GetLeftStick().y;

    // しきい値を越えた瞬間だけ（前のフレームは越えていなかった）を倒した瞬間とする
    isUp = stickY > stickThreshold_ && previousStickY_ <= stickThreshold_;
    isDown = stickY < -stickThreshold_ && previousStickY_ >= -stickThreshold_;

    previousStickY_ = stickY;
}

float PauseView::CalcTextAlpha() const {
    if (!isTextFading_) {
        return 1.0f;
    }
    return 1.0f - (std::clamp)(textFadeTimer_ / (std::max)(textFadeTime_, 0.01f), 0.0f, 1.0f);
}

void PauseView::UpdateTitle(float textAlpha) {
    // 暗い板と見出しは開閉の濃さで現れ・消える（見出しを縮ませる動きはつけない）
    dimSprite_->color_ = { dimColor_.x, dimColor_.y, dimColor_.z, dimColor_.w * visibility_ };
    dimSprite_->Update();

    OutlinedText::Style style;
    style.color = titleColor_;
    style.outlineColor = titleOutlineColor_;
    style.shadowColor = titleShadowColor_;
    style.outlineRatio = titleOutlineRatio_;
    titleText_->SetFontSize(titleSize_);
    titleText_->Update(titlePosition_, style, visibility_ * textAlpha);
}

void PauseView::UpdateOptions(float textAlpha) {
    // 後ろの砕けた氷の板（操作方法のパネルと同じ絵）
    Vector2 panelCenter = { optionPosition_.x + panelOffset_.x, optionPosition_.y + panelOffset_.y };
    panelFace_->position_ = panelCenter;
    panelFace_->size_ = panelSize_;
    panelFace_->color_ = { panelColor_.x, panelColor_.y, panelColor_.z, panelColor_.w * visibility_ };
    panelFace_->Update();
    panelEdge_->position_ = panelCenter;
    panelEdge_->size_ = panelSize_;
    panelEdge_->color_ = { panelEdgeColor_.x, panelEdgeColor_.y, panelEdgeColor_.z, panelEdgeColor_.w * visibility_ };
    panelEdge_->Update();

    // 選んでいる項目は白、選んでいない項目は灰青
    OutlinedText::Style selectedStyle;
    selectedStyle.color = selectedColor_;
    OutlinedText::Style unselectedStyle;
    unselectedStyle.color = unselectedColor_;

    float textVisibility = visibility_ * textAlpha;
    for (uint32_t i = 0; i < kOptionCount; ++i) {
        Vector2 position = { optionPosition_.x, optionPosition_.y + optionSpacing_ * static_cast<float>(i) };
        optionTexts_[i]->SetFontSize(optionSize_);
        optionTexts_[i]->Update(position, (i == selectedIndex_) ? selectedStyle : unselectedStyle, textVisibility);
    }

    // 印は選んでいる項目の左に置く。文字の幅はSetFontSizeの後で測る
    const OutlinedText* selectedText = optionTexts_[selectedIndex_].get();
    Vector2 selectedPosition = { optionPosition_.x, optionPosition_.y + optionSpacing_ * static_cast<float>(selectedIndex_) };
    Vector2 markerCenter = { selectedPosition.x - selectedText->GetSize().x * 0.5f - markerGap_ - markerSize_ * 0.5f, selectedPosition.y };
    markerFace_->position_ = markerCenter;
    markerFace_->size_ = { markerSize_, markerSize_ };
    markerFace_->color_ = { markerFaceColor_.x, markerFaceColor_.y, markerFaceColor_.z, markerFaceColor_.w * textVisibility };
    markerFace_->Update();
    markerRim_->position_ = markerCenter;
    markerRim_->size_ = { markerSize_, markerSize_ };
    markerRim_->color_ = { markerRimColor_.x, markerRimColor_.y, markerRimColor_.z, markerRimColor_.w * textVisibility };
    markerRim_->Update();
}

void PauseView::Draw() {
    // 閉じてフェードアウトし切ったら描かない
    if (visibility_ <= 0.0f) {
        return;
    }

    // 絵は登録した順に重なる。暗い板、選択肢の板、印の順
    renderQueue_->SubmitSprite(dimSprite_.get());
    renderQueue_->SubmitSprite(panelFace_.get());
    renderQueue_->SubmitSprite(panelEdge_.get());
    renderQueue_->SubmitSprite(markerFace_.get());
    renderQueue_->SubmitSprite(markerRim_.get());

    // 文字は絵より上に描かれる（エンジンの保証ではなく、現在の描画の順）
    titleText_->Submit(renderQueue_);
    for (const std::unique_ptr<OutlinedText>& text : optionTexts_) {
        text->Submit(renderQueue_);
    }
}
