#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include "IGameObject.h"
#include "FontManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"
#include "Application/Game/UI/OutlinedText.h"
#include "Application/Game/UI/InputDeviceTracker.h"

// 操作方法のパネルに使う画像のハンドル（Resources/Textures/UI/ControlGuide。白一色で、色はプログラムで掛ける）
struct ControlGuideTextures {
    uint32_t panelFace = 0;  // 砕けた氷の形の板の面
    uint32_t panelEdge = 0;  // 板の縁と割れ目
    uint32_t keyFace = 0;    // 六角キーの面
    uint32_t keyRim = 0;     // 六角キーの縁
    uint32_t mouse = 0;      // マウスの輪郭
    uint32_t mouseLeft = 0;  // マウスの左ボタンの塗り
    uint32_t stick = 0;      // スティックの丸
    uint32_t trigger = 0;    // トリガーの形
};

/// <summary>
/// 操作方法のパネル。画面の右下に砕けた氷の形の半透明の板を置き、移動・狙う・撃つの3行を並べる。
/// 各行は六角キー（中に絵か文字）と操作名で、撃つの行だけ右に「長押し」を付ける。
/// キーの中身は、最後に触った入力（InputDeviceTracker）のキーボード・マウスかパッドの方だけを出す。
/// </summary>
class ControlGuideView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 板、六角キー、絵、文字を作る。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="textures">パネルの画像のハンドル</param>
    ControlGuideView(GameEngine::FontManager* fontManager, const ControlGuideTextures& textures);
    ~ControlGuideView() override = default;

    /// <summary>
    /// 調整値と最後に触った入力を、板・キー・絵・文字の位置・大きさ・色へ反映する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 表示中なら、板、キー、絵を描画キューへ登録し、最後に文字を登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 描くかどうかを設定する。ゲームが終わったら隠す。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetVisible(bool isVisible) { isVisible_ = isVisible; }

private:
    // キーの中の絵1つ
    struct Icon {
        std::unique_ptr<GameEngine::Sprite> sprite;
        bool isAccent = false;  // 水色を掛けるか（マウスの左ボタンとトリガー）。falseなら白
    };

    // 入力の種類ごとの、キーの中身（絵と文字）
    struct KeyContent {
        std::vector<Icon> icons;                // 絵（描く順）
        std::unique_ptr<OutlinedText> text;     // 文字。なければnullptr
    };

    // 1行（六角キー、操作名、「長押し」）
    struct Row {
        std::unique_ptr<GameEngine::Sprite> keyFace;  // 六角キーの面
        std::unique_ptr<GameEngine::Sprite> keyRim;   // 六角キーの縁
        KeyContent keyboardMouse;                     // キーボード・マウスのときの中身
        KeyContent pad;                               // パッドのときの中身
        std::unique_ptr<OutlinedText> label;          // 操作名
        std::unique_ptr<OutlinedText> hold;           // 「長押し」。なければnullptr
    };

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 位置・大きさ・間隔の調整値を登録する。
    /// </summary>
    void RegisterLayoutParameters();

    /// <summary>
    /// 色の調整値を登録する。
    /// </summary>
    void RegisterColorParameters();

    /// <summary>
    /// 板と3行を作る。
    /// </summary>
    void CreateViews(const GameEngine::Font* font, const ControlGuideTextures& textures);

    /// <summary>
    /// 1行の六角キー、操作名、「長押し」を作る。キーの中身は呼び出し元が入れる。
    /// </summary>
    /// <param name="row">作る行</param>
    /// <param name="font">文字のフォント</param>
    /// <param name="textures">画像のハンドル</param>
    /// <param name="label">操作名</param>
    /// <param name="isHold">「長押し」を付けるか</param>
    void CreateRow(Row& row, const GameEngine::Font* font, const ControlGuideTextures& textures, const char* label, bool isHold);

    /// <summary>
    /// 中心を基準にした絵を作る。
    /// </summary>
    Icon CreateIcon(uint32_t textureHandle, bool isAccent) const;

    /// <summary>
    /// 中心を基準にした文字を作る。
    /// </summary>
    std::unique_ptr<OutlinedText> CreateCenteredText(const GameEngine::Font* font, const char* text) const;

    /// <summary>
    /// 板の位置と大きさ、色を反映する。
    /// </summary>
    /// <param name="panelLeftTop">板の左上（画面座標）</param>
    void UpdatePanel(const Vector2& panelLeftTop);

    /// <summary>
    /// 1行の六角キー、中身、操作名、「長押し」の位置・大きさ・色を反映する。
    /// </summary>
    /// <param name="row">行</param>
    /// <param name="keyCenter">六角キーの中心（画面座標）</param>
    void UpdateRow(Row& row, const Vector2& keyCenter);

    /// <summary>
    /// キーの中身（絵と文字）の位置・大きさ・色を反映する。
    /// </summary>
    /// <param name="content">中身</param>
    /// <param name="keyCenter">六角キーの中心（画面座標）</param>
    void UpdateKeyContent(KeyContent& content, const Vector2& keyCenter);

    /// <summary>
    /// Updateで決めた入力の方の、キーの中身を返す。
    /// </summary>
    KeyContent& GetActiveContent(Row& row);

    /// <summary>
    /// 文字の色だけを変えた見た目の設定を返す（縁と影は既定のまま）。
    /// </summary>
    static OutlinedText::Style MakeTextStyle(const Vector4& color);

private:
    // 調整値（位置・大きさ・間隔。初期値はすべて仮）
    Vector2 margin_ = { 24.0f, 24.0f };          // 画面の右下の角から、板の右下の角までの余白（px）
    float scale_ = 1.0f;                         // 全体の大きさの倍率。以下の大きさ（px）すべてに掛ける
    Vector2 panelSize_ = { 228.0f, 194.0f };     // 板の大きさ（px）
    Vector2 firstKeyOffset_ = { 40.0f, 42.0f };  // 板の左上から、1行目の六角キーの中心までのずらし（px）
    float rowSpacing_ = 52.0f;                   // 行の間隔（六角キーの中心どうし。px）
    float keySize_ = 48.0f;                      // 六角キーの画像の一辺（px）
    float iconSizeRatio_ = 0.62f;                // キーの中の絵の一辺（六角キーの一辺に対する割合）
    float keyTextSize_ = 14.0f;                  // キーの中の文字の大きさ（px）
    float labelGap_ = 12.0f;                     // 六角キーの右端から、操作名の左端までの距離（px）
    float labelSize_ = 24.0f;                    // 操作名の文字の大きさ（px）
    float holdGap_ = 10.0f;                      // 操作名の右端から、「長押し」の左端までの距離（px）
    float holdSize_ = 18.0f;                     // 「長押し」の文字の大きさ（px）

    // 調整値（色）
    Vector4 panelColor_ = { 0.05f, 0.08f, 0.2f, 0.55f };  // 板の面（暗い紺。アルファが板の透明度）
    Vector4 panelEdgeColor_ = { 0.4f, 0.8f, 1.0f, 1.0f }; // 板の縁と割れ目（水色）
    Vector4 keyFaceColor_ = { 0.05f, 0.08f, 0.2f, 1.0f }; // 六角キーの面（暗い紺）
    Vector4 keyRimColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };    // 六角キーの縁（水色）
    Vector4 iconColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };      // キーの中の絵と文字（白）
    Vector4 accentColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };    // マウスの左ボタンとトリガー（水色）
    Vector4 labelColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };     // 操作名（水色）
    Vector4 holdColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };      // 「長押し」（白）

    // 定数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr uint32_t kRowCount = 3;             // 行の数（移動、狙う、撃つ）
    static constexpr uint32_t kTextMaxLength = 8;        // 文字の最大文字数
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium";  // フォントの登録名

    // 描画
    std::unique_ptr<GameEngine::Sprite> panelFace_;  // 板の面
    std::unique_ptr<GameEngine::Sprite> panelEdge_;  // 板の縁と割れ目
    std::array<Row, kRowCount> rows_;                // 移動、狙う、撃つ

    // 状態
    bool isVisible_ = true;                                // 描くか
    InputDevice activeDevice_ = InputDevice::kKeyboardMouse;  // 表示する入力の種類（Updateで決め、Drawも同じものを使う）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
