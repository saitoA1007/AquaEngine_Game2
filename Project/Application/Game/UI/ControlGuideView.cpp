#include "pch.h"
#include "ControlGuideView.h"
#include <stdexcept>
#include <string>
using namespace GameEngine;

namespace {
    // 行の番号
    constexpr uint32_t kMoveRow = 0;   // 移動
    constexpr uint32_t kAimRow = 1;    // 狙う
    constexpr uint32_t kShootRow = 2;  // 撃つ
}

ControlGuideView::ControlGuideView(FontManager* fontManager, const ControlGuideTextures& textures) {
    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();
    CreateViews(font, textures);
}

void ControlGuideView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("ControlGuideView");
    RegisterLayoutParameters();
    RegisterColorParameters();
    debugParam_->Apply();
}

void ControlGuideView::RegisterLayoutParameters() {
    const std::string kLayoutGroup = "Layout";
    debugParam_->Register("margin", margin_, 0, kLayoutGroup);
    debugParam_->Register("scale", scale_, 1, kLayoutGroup);
    debugParam_->Register("panelSize", panelSize_, 2, kLayoutGroup);
    debugParam_->Register("firstKeyOffset", firstKeyOffset_, 3, kLayoutGroup);
    debugParam_->Register("rowSpacing", rowSpacing_, 4, kLayoutGroup);
    debugParam_->Register("keySize", keySize_, 5, kLayoutGroup);
    debugParam_->Register("iconSizeRatio", iconSizeRatio_, 6, kLayoutGroup);
    debugParam_->Register("keyTextSize", keyTextSize_, 7, kLayoutGroup);
    debugParam_->Register("labelGap", labelGap_, 8, kLayoutGroup);
    debugParam_->Register("labelSize", labelSize_, 9, kLayoutGroup);
    debugParam_->Register("holdGap", holdGap_, 10, kLayoutGroup);
    debugParam_->Register("holdSize", holdSize_, 11, kLayoutGroup);
}

void ControlGuideView::RegisterColorParameters() {
    const std::string kColorGroup = "Color";
    debugParam_->Register("panelColor", panelColor_, 0, kColorGroup);
    debugParam_->Register("panelEdgeColor", panelEdgeColor_, 1, kColorGroup);
    debugParam_->Register("keyFaceColor", keyFaceColor_, 2, kColorGroup);
    debugParam_->Register("keyRimColor", keyRimColor_, 3, kColorGroup);
    debugParam_->Register("iconColor", iconColor_, 4, kColorGroup);
    debugParam_->Register("accentColor", accentColor_, 5, kColorGroup);
    debugParam_->Register("labelColor", labelColor_, 6, kColorGroup);
    debugParam_->Register("holdColor", holdColor_, 7, kColorGroup);
}

void ControlGuideView::CreateViews(const Font* font, const ControlGuideTextures& textures) {
    // 板は左上を基準にする（右下の余白から左上を求めて置く）
    panelFace_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.0f, 0.0f });
    panelFace_->textureHandle_ = textures.panelFace;
    panelEdge_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.0f, 0.0f });
    panelEdge_->textureHandle_ = textures.panelEdge;

    CreateRow(rows_[kMoveRow], font, textures, "移動", false);
    CreateRow(rows_[kAimRow], font, textures, "狙う", false);
    CreateRow(rows_[kShootRow], font, textures, "撃つ", true);

    // 移動: キーボードは文字「WASD」、パッドはスティックの丸と文字「L」
    rows_[kMoveRow].keyboardMouse.text = CreateCenteredText(font, "WASD");
    rows_[kMoveRow].pad.icons.push_back(CreateIcon(textures.stick, false));
    rows_[kMoveRow].pad.text = CreateCenteredText(font, "L");

    // 狙う: マウスの絵、パッドはスティックの丸と文字「R」
    rows_[kAimRow].keyboardMouse.icons.push_back(CreateIcon(textures.mouse, false));
    rows_[kAimRow].pad.icons.push_back(CreateIcon(textures.stick, false));
    rows_[kAimRow].pad.text = CreateCenteredText(font, "R");

    // 撃つ: 左ボタンが水色のマウスの絵、パッドはトリガーの形と文字「RT」
    rows_[kShootRow].keyboardMouse.icons.push_back(CreateIcon(textures.mouse, false));
    rows_[kShootRow].keyboardMouse.icons.push_back(CreateIcon(textures.mouseLeft, true));
    rows_[kShootRow].pad.icons.push_back(CreateIcon(textures.trigger, true));
    rows_[kShootRow].pad.text = CreateCenteredText(font, "RT");
}

void ControlGuideView::CreateRow(Row& row, const Font* font, const ControlGuideTextures& textures, const char* label, bool isHold) {
    row.keyFace = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    row.keyFace->textureHandle_ = textures.keyFace;
    row.keyRim = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    row.keyRim->textureHandle_ = textures.keyRim;

    // 操作名と「長押し」は左端を基準にし、縦は六角キーの中心にそろえる
    row.label = std::make_unique<OutlinedText>(font, label, kTextMaxLength);
    row.label->SetAnchor({ 0.0f, 0.5f });
    if (isHold) {
        row.hold = std::make_unique<OutlinedText>(font, "長押し", kTextMaxLength);
        row.hold->SetAnchor({ 0.0f, 0.5f });
    }
}

ControlGuideView::Icon ControlGuideView::CreateIcon(uint32_t textureHandle, bool isAccent) const {
    Icon icon;
    icon.sprite = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    icon.sprite->textureHandle_ = textureHandle;
    icon.isAccent = isAccent;
    return icon;
}

std::unique_ptr<OutlinedText> ControlGuideView::CreateCenteredText(const Font* font, const char* text) const {
    std::unique_ptr<OutlinedText> outlinedText = std::make_unique<OutlinedText>(font, text, kTextMaxLength);
    outlinedText->SetAnchor({ 0.5f, 0.5f });
    return outlinedText;
}

void ControlGuideView::Update() {
    debugParam_->ApplyIfDirty();

    // 表示する入力をここで決める。判定はシーンの更新で進むため、描画まで同じものを使って位置の更新漏れを防ぐ
    activeDevice_ = InputDeviceTracker::GetLastDevice();

    // 画面の右下の角から余白を空けた所に、板の右下の角を置く
    Vector2 scaledPanelSize = { panelSize_.x * scale_, panelSize_.y * scale_ };
    Vector2 panelLeftTop = { kScreenWidth - margin_.x - scaledPanelSize.x, kScreenHeight - margin_.y - scaledPanelSize.y };
    UpdatePanel(panelLeftTop);

    // 1行目の六角キーの中心から、行の間隔ずつ下へ並べる
    for (uint32_t i = 0; i < kRowCount; ++i) {
        Vector2 keyCenter = {
            panelLeftTop.x + firstKeyOffset_.x * scale_,
            panelLeftTop.y + (firstKeyOffset_.y + rowSpacing_ * static_cast<float>(i)) * scale_ };
        UpdateRow(rows_[i], keyCenter);
    }
}

void ControlGuideView::UpdatePanel(const Vector2& panelLeftTop) {
    Vector2 size = { panelSize_.x * scale_, panelSize_.y * scale_ };

    panelFace_->position_ = panelLeftTop;
    panelFace_->size_ = size;
    panelFace_->color_ = panelColor_;
    panelFace_->Update();

    panelEdge_->position_ = panelLeftTop;
    panelEdge_->size_ = size;
    panelEdge_->color_ = panelEdgeColor_;
    panelEdge_->Update();
}

void ControlGuideView::UpdateRow(Row& row, const Vector2& keyCenter) {
    float keySize = keySize_ * scale_;

    row.keyFace->position_ = keyCenter;
    row.keyFace->size_ = { keySize, keySize };
    row.keyFace->color_ = keyFaceColor_;
    row.keyFace->Update();

    row.keyRim->position_ = keyCenter;
    row.keyRim->size_ = { keySize, keySize };
    row.keyRim->color_ = keyRimColor_;
    row.keyRim->Update();

    UpdateKeyContent(GetActiveContent(row), keyCenter);

    // 操作名は六角キーの右に置く
    Vector2 labelPosition = { keyCenter.x + keySize * 0.5f + labelGap_ * scale_, keyCenter.y };
    row.label->SetFontSize(labelSize_ * scale_);
    row.label->Update(labelPosition, MakeTextStyle(labelColor_), 1.0f);

    if (row.hold == nullptr) {
        return;
    }

    // 「長押し」は操作名の右に置く。操作名の幅はSetFontSizeの後で測る
    Vector2 holdPosition = { labelPosition.x + row.label->GetSize().x + holdGap_ * scale_, keyCenter.y };
    row.hold->SetFontSize(holdSize_ * scale_);
    row.hold->Update(holdPosition, MakeTextStyle(holdColor_), 1.0f);
}

void ControlGuideView::UpdateKeyContent(KeyContent& content, const Vector2& keyCenter) {
    // 絵はキーの中心に、キーより一回り小さく置く
    float iconSize = keySize_ * iconSizeRatio_ * scale_;
    for (Icon& icon : content.icons) {
        icon.sprite->position_ = keyCenter;
        icon.sprite->size_ = { iconSize, iconSize };
        icon.sprite->color_ = icon.isAccent ? accentColor_ : iconColor_;
        icon.sprite->Update();
    }

    if (content.text == nullptr) {
        return;
    }

    content.text->SetFontSize(keyTextSize_ * scale_);
    content.text->Update(keyCenter, MakeTextStyle(iconColor_), 1.0f);
}

ControlGuideView::KeyContent& ControlGuideView::GetActiveContent(Row& row) {
    if (activeDevice_ == InputDevice::kPad) {
        return row.pad;
    }
    return row.keyboardMouse;
}

OutlinedText::Style ControlGuideView::MakeTextStyle(const Vector4& color) {
    OutlinedText::Style style;
    style.color = color;
    return style;
}

void ControlGuideView::Draw() {
    if (!isVisible_) {
        return;
    }

    // 画像は登録した順に重なる。板、六角キー、キーの中の絵の順に出す
    renderQueue_->SubmitSprite(panelFace_.get());
    renderQueue_->SubmitSprite(panelEdge_.get());
    for (Row& row : rows_) {
        renderQueue_->SubmitSprite(row.keyFace.get());
        renderQueue_->SubmitSprite(row.keyRim.get());
        for (Icon& icon : GetActiveContent(row).icons) {
            renderQueue_->SubmitSprite(icon.sprite.get());
        }
    }

    // 文字は画像より上に描かれる（エンジンの保証ではなく、現在の描画の順）
    for (Row& row : rows_) {
        KeyContent& content = GetActiveContent(row);
        if (content.text != nullptr) {
            content.text->Submit(renderQueue_);
        }
        row.label->Submit(renderQueue_);
        if (row.hold != nullptr) {
            row.hold->Submit(renderQueue_);
        }
    }
}
