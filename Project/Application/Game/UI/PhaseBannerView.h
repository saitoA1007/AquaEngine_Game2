#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include "IGameObject.h"
#include "FontManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"
#include "Application/Game/UI/OutlinedText.h"

/// <summary>
/// フェーズが進んだことの表示。画面の中央より少し上に「PHASE n / 10」（最後のフェーズは「FINAL PHASE」）を大きな白い文字で出す。
/// 文字の縁は紺で、後ろにHIT表示と同じ水色の半透明の氷の破裂を置く。
/// 待ち時間の後に弾んで出て、しばらくとどまり、薄れて消える。常時表示はしない。
/// PhaseDirectorを知らず、GameSceneからフェーズの番号と数を受け取る。動きはゲームの時間で進める。
/// </summary>
class PhaseBannerView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 文字と破裂のスプライトを作り、調整値を登録する。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="burstTextureHandle">氷の破裂の画像（ComboBurst.png）のハンドル</param>
    PhaseBannerView(GameEngine::FontManager* fontManager, uint32_t burstTextureHandle);
    ~PhaseBannerView() override = default;

    /// <summary>
    /// 待ち時間と表示の時間を進め、文字と破裂の大きさ・色を更新する。消える時間を過ぎたら表示を終える。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 表示中で、待ち時間が過ぎていて、描く設定のときだけ、破裂・文字の順に描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// フェーズの表示を始める。表示中なら新しいフェーズで始め直す。
    /// </summary>
    /// <param name="phase">表示するフェーズ（1から）</param>
    /// <param name="phaseCount">フェーズの数（フェーズ表の行の数）。phaseと同じなら「FINAL PHASE」と出す</param>
    /// <param name="delay">出すまでの待ち時間（秒。ゲームの時間）</param>
    void Show(int32_t phase, int32_t phaseCount, float delay);

    /// <summary>
    /// 描くかどうかを設定する。ゲームの終わりにGameSceneが隠す。falseの間も時間は進む。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetVisible(bool isVisible) { isVisible_ = isVisible; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 時間と弾みの調整値を登録する。
    /// </summary>
    void RegisterTimeParameters();

    /// <summary>
    /// 位置・大きさ・色の調整値を登録する。
    /// </summary>
    void RegisterLookParameters();

    /// <summary>
    /// フェーズの番号と数から、表示する文字列を作る。最後のフェーズは「FINAL PHASE」、それ以外は「PHASE n / 数」。
    /// </summary>
    static std::string MakeText(int32_t phase, int32_t phaseCount);

    /// <summary>
    /// 出てからの時間で、弾みの大きさの倍率を求める。0から始まり、1を越えてから1へ戻る（ease out back）。
    /// </summary>
    float CalcPopScale() const;

    /// <summary>
    /// 出てからの時間で、透明度の倍率を求める。とどまる間は1、その後fadeTimeで0になる。
    /// </summary>
    float CalcAlpha() const;

    /// <summary>
    /// 文字と破裂の位置・大きさ・色を反映する。
    /// </summary>
    /// <param name="scale">弾みの大きさの倍率</param>
    /// <param name="alpha">透明度の倍率</param>
    void PlaceViews(float scale, float alpha);

private:
    // 調整値（時間）
    float popTime_ = 0.3f;                                 // 弾んで出る時間（秒）（仮）
    float popOvershoot_ = 2.5f;                            // 弾む大きさ（ease out backの強さ）（仮）
    float holdTime_ = 1.5f;                                // 出てから薄れ始めるまでの時間（秒。弾む時間を含む）（仮）
    float fadeTime_ = 0.4f;                                // 薄れて消えるまでの時間（秒）（仮）

    // 調整値（見た目）
    Vector2 center_ = { 640.0f, 250.0f };                  // 文字の中心（画面の座標。中央より少し上）（仮）
    float fontSize_ = 72.0f;                               // 文字の大きさ（px）（仮）
    Vector2 burstSizeRatio_ = { 1.3f, 2.6f };              // 破裂の大きさ（横は文字の幅、縦は文字の大きさに対する割合）（仮）
    Vector4 textColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };       // 文字の色（白）
    Vector4 outlineColor_ = { 0.05f, 0.08f, 0.2f, 1.0f };  // 縁の色（暗い紺。HIT表示と同じ）
    Vector4 shadowColor_ = { 0.02f, 0.03f, 0.1f, 0.6f };   // 影の色（HIT表示と同じ）
    Vector4 burstColor_ = { 0.4f, 0.8f, 1.0f, 0.45f };     // 破裂の色（水色の半透明。HIT表示と同じ）
    float outlineRatio_ = 0.06f;                           // 縁の太さ（文字の大きさに対する割合）
    Vector2 shadowRatio_ = { 0.06f, 0.06f };               // 影のずれ（文字の大きさに対する割合。右下）

    // 定数
    static constexpr uint32_t kMaxLength = 16;             // 文字列の最大文字数（「PHASE 10 / 10」と「FINAL PHASE」が入る）
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium"; // フォントの登録名
    inline static const char* kFinalText = "FINAL PHASE";
    inline static const char* kDebugName = "PhaseBannerView";

    // 状態
    bool isActive_ = false;                                // 表示中か（待ち時間を含む）
    float delayTimer_ = 0.0f;                              // 出るまでの残りの待ち時間（秒）
    float timer_ = 0.0f;                                   // 出てからの時間（秒）
    bool isVisible_ = true;                                // 描くか

    // 描画
    std::unique_ptr<OutlinedText> text_;                   // 「PHASE n / 10」
    std::unique_ptr<GameEngine::Sprite> burst_;            // 氷の破裂（文字の後ろ）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
