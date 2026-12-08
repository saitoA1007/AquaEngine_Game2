#include "pch.h"
#include "GameOverView.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
using namespace GameEngine;

GameOverView::GameOverView(InputCommand* inputCommand, FontManager* fontManager, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures,
    uint32_t clearSlabFaceTextureHandle, uint32_t clearSlabGlintTextureHandle)
    : inputCommand_(inputCommand) {
    // フォントが見つからなければ例外にする
    const Font* font = fontManager->GetFont(kFontName);
    if (font == nullptr) {
        throw std::runtime_error(std::string("font not found: ") + kFontName);
    }

    RegisterDebugParameters();
    CreateViews(font, whiteTextureHandle, guideTextures);
    CreateClearViews(whiteTextureHandle, clearSlabFaceTextureHandle, clearSlabGlintTextureHandle);
}

void GameOverView::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>(kDebugName);
    RegisterTimeParameters();
    RegisterTitleParameters();
    RegisterOptionParameters();
    RegisterBossRetryOptionParameters();
    RegisterScreenParameters();
    RegisterClearParameters();
    debugParam_->Apply();
}

void GameOverView::RegisterTimeParameters() {
    const std::string kTimeGroup = "Time";
    debugParam_->Register("retryWaitTime", retryWaitTime_, 0, kTimeGroup);
    debugParam_->Register("fadeInTime", fadeInTime_, 1, kTimeGroup);
    debugParam_->Register("freezeTintTime", freezeTintTime_, 2, kTimeGroup);
}

void GameOverView::RegisterTitleParameters() {
    const std::string kTitleGroup = "Title";
    debugParam_->Register("titlePosition", titlePosition_, 0, kTitleGroup);
    debugParam_->Register("titleSize", titleSize_, 1, kTitleGroup);
    debugParam_->Register("titleStartScale", titleStartScale_, 2, kTitleGroup);
    debugParam_->Register("gameOverColor", gameOverColor_, 3, kTitleGroup);
    debugParam_->Register("clearColor", clearColor_, 4, kTitleGroup);
    debugParam_->Register("titleOutlineColor", titleOutlineColor_, 5, kTitleGroup);
    debugParam_->Register("titleShadowColor", titleShadowColor_, 6, kTitleGroup);
    debugParam_->Register("titleOutlineRatio", titleOutlineRatio_, 7, kTitleGroup);
}

void GameOverView::RegisterOptionParameters() {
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

void GameOverView::RegisterBossRetryOptionParameters() {
    const std::string kBossOptionGroup = "BossRetryOption";
    debugParam_->Register("optionPosition", bossOptionPosition_, 0, kBossOptionGroup);
    debugParam_->Register("optionSpacing", bossOptionSpacing_, 1, kBossOptionGroup);
    debugParam_->Register("panelSize", bossPanelSize_, 2, kBossOptionGroup);
    debugParam_->Register("panelOffset", bossPanelOffset_, 3, kBossOptionGroup);
}

void GameOverView::RegisterScreenParameters() {
    const std::string kScreenGroup = "Screen";
    debugParam_->Register("dimColor", dimColor_, 0, kScreenGroup);
    debugParam_->Register("freezeTintColor", freezeTintColor_, 1, kScreenGroup);
}

void GameOverView::RegisterClearParameters() {
    const std::string kClearGroup = "Clear";
    debugParam_->Register("clearDimAlpha", clearDimAlpha_, 0, kClearGroup);
    debugParam_->Register("clearLightColor", clearLightColor_, 1, kClearGroup);
    debugParam_->Register("clearLightTime", clearLightTime_, 2, kClearGroup);
    debugParam_->Register("clearSlabSize", clearSlabSize_, 3, kClearGroup);
    debugParam_->Register("clearSlabColor", clearSlabColor_, 4, kClearGroup);
    debugParam_->Register("clearGlintColor", clearGlintColor_, 5, kClearGroup);
    debugParam_->Register("clearGlintDelay", clearGlintDelay_, 6, kClearGroup);
    debugParam_->Register("clearGlintSweepTime", clearGlintSweepTime_, 7, kClearGroup);
    debugParam_->Register("clearGlintInterval", clearGlintInterval_, 8, kClearGroup);
}

void GameOverView::CreateClearViews(uint32_t whiteTextureHandle, uint32_t slabFaceTextureHandle, uint32_t slabGlintTextureHandle) {
    // 画面全体を覆う光の板。色はUpdateClearで決める
    Vector2 screenSize = { kScreenWidth, kScreenHeight };
    clearLightSprite_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, screenSize, Vector2{ 0.0f, 0.0f }, Vector4{ 0.0f, 0.0f, 0.0f, 0.0f });
    clearLightSprite_->textureHandle_ = whiteTextureHandle;

    // 光る氷の板ときらめきの帯は、見出しの中心を基準にして同じ大きさで重ねる
    clearSlab_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    clearSlab_->textureHandle_ = slabFaceTextureHandle;
    clearGlint_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.5f, 0.5f });
    clearGlint_->textureHandle_ = slabGlintTextureHandle;
}

void GameOverView::CreateViews(const Font* font, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures) {
    // 画面全体を覆う板（凍り付きの淡い水色と、暗い紺）。色はUpdateで決める
    Vector2 screenSize = { kScreenWidth, kScreenHeight };
    freezeSprite_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, screenSize, Vector2{ 0.0f, 0.0f }, Vector4{ 0.0f, 0.0f, 0.0f, 0.0f });
    freezeSprite_->textureHandle_ = whiteTextureHandle;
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

    // 見出しの文字はOpenで切り替える。文字はすべて中心を基準にする
    titleText_ = std::make_unique<OutlinedText>(font, "GAME OVER", kTitleMaxLength);
    titleText_->SetAnchor({ 0.5f, 0.5f });
    bossRetryText_ = std::make_unique<OutlinedText>(font, "ボス戦から", kOptionMaxLength);
    bossRetryText_->SetAnchor({ 0.5f, 0.5f });
    retryText_ = std::make_unique<OutlinedText>(font, "やり直す", kOptionMaxLength);
    retryText_->SetAnchor({ 0.5f, 0.5f });
    backToTitleText_ = std::make_unique<OutlinedText>(font, "タイトルへ", kOptionMaxLength);
    backToTitleText_->SetAnchor({ 0.5f, 0.5f });
}

void GameOverView::Open(GameEndType endType, bool hasBossRetry) {
    isOpen_ = true;
    choice_ = GameEndChoice::kNone;
    hasBossRetry_ = hasBossRetry;
    selectedOption_ = GetTopOption();
    retryText_->SetText(hasBossRetry ? "最初から" : "やり直す");
    endType_ = endType;
    timer_ = 0.0f;

    // 開いた時点のスティックの状態を覚える。倒したまま開いても、すぐには動かさない
    previousStickY_ = inputCommand_->GetLeftStick().y;

    titleText_->SetText(endType == GameEndType::kClear ? "CLEAR" : "GAME OVER");
}

void GameOverView::PlayFreeze() {
    isFreezing_ = true;
    freezeTimer_ = 0.0f;
}

void GameOverView::FadeOutTexts(float time) {
    isTextFading_ = true;
    textFadeTime_ = time;
    textFadeTimer_ = 0.0f;
}

void GameOverView::Update() {
    debugParam_->ApplyIfDirty();

    // 止まらない時間で進める（ゲームの世界が止まっていても動く）
    float deltaTime = FpsCounter::GetDeltaTime();
    if (isFreezing_) {
        freezeTimer_ += deltaTime;
    }
    if (isTextFading_) {
        textFadeTimer_ += deltaTime;
    }
    UpdateFreezeTint();

    if (!isOpen_) {
        return;
    }
    timer_ += deltaTime;

    UpdateSelection();
    float textAlpha = CalcTextAlpha();
    UpdateTitle(textAlpha);
    if (endType_ == GameEndType::kClear) {
        UpdateClear();
    }
    UpdateOptions(textAlpha);
}

void GameOverView::UpdateSelection() {
    // スティックの前の状態は、選択肢が出る前も毎フレーム更新する
    bool isStickUp = false;
    bool isStickDown = false;
    ReadStickEdge(isStickUp, isStickDown);

    // 選択肢が出てから、確定するまでの間だけ入力を受け付ける（押しっぱなしで即座に決まらないため）
    if (timer_ < retryWaitTime_ || choice_ != GameEndChoice::kNone) {
        return;
    }

    bool isUp = isStickUp || inputCommand_->IsCommandActive(kMenuUpCommand);
    bool isDown = isStickDown || inputCommand_->IsCommandActive(kMenuDownCommand);

    // 端で止める。1回の入力で1段だけ動かす
    Option previousOption = selectedOption_;
    if (isUp && selectedOption_ != GetTopOption()) {
        selectedOption_ = static_cast<Option>(static_cast<int32_t>(selectedOption_) - 1);
    } else if (isDown && selectedOption_ != Option::kTitle) {
        selectedOption_ = static_cast<Option>(static_cast<int32_t>(selectedOption_) + 1);
    }
    if (selectedOption_ != previousOption && moveCallback_) {
        moveCallback_();
    }

    // 決定で、選んでいる項目を行き先として確定する
    if (!inputCommand_->IsCommandActive(kDecideCommand)) {
        return;
    }
    switch (selectedOption_) {
    case Option::kBossRetry:
        choice_ = GameEndChoice::kBossRetry;
        break;
    case Option::kRetry:
        choice_ = GameEndChoice::kRetry;
        break;
    case Option::kTitle:
        choice_ = GameEndChoice::kTitle;
        break;
    }
}

void GameOverView::ReadStickEdge(bool& isUp, bool& isDown) {
    float stickY = inputCommand_->GetLeftStick().y;

    // しきい値を越えた瞬間だけ（前のフレームは越えていなかった）を倒した瞬間とする
    isUp = stickY > stickThreshold_ && previousStickY_ <= stickThreshold_;
    isDown = stickY < -stickThreshold_ && previousStickY_ >= -stickThreshold_;

    previousStickY_ = stickY;
}

float GameOverView::EaseOut(float t) {
    float u = 1.0f - (std::clamp)(t, 0.0f, 1.0f);
    return 1.0f - u * u * u;
}

float GameOverView::CalcTextAlpha() const {
    if (!isTextFading_) {
        return 1.0f;
    }
    return 1.0f - (std::clamp)(textFadeTimer_ / (std::max)(textFadeTime_, 0.01f), 0.0f, 1.0f);
}

void GameOverView::UpdateFreezeTint() {
    // 凍り付きの間に、淡い水色が少しずつ濃くなる
    float ratio = 0.0f;
    if (isFreezing_) {
        ratio = (std::min)(freezeTimer_ / (std::max)(freezeTintTime_, 0.01f), 1.0f);
    }
    freezeSprite_->color_ = { freezeTintColor_.x, freezeTintColor_.y, freezeTintColor_.z, freezeTintColor_.w * ratio };
    freezeSprite_->Update();
}

void GameOverView::UpdateTitle(float textAlpha) {
    // 板と見出しは開いてから現れる。見出しは少し大きい所から縮んで止まる
    float appear = EaseOut(timer_ / (std::max)(fadeInTime_, 0.01f));
    float fade = (std::min)(timer_ / (std::max)(fadeInTime_, 0.01f), 1.0f);

    // クリアのときは、氷の世界が見えるよう暗い板を薄くする
    float dimAlpha = (endType_ == GameEndType::kClear) ? clearDimAlpha_ : dimColor_.w;
    dimSprite_->color_ = { dimColor_.x, dimColor_.y, dimColor_.z, dimAlpha * fade };
    dimSprite_->Update();

    OutlinedText::Style style;
    style.color = (endType_ == GameEndType::kClear) ? clearColor_ : gameOverColor_;
    style.outlineColor = titleOutlineColor_;
    style.shadowColor = titleShadowColor_;
    style.outlineRatio = titleOutlineRatio_;
    float scale = titleStartScale_ + (1.0f - titleStartScale_) * appear;
    titleText_->SetFontSize(titleSize_ * scale);
    titleText_->Update(titlePosition_, style, fade * textAlpha);
}

void GameOverView::UpdateClear() {
    // 淡い白水色の光は、開いてからゆっくり濃くなる（ゲームオーバーの凍り付きの淡い水色と対になる）
    float lightRatio = (std::min)(timer_ / (std::max)(clearLightTime_, 0.01f), 1.0f);
    clearLightSprite_->color_ = { clearLightColor_.x, clearLightColor_.y, clearLightColor_.z, clearLightColor_.w * lightRatio };
    clearLightSprite_->Update();

    // 板は見出しと同じく、少し大きい所から縮みながら現れる
    float appear = EaseOut(timer_ / (std::max)(fadeInTime_, 0.01f));
    float fade = (std::min)(timer_ / (std::max)(fadeInTime_, 0.01f), 1.0f);
    float scale = titleStartScale_ + (1.0f - titleStartScale_) * appear;
    Vector2 size = { clearSlabSize_.x * scale, clearSlabSize_.y * scale };
    clearSlab_->position_ = titlePosition_;
    clearSlab_->size_ = size;
    clearSlab_->color_ = { clearSlabColor_.x, clearSlabColor_.y, clearSlabColor_.z, clearSlabColor_.w * fade };
    clearSlab_->Update();

    // きらめきの帯は板と同じ位置・大きさに重ね、絵の中の帯の位置（コマ）で走らせる
    clearGlint_->position_ = titlePosition_;
    clearGlint_->size_ = size;
    float glintAlpha = UpdateClearGlintFrame() ? clearGlintColor_.w * fade : 0.0f;
    clearGlint_->color_ = { clearGlintColor_.x, clearGlintColor_.y, clearGlintColor_.z, glintAlpha };
    clearGlint_->Update();
}

bool GameOverView::UpdateClearGlintFrame() {
    // 最初の待ちの後に、横切る時間と間を空ける時間をくり返す
    float elapsed = timer_ - clearGlintDelay_;
    if (elapsed < 0.0f) {
        return false;
    }
    float sweepTime = (std::max)(clearGlintSweepTime_, 0.01f);
    float cycle = std::fmod(elapsed, sweepTime + (std::max)(clearGlintInterval_, 0.0f));
    if (cycle >= sweepTime) {
        return false;
    }

    // 帯の位置ごとのコマを、左上から横へ順に選ぶ。帯は板の形で切り抜いて描いてあるので、板の外には出ない
    int32_t frameCount = kClearGlintColumns * kClearGlintRows;
    int32_t frame = (std::min)(static_cast<int32_t>(cycle / sweepTime * static_cast<float>(frameCount)), frameCount - 1);
    float column = static_cast<float>(frame % kClearGlintColumns);
    float row = static_cast<float>(frame / kClearGlintColumns);
    Transform uv;
    uv.scale = { 1.0f / static_cast<float>(kClearGlintColumns), 1.0f / static_cast<float>(kClearGlintRows), 1.0f };
    uv.rotate = { 0.0f, 0.0f, 0.0f };
    uv.translate = { column / static_cast<float>(kClearGlintColumns), row / static_cast<float>(kClearGlintRows), 0.0f };
    clearGlint_->SetUvMatrix(uv);
    return true;
}

OutlinedText* GameOverView::GetOptionText(Option option) const {
    switch (option) {
    case Option::kBossRetry:
        return bossRetryText_.get();
    case Option::kRetry:
        return retryText_.get();
    default:
        return backToTitleText_.get();
    }
}

Vector2 GameOverView::CalcOptionPosition(Option option) const {
    Vector2 top = hasBossRetry_ ? bossOptionPosition_ : optionPosition_;
    float spacing = hasBossRetry_ ? bossOptionSpacing_ : optionSpacing_;
    int32_t row = static_cast<int32_t>(option) - static_cast<int32_t>(GetTopOption());
    return { top.x, top.y + spacing * static_cast<float>(row) };
}

void GameOverView::UpdateOptionPanel(float optionFade) {
    // 後ろの砕けた氷の板（操作方法のパネルと同じ絵）
    Vector2 top = CalcOptionPosition(GetTopOption());
    Vector2 offset = hasBossRetry_ ? bossPanelOffset_ : panelOffset_;
    Vector2 size = hasBossRetry_ ? bossPanelSize_ : panelSize_;
    Vector2 panelCenter = { top.x + offset.x, top.y + offset.y };
    panelFace_->position_ = panelCenter;
    panelFace_->size_ = size;
    panelFace_->color_ = { panelColor_.x, panelColor_.y, panelColor_.z, panelColor_.w * optionFade };
    panelFace_->Update();
    panelEdge_->position_ = panelCenter;
    panelEdge_->size_ = size;
    panelEdge_->color_ = { panelEdgeColor_.x, panelEdgeColor_.y, panelEdgeColor_.z, panelEdgeColor_.w * optionFade };
    panelEdge_->Update();
}

void GameOverView::UpdateOptions(float textAlpha) {
    // 選択肢は待ち時間のあとに現れる
    float optionFade = (std::clamp)((timer_ - retryWaitTime_) / (std::max)(fadeInTime_, 0.01f), 0.0f, 1.0f);
    UpdateOptionPanel(optionFade);

    // 選んでいる項目は白、選んでいない項目は灰青
    OutlinedText::Style selectedStyle;
    selectedStyle.color = selectedColor_;
    OutlinedText::Style unselectedStyle;
    unselectedStyle.color = unselectedColor_;

    // 一番上の選択肢から順に置く
    for (int32_t i = static_cast<int32_t>(GetTopOption()); i <= static_cast<int32_t>(Option::kTitle); ++i) {
        Option option = static_cast<Option>(i);
        OutlinedText* text = GetOptionText(option);
        text->SetFontSize(optionSize_);
        text->Update(CalcOptionPosition(option), option == selectedOption_ ? selectedStyle : unselectedStyle, optionFade * textAlpha);
    }

    UpdateMarker(optionFade * textAlpha);
}

void GameOverView::UpdateMarker(float alpha) {
    // 印は選んでいる項目の左に置く。文字の幅はSetFontSizeの後で測る
    Vector2 selectedPosition = CalcOptionPosition(selectedOption_);
    Vector2 markerCenter = { selectedPosition.x - GetOptionText(selectedOption_)->GetSize().x * 0.5f - markerGap_ - markerSize_ * 0.5f, selectedPosition.y };
    markerFace_->position_ = markerCenter;
    markerFace_->size_ = { markerSize_, markerSize_ };
    markerFace_->color_ = { markerFaceColor_.x, markerFaceColor_.y, markerFaceColor_.z, markerFaceColor_.w * alpha };
    markerFace_->Update();
    markerRim_->position_ = markerCenter;
    markerRim_->size_ = { markerSize_, markerSize_ };
    markerRim_->color_ = { markerRimColor_.x, markerRimColor_.y, markerRimColor_.z, markerRimColor_.w * alpha };
    markerRim_->Update();
}

void GameOverView::Draw() {
    // 凍り付きの淡い水色は、表示を開く前（凍り付きの間）から重ねる
    if (isFreezing_) {
        renderQueue_->SubmitSprite(freezeSprite_.get());
    }

    if (!isOpen_) {
        return;
    }

    // 絵は登録した順に重なる。暗い板、（クリアの光・氷の板・きらめき）、選択肢の板、印の順
    renderQueue_->SubmitSprite(dimSprite_.get());
    if (endType_ == GameEndType::kClear) {
        renderQueue_->SubmitSprite(clearLightSprite_.get());
        renderQueue_->SubmitSprite(clearSlab_.get());
        renderQueue_->SubmitSprite(clearGlint_.get());
    }
    bool isOptionShown = timer_ >= retryWaitTime_;
    if (isOptionShown) {
        renderQueue_->SubmitSprite(panelFace_.get());
        renderQueue_->SubmitSprite(panelEdge_.get());
        renderQueue_->SubmitSprite(markerFace_.get());
        renderQueue_->SubmitSprite(markerRim_.get());
    }

    // 文字は絵より上に描かれる（エンジンの保証ではなく、現在の描画の順）
    titleText_->Submit(renderQueue_);
    if (isOptionShown) {
        if (hasBossRetry_) {
            bossRetryText_->Submit(renderQueue_);
        }
        retryText_->Submit(renderQueue_);
        backToTitleText_->Submit(renderQueue_);
    }
}
