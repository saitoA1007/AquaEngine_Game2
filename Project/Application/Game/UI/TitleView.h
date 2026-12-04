#pragma once
#include <memory>
#include <string>
#include "IGameObject.h"
#include "FontManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"
#include "OutlinedText.h"
#include "InputDeviceTracker.h"

/// <summary>
/// タイトル画面の文字（C7）。上に作品名（仮）、下にスタートの案内を出す。背景は3Dのフィールドなので板は置かない。
/// 作品名は字の間が広い所から詰まりながら濃くなって現れ（凍りながら現れる）、その後ろで氷の破裂（ComboBurst.png）がゆっくり脈打つ。
/// 案内はゆっくり明滅し、決定（PlayDecide）で速く点滅する。案内の文字は最後に触った入力（InputDeviceTracker）で、
/// キーボード・マウスなら「Spaceでスタート」、パッドなら「Aでスタート」に切り替える。
/// 入力は見ず、シーンの切り替えはTitleSceneが決める。時間は止まらない時間で進める。
/// </summary>
class TitleView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 文字と破裂の絵を準備する。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="burstTextureHandle">作品名の後ろの氷の破裂の画像のハンドル（ComboBurst.png）</param>
    TitleView(GameEngine::FontManager* fontManager, uint32_t burstTextureHandle);
    ~TitleView() override = default;

    /// <summary>
    /// 作品名の出方・破裂の脈・案内の明滅を進め、文字と絵へ反映する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 破裂の絵と文字を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 文字の濃さの倍率（0〜1）を設定する。幕は文字を隠せないため、幕が閉じる間はTitleSceneが薄めて消す。
    /// </summary>
    /// <param name="alpha">文字全体の濃さの倍率</param>
    void SetTextAlpha(float alpha) { textAlpha_ = alpha; }

    /// <summary>
    /// 決定の反応を出す。案内を速く点滅させる。
    /// </summary>
    void PlayDecide();

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();
    void RegisterTitleParameters();
    void RegisterBurstParameters();
    void RegisterPromptParameters();

    /// <summary>
    /// 破裂の絵と文字を作る。
    /// </summary>
    void CreateViews(const GameEngine::Font* font, uint32_t burstTextureHandle);

    /// <summary>
    /// 最後に触った入力が変わったら、スタートの案内の文字を切り替える。
    /// </summary>
    void UpdatePromptText();

    /// <summary>
    /// 入力の種類に合ったスタートの案内の文字。
    /// </summary>
    static const char* GetPromptText(InputDevice device);

    /// <summary>
    /// 作品名を、字の間を詰めながら濃くして置く。
    /// </summary>
    /// <param name="appear">現れる進み具合（0〜1）</param>
    void UpdateTitle(float appear);

    /// <summary>
    /// 作品名の後ろの破裂を、現れ切ってから薄く出し、ゆっくり脈打たせる。
    /// </summary>
    /// <param name="appear">作品名の現れる進み具合（0〜1）</param>
    void UpdateBurst(float appear);

    /// <summary>
    /// 案内を置く。ゆっくり明滅し、決定の後は速く点滅する。
    /// </summary>
    void UpdatePrompt();

    /// <summary>
    /// 作品名の現れる進み具合（0〜1。ease out cubic）を返す。
    /// </summary>
    float CalcAppearProgress() const;

private:
    // 調整値: 作品名
    Vector2 titlePosition_ = { 640.0f, 150.0f };                  // 作品名の中心（画面座標）
    float titleSize_ = 88.0f;                                     // 作品名の文字の大きさ（px）
    Vector4 titleColor_ = { 0.82f, 0.95f, 1.0f, 1.0f };           // 作品名の色（淡い氷色）
    Vector4 titleOutlineColor_ = { 0.03f, 0.06f, 0.16f, 1.0f };   // 作品名の縁の色（紺）
    Vector4 titleShadowColor_ = { 0.0f, 0.02f, 0.08f, 0.6f };     // 作品名の影の色
    float titleOutlineRatio_ = 0.07f;                             // 縁の太さ（文字の大きさに対する割合）
    float appearDelay_ = 0.3f;                                    // 入ってから作品名が現れ始めるまで（秒）（仮）
    float appearTime_ = 1.4f;                                     // 作品名が現れ切るまで（秒）（仮）
    float letterSpacing_ = 4.0f;                                  // 現れ切った後の字の間（px）（仮）
    float spreadSpacing_ = 48.0f;                                 // 現れ始めに足す字の間（px）（仮）

    // 調整値: 破裂
    Vector2 burstSizeRatio_ = { 1.25f, 2.6f };                    // 破裂の大きさ（作品名の幅・文字の大きさに対する倍率）
    Vector4 burstColor_ = { 0.55f, 0.85f, 1.0f, 0.4f };           // 破裂の色
    float burstFadeTime_ = 0.8f;                                  // 作品名が現れ切ってから破裂が出るまで（秒）（仮）
    float burstPulsePeriod_ = 3.2f;                               // 脈の周期（秒）（仮）
    float burstPulseScale_ = 0.06f;                               // 脈で大きくなる割合（片側）（仮）
    float burstPulseAlpha_ = 0.35f;                               // 脈で薄くなる割合（0で変わらない）（仮）

    // 調整値: 案内
    Vector2 promptPosition_ = { 640.0f, 610.0f };                 // スタートの案内の中心（画面座標）
    float promptSize_ = 40.0f;                                    // スタートの案内の文字の大きさ（px）
    Vector4 promptColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };            // スタートの案内の色
    float blinkPeriod_ = 1.6f;                                    // ゆっくりした明滅の周期（秒）
    float blinkMinAlpha_ = 0.25f;                                 // 明滅の一番薄いときの濃さ（仮）
    float decideBlinkPeriod_ = 0.1f;                              // 決定の後の速い点滅の周期（秒）（仮）

    // 定数
    static constexpr uint32_t kTitleMaxLength = 16;   // 作品名の最大文字数
    static constexpr uint32_t kPromptMaxLength = 12;  // スタートの案内の最大文字数
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium";  // フォントの登録名
    inline static const char* kProvisionalTitle = "氷のシューティング";   // 仮の作品名（作品名は未定）
    inline static const char* kKeyboardMousePromptText = "Spaceでスタート";  // キーボード・マウスのときの案内
    inline static const char* kPadPromptText = "Aでスタート";                // パッドのときの案内

    // 描画
    std::unique_ptr<GameEngine::Sprite> burstSprite_;       // 作品名の後ろの氷の破裂
    std::unique_ptr<OutlinedText> titleText_;               // 作品名
    std::unique_ptr<OutlinedText> promptText_;              // スタートの案内

    // 状態
    InputDevice promptDevice_ = InputDevice::kKeyboardMouse;  // 案内の文字に使っている入力の種類
    float textAlpha_ = 1.0f;                                  // 文字の濃さの倍率（幕に合わせてTitleSceneが決める）
    float timer_ = 0.0f;                                      // 入ってからの時間（秒）
    bool isDecided_ = false;                                  // 決定の後か（案内を速く点滅させる）
    float decideTimer_ = 0.0f;                                // 決定してからの時間（秒）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
