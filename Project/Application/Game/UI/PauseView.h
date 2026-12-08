#pragma once
#include <array>
#include <functional>
#include <memory>
#include "IGameObject.h"
#include "InputCommand.h"
#include "FontManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"
#include "Application/Game/UI/OutlinedText.h"
#include "Application/Game/UI/ControlGuideView.h"

/// <summary>
/// ポーズ画面で選ばれた項目。
/// </summary>
enum class PauseChoice {
    kNone,      // まだ選ばれていない
    kContinue,  // つづける（閉じてすぐ再開）
    kRetry,     // やり直す（Gameシーンを最初から）
    kTitle,     // タイトルへ
};

/// <summary>
/// ゲーム中のポーズ画面（C8）。終わりの表示（GameOverView）と見た目をそろえ、画面に暗い紺の半透明の板を重ね、
/// 凍った文字の見出し「PAUSE」と、操作方法のパネルと同じ砕けた氷の板の上に「つづける」「やり直す」「タイトルへ」を縦に並べる。
/// 選んでいる項目は白と左の六角キーの印、選んでいない項目は灰青で示す。上下で1段ずつ選び、決定で項目を確定する。
/// 開くときと閉じるときは板と文字を短くフェードさせる。幕は文字を隠せないため、幕が閉じる間はGameSceneの指示で文字を薄めて消す（FadeOutTexts）。
/// 時間は止まらない時間（FpsCounter::GetDeltaTime）で数える。開けるかの判定、ゲームの停止、遷移はGameSceneが決める。
/// </summary>
class PauseView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 文字と絵を準備する。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="inputCommand">入力機能。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="whiteTextureHandle">暗くする板の画像のハンドル</param>
    /// <param name="guideTextures">選択肢の板（panelFace、panelEdge）と印（keyFace、keyRim）に使う、操作方法のパネルの画像</param>
    PauseView(GameEngine::InputCommand* inputCommand, GameEngine::FontManager* fontManager, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures);
    ~PauseView() override = default;

    /// <summary>
    /// 板と文字の濃さを開閉に合わせて進め、開いている間は選択と決定の入力を受け付け、表示を更新する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 見えている間の板と文字を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 開く。「つづける」を選んだ状態にし、板と文字をフェードインさせる。
    /// </summary>
    void Open();

    /// <summary>
    /// 閉じる。入力の受け付けをやめ、板と文字をフェードアウトさせる。
    /// </summary>
    void Close();

    /// <summary>
    /// 文字をtime秒で薄めて消し始める。幕は文字を隠せないため、幕が閉じる間にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="time">消えるまでの時間（秒。止まらない時間）</param>
    void FadeOutTexts(float time);

    /// <summary>
    /// 開いているかを返す（閉じた後のフェードアウトの間はfalse）。
    /// </summary>
    bool IsOpen() const { return isOpen_; }

    /// <summary>
    /// 選ばれた項目を返す。開いてから決定されるまではkNone。
    /// </summary>
    PauseChoice GetChoice() const { return choice_; }

    /// <summary>
    /// 選んでいる項目が変わるたびに呼ぶ関数を設定する（カーソルの音に使う）。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetMoveCallback(const std::function<void()>& callback) { moveCallback_ = callback; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 時間の調整値を登録する。
    /// </summary>
    void RegisterTimeParameters();

    /// <summary>
    /// 見出しの調整値を登録する。
    /// </summary>
    void RegisterTitleParameters();

    /// <summary>
    /// 選択肢と板と印の調整値を登録する。
    /// </summary>
    void RegisterOptionParameters();

    /// <summary>
    /// 画面に重ねる板の調整値を登録する。
    /// </summary>
    void RegisterScreenParameters();

    /// <summary>
    /// 文字と絵を作る。
    /// </summary>
    void CreateViews(const GameEngine::Font* font, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures);

    /// <summary>
    /// 板と文字の濃さ（0〜1）を、開いていれば1へ、閉じていれば0へ、fadeTimeの速さで近づける。
    /// </summary>
    /// <param name="deltaTime">止まらない時間の経過（秒）</param>
    void UpdateVisibility(float deltaTime);

    /// <summary>
    /// 上下の入力（キー・十字キーは押した瞬間、スティックは倒した瞬間）で選択を1段動かし（端では反対の端へ回り込む）、
    /// 決定の入力があれば項目を確定する。確定後は何もしない。
    /// </summary>
    void UpdateSelection();

    /// <summary>
    /// スティックの上下を、前のフレームと比べて倒した瞬間だけ読む。開いている間は毎フレーム呼んで前の状態を更新する。
    /// </summary>
    /// <param name="isUp">倒した瞬間が上向きならtrue</param>
    /// <param name="isDown">倒した瞬間が下向きならtrue</param>
    void ReadStickEdge(bool& isUp, bool& isDown);

    /// <summary>
    /// 暗い板と見出しを、今の濃さに合わせて置く。
    /// </summary>
    /// <param name="textAlpha">文字の濃さの倍率（幕が閉じる間に薄める分）</param>
    void UpdateTitle(float textAlpha);

    /// <summary>
    /// 選択肢の板・印・文字を、今の濃さと選んでいる項目に合わせて置く。
    /// </summary>
    /// <param name="textAlpha">文字の濃さの倍率（幕が閉じる間に薄める分）</param>
    void UpdateOptions(float textAlpha);

    /// <summary>
    /// 幕が閉じる間に薄める、文字の濃さの倍率（0〜1）を返す。薄め始めていなければ1。
    /// </summary>
    float CalcTextAlpha() const;

private:
    // 選択肢の数と、上から並べた項目
    static constexpr uint32_t kOptionCount = 3;
    inline static constexpr std::array<PauseChoice, kOptionCount> kOptionChoices = { PauseChoice::kContinue, PauseChoice::kRetry, PauseChoice::kTitle };
    inline static constexpr std::array<const char*, kOptionCount> kOptionLabels = { "つづける", "やり直す", "タイトルへ" };

    // 調整値（時間）
    float fadeTime_ = 0.15f;                              // 開くときと閉じるときに板と文字が現れる・消えるまでの時間（秒）（仮）

    // 調整値（見出し）
    Vector2 titlePosition_ = { 640.0f, 240.0f };          // 見出しの中心（画面座標）（仮）
    float titleSize_ = 96.0f;                             // 見出しの文字の大きさ（px）（仮）
    Vector4 titleColor_ = { 0.85f, 0.95f, 1.0f, 1.0f };   // 「PAUSE」の色（終わりの表示の「GAME OVER」と同じ、霜の白に近い淡い水色）（仮）
    Vector4 titleOutlineColor_ = { 0.03f, 0.06f, 0.16f, 1.0f }; // 見出しの縁の色（暗い紺）
    Vector4 titleShadowColor_ = { 0.0f, 0.02f, 0.08f, 0.6f };   // 見出しの影の色
    float titleOutlineRatio_ = 0.07f;                     // 見出しの縁の太さ（文字の大きさに対する割合）（仮）

    // 調整値（選択肢）
    Vector2 optionPosition_ = { 640.0f, 380.0f };         // 一番上の選択肢の中心（画面座標）（仮）
    float optionSpacing_ = 70.0f;                         // 選択肢の縦の間隔（px）
    float optionSize_ = 44.0f;                            // 選択肢の文字の大きさ（px）
    Vector4 selectedColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };       // 選んでいる項目の色（白）
    Vector4 unselectedColor_ = { 0.5f, 0.6f, 0.72f, 1.0f };    // 選んでいない項目の色（灰青）
    Vector2 panelSize_ = { 380.0f, 270.0f };              // 選択肢の後ろの板の大きさ（px）（仮）
    Vector2 panelOffset_ = { 0.0f, 70.0f };               // 板の中心の、一番上の選択肢の中心からのずれ（px）（仮）
    Vector4 panelColor_ = { 0.05f, 0.08f, 0.2f, 0.6f };   // 板の面（暗い紺。アルファが板の透明度）
    Vector4 panelEdgeColor_ = { 0.4f, 0.8f, 1.0f, 1.0f }; // 板の縁と割れ目（水色）
    float markerSize_ = 30.0f;                            // 選んでいる項目の左の印（六角キー）の一辺（px）（仮）
    float markerGap_ = 18.0f;                             // 印の右端と、選んでいる項目の左端の距離（px）（仮）
    Vector4 markerFaceColor_ = { 0.05f, 0.08f, 0.2f, 1.0f }; // 印の面（暗い紺）
    Vector4 markerRimColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };    // 印の縁（水色）
    float stickThreshold_ = 0.5f;                         // スティックを倒したと見なすしきい値（0〜1）

    // 調整値（画面に重ねる板）
    Vector4 dimColor_ = { 0.02f, 0.04f, 0.12f, 0.55f };   // 画面を暗くする板（暗い紺の半透明。終わりの表示と同じ）（仮）

    // 定数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr uint32_t kTitleMaxLength = 8;       // 見出しの最大文字数（「PAUSE」が入る）
    static constexpr uint32_t kOptionMaxLength = 8;      // 選択肢の最大文字数
    inline static const char* kTitleLabel = "PAUSE";                     // 見出しの文字
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium"; // フォントの登録名
    inline static const char* kMenuUpCommand = "MenuUp";                 // 上へ動かすコマンド（GameSceneが登録する）
    inline static const char* kMenuDownCommand = "MenuDown";             // 下へ動かすコマンド（GameSceneが登録する）
    inline static const char* kDecideCommand = "Decide";                 // 決定のコマンド（GameSceneが登録する）
    inline static const char* kDebugName = "PauseView";

    // 状態
    bool isOpen_ = false;                       // 開いているか（入力を受け付けるか）
    float visibility_ = 0.0f;                   // 板と文字の濃さ（0〜1。開閉のフェード）
    PauseChoice choice_ = PauseChoice::kNone;   // 選ばれた項目
    uint32_t selectedIndex_ = 0;                // 今選んでいる項目（上から数えた番号）
    float previousStickY_ = 0.0f;               // 前のフレームの左スティックの上下（倒した瞬間の判定に使う）
    bool isTextFading_ = false;                 // 文字を薄めて消している途中か
    float textFadeTime_ = 0.0f;                 // 文字が消えるまでの時間（秒）
    float textFadeTimer_ = 0.0f;                // 文字を薄め始めてからの時間（秒）

    // 参照（所有しない）
    GameEngine::InputCommand* inputCommand_ = nullptr;
    std::function<void()> moveCallback_; // 項目が変わったことの通知先（GameSceneが設定する）

    // 描画
    std::unique_ptr<GameEngine::Sprite> dimSprite_;     // 画面を暗くする板
    std::unique_ptr<GameEngine::Sprite> panelFace_;     // 選択肢の後ろの板の面
    std::unique_ptr<GameEngine::Sprite> panelEdge_;     // 選択肢の後ろの板の縁と割れ目
    std::unique_ptr<GameEngine::Sprite> markerFace_;    // 選んでいる項目の印（六角キーの面）
    std::unique_ptr<GameEngine::Sprite> markerRim_;     // 選んでいる項目の印（六角キーの縁）
    std::unique_ptr<OutlinedText> titleText_;           // 見出し「PAUSE」
    std::array<std::unique_ptr<OutlinedText>, kOptionCount> optionTexts_; // 選択肢（上から「つづける」「やり直す」「タイトルへ」）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
