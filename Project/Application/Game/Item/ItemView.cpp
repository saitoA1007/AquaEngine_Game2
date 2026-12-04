#include "pch.h"
#include "ItemView.h"
#include "Matrix4x4.h"
#include <cmath>
#include <stdexcept>
#include <string>
using namespace GameEngine;

ItemView::ItemView(const Camera* camera, FontManager* fontManager, Model* gemModel) : camera_(camera) {
    if (camera_ == nullptr || gemModel == nullptr) {
        throw std::runtime_error("ItemView: camera or gem model is missing");
    }

    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();
    CreateSlots(font, gemModel);
}

void ItemView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("ItemView");

    // 正八面体
    const std::string kGemGroup = "Gem";
    debugParam_->Register("gemScale", gemScale_, 0, kGemGroup);
    debugParam_->Register("gemHeight", gemHeight_, 1, kGemGroup);
    debugParam_->Register("gemSpinSpeed", gemSpinSpeed_, 2, kGemGroup);
    debugParam_->Register("shotCountColor", shotCountColor_, 3, kGemGroup);
    debugParam_->Register("cooldownColor", cooldownColor_, 4, kGemGroup);

    // 文字
    const std::string kTextGroup = "Text";
    debugParam_->Register("textSize", textSize_, 0, kTextGroup);
    debugParam_->Register("textHeight", textHeight_, 1, kTextGroup);
    debugParam_->Register("textColor", textColor_, 2, kTextGroup);
    debugParam_->Register("textOutlineColor", textOutlineColor_, 3, kTextGroup);

    debugParam_->Apply();
}

void ItemView::CreateSlots(const Font* font, Model* gemModel) {
    for (Slot& slot : slots_) {
        slot.gem = std::make_unique<ModelComponent>(gemModel);
        slot.gem->materialData_->enableLighting = 1;

        // 文字は下端の中央を基準にする
        slot.label = std::make_unique<OutlinedText>(font, GetLabelText(slot.labelType), kLabelMaxLength);
        slot.label->SetAnchor({ 0.5f, 1.0f });
    }
}

void ItemView::Update(float deltaTime) {
    debugParam_->ApplyIfDirty();
    spinAngle_ = std::fmod(spinAngle_ + gemSpinSpeed_ * deltaTime, kTwoPi);
}

void ItemView::Draw(RenderQueue* renderQueue, size_t slotIndex, ItemType type, const Vector2& position) {
    if (slotIndex >= slots_.size()) {
        return;
    }

    Slot& slot = slots_[slotIndex];
    DrawGem(renderQueue, slot, type, position);
    if (isLabelVisible_) {
        DrawLabel(renderQueue, slot, type, position);
    }
}

void ItemView::DrawGem(RenderQueue* renderQueue, Slot& slot, ItemType type, const Vector2& position) {
    slot.gem->materialData_->color = (type == ItemType::kShotCount) ? shotCountColor_ : cooldownColor_;

    // 大きさ、回転、位置の順に行列を適用する
    slot.gem->worldTransform_.SetWorldMatrix(
        Matrix4x4::MakeScaleMatrix({ gemScale_, gemScale_, gemScale_ })
        * Matrix4x4::MakeRotateYMatrix(spinAngle_)
        * Matrix4x4::MakeTranslateMatrix({ position.x, gemHeight_, position.y }));
    slot.gem->DrawRaytracing(renderQueue);
}

void ItemView::DrawLabel(RenderQueue* renderQueue, Slot& slot, ItemType type, const Vector2& position) {
    // ComboPopupView::WorldToScreenと同じ方法で、画面の座標にする
    Vector3 ndc = Matrix4x4::Transform({ position.x, textHeight_, position.y }, camera_->GetVPMatrix());

    // カメラの後ろ側の点は反転して画面に出るため、奥行きが描画範囲の外なら描かない
    if (ndc.z < 0.0f || ndc.z > 1.0f) {
        return;
    }
    Vector2 screen = { (ndc.x * 0.5f + 0.5f) * kScreenWidth, (1.0f - (ndc.y * 0.5f + 0.5f)) * kScreenHeight };

    // 枠の使い回しで種類が変わったときだけ、文字を差し替える
    if (slot.labelType != type) {
        slot.labelType = type;
        slot.label->SetText(GetLabelText(type));
    }

    OutlinedText::Style style;
    style.color = textColor_;
    style.outlineColor = textOutlineColor_;
    slot.label->SetFontSize(textSize_);
    slot.label->Update(screen, style, 1.0f);
    slot.label->Submit(renderQueue);
}

const char* ItemView::GetLabelText(ItemType type) {
    return (type == ItemType::kShotCount) ? kShotCountText : kCooldownText;
}
