#pragma once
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
/// ゲームの終わり方。見出しの文字と色を切り替える。
/// </summary>
enum class GameEndType {
    kGameOver,  // HPが0になった
    kClear,     // クリアした
};

/// <summary>
/// 終わったあとに選ばれた行き先。
/// </summary>
enum class GameEndChoice {
    kNone,      // まだ選ばれていない
    kBossRetry, // ボス戦から（Gameシーンを大ボス戦から。C10）
    kRetry,     // やり直す・最初から（Gameシーンを最初から）
    kTitle,     // タイトルへ
};

/// <summary>
/// ゲームの終わりの表示（C7で作り直し）。画面に暗い紺の半透明の板を重ね、凍った文字の見出し（GAME OVER / CLEAR）を
/// 少し大きい所から縮みながら出す。待ち時間のあとに、操作方法のパネルと同じ砕けた氷の板の上へ「やり直す」「タイトルへ」を縦に並べ、
/// 選んでいる項目は白と左の六角キーの印、選んでいない項目は灰青で示す。上下で選び、決定で行き先を確定する。
/// 大ボス戦に着いてからのゲームオーバー（C10）は「ボス戦から」「最初から」「タイトルへ」の3つになる。位置と板の大きさは別の調整値（BossRetryOption）。
/// ゲームオーバーの凍り付きの間は、画面全体に淡い水色を薄く重ねる（PlayFreeze）。
/// クリア（C9「氷の世界が輝く」）では、暗い紺の板を薄くし、淡い白水色の光を画面に重ね、「CLEAR」の後ろに光る氷の板を置いて、
/// 板の上に斜めのきらめきの帯を間を空けて走らせる（UpdateClear。調整値「Clear」）。
/// 幕は文字を隠せないため、幕が閉じる間はGameSceneの指示で文字を薄めて消す（FadeOutTexts）。
/// 時間は止まらない時間（FpsCounter::GetDeltaTime）で数える。選ばれた行き先はGetChoiceで返し、シーンの終了と遷移先はGameSceneが決める。
/// </summary>
class GameOverView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 文字と絵を準備する。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="inputCommand">入力機能。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="whiteTextureHandle">暗くする板と淡い水色の板の画像のハンドル</param>
    /// <param name="guideTextures">選択肢の板（panelFace、panelEdge）と印（keyFace、keyRim）に使う、操作方法のパネルの画像</param>
    /// <param name="clearSlabFaceTextureHandle">クリアの光る氷の板の面の画像（ClearSlabFace.png。白一色で形はアルファ）のハンドル</param>
    /// <param name="clearSlabGlintTextureHandle">クリアの板の上を走るきらめきの帯の画像（ClearSlabGlint.png。帯が走るコマを縦横に並べた絵）のハンドル</param>
    GameOverView(GameEngine::InputCommand* inputCommand, GameEngine::FontManager* fontManager, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures,
        uint32_t clearSlabFaceTextureHandle, uint32_t clearSlabGlintTextureHandle);
    ~GameOverView() override = default;

    /// <summary>
    /// 凍り付きの淡い水色を進め、開いている間は待ち時間を数え、選択と決定の入力を受け付け、表示を更新する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 凍り付きの淡い水色と、開いている間の板と文字を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 表示を始める。待ち時間を0から数え、一番上の選択肢を選んだ状態にする。
    /// </summary>
    /// <param name="endType">ゲームの終わり方。見出しが決まる。</param>
    /// <param name="hasBossRetry">「ボス戦から」を加えた3つの選択肢にするか。falseなら「やり直す」「タイトルへ」の2つ。</param>
    void Open(GameEndType endType, bool hasBossRetry);

    /// <summary>
    /// ゲームオーバーの凍り付きの入りで呼ぶ。画面全体に淡い水色をfreezeTintTimeの間に薄く重ねていく（色が抜けたように見せる）。
    /// </summary>
    void PlayFreeze();

    /// <summary>
    /// 文字をtime秒で薄めて消し始める。幕は文字を隠せないため、幕が閉じる間にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="time">消えるまでの時間（秒。止まらない時間）</param>
    void FadeOutTexts(float time);

    /// <summary>
    /// 表示中かを返す。
    /// </summary>
    bool IsOpen() const { return isOpen_; }

    /// <summary>
    /// 選ばれた行き先を返す。待ち時間が過ぎて選択肢が出てからの決定だけが対象。決まるまではkNone。
    /// </summary>
    GameEndChoice GetChoice() const { return choice_; }

    /// <summary>
    /// 選んでいる項目が実際に変わるたびに呼ぶ関数を設定する（カーソルの音に使う）。端で動かないときは呼ばない。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetMoveCallback(const std::function<void()>& callback) { moveCallback_ = callback; }

private:
    // 選択肢の並び（上から）。kBossRetryは「ボス戦から」を出すときだけ使う
    enum class Option {
        kBossRetry,
        kRetry,
        kTitle,
    };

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
    /// 「ボス戦から」を加えた3つの選択肢のときの、位置と板の大きさの調整値を登録する（サブグループ「BossRetryOption」）。
    /// </summary>
    void RegisterBossRetryOptionParameters();

    /// <summary>
    /// 画面に重ねる板の調整値を登録する。
    /// </summary>
    void RegisterScreenParameters();

    /// <summary>
    /// クリアの光・板・きらめきの調整値を登録する（サブグループ「Clear」）。
    /// </summary>
    void RegisterClearParameters();

    /// <summary>
    /// 文字と絵を作る。
    /// </summary>
    void CreateViews(const GameEngine::Font* font, uint32_t whiteTextureHandle, const ControlGuideTextures& guideTextures);

    /// <summary>
    /// クリアの光と、光る氷の板と、きらめきの帯の絵を作る。
    /// </summary>
    void CreateClearViews(uint32_t whiteTextureHandle, uint32_t slabFaceTextureHandle, uint32_t slabGlintTextureHandle);

    /// <summary>
    /// 上下の入力（キー・十字キーは押した瞬間、スティックは倒した瞬間）で選択を1段動かし、
    /// 決定の入力があれば行き先を確定する。選択肢が出ていないあいだと、確定後は何もしない。
    /// </summary>
    void UpdateSelection();

    /// <summary>
    /// スティックの上下を、前のフレームと比べて倒した瞬間だけ読む。毎フレーム呼んで前の状態を更新する。
    /// </summary>
    /// <param name="isUp">倒した瞬間が上向きならtrue</param>
    /// <param name="isDown">倒した瞬間が下向きならtrue</param>
    void ReadStickEdge(bool& isUp, bool& isDown);

    /// <summary>
    /// 凍り付きの淡い水色の板を、PlayFreezeからの時間に合わせて置く。
    /// </summary>
    void UpdateFreezeTint();

    /// <summary>
    /// 暗い板と見出しを、開いてからの時間に合わせて置く。見出しは少し大きい所から縮みながら現れる。
    /// </summary>
    /// <param name="textAlpha">文字の濃さの倍率（幕が閉じる間に薄める分）</param>
    void UpdateTitle(float textAlpha);

    /// <summary>
    /// クリアの淡い白水色の光と光る氷の板を、開いてからの時間に合わせて置く。板は見出しと同じく少し大きい所から縮みながら現れる。
    /// きらめきの帯は、最初の待ちの後にsweepTimeで板を横切り、intervalの間を空けてくり返す。
    /// </summary>
    void UpdateClear();

    /// <summary>
    /// きらめきの帯の絵から、今のコマを選んでUVを合わせる。走っていない間はfalseを返す。
    /// </summary>
    /// <returns>帯が板の上を走っている間はtrue</returns>
    bool UpdateClearGlintFrame();

    /// <summary>
    /// 選択肢の板・印・文字を、待ち時間のあとの時間と選んでいる項目に合わせて置く。
    /// </summary>
    /// <param name="textAlpha">文字の濃さの倍率（幕が閉じる間に薄める分）</param>
    void UpdateOptions(float textAlpha);

    /// <summary>
    /// 今出している中で、一番上の選択肢を返す。
    /// </summary>
    Option GetTopOption() const { return hasBossRetry_ ? Option::kBossRetry : Option::kRetry; }

    /// <summary>
    /// 選択肢の文字を返す。
    /// </summary>
    OutlinedText* GetOptionText(Option option) const;

    /// <summary>
    /// 選択肢の中心（画面座標）を返す。一番上の位置から、並びの順に間隔を空ける。
    /// </summary>
    Vector2 CalcOptionPosition(Option option) const;

    /// <summary>
    /// 選択肢の後ろの板を置く。3つのときは位置と大きさの調整値が変わる。
    /// </summary>
    /// <param name="optionFade">選択肢の現れ具合（0〜1）</param>
    void UpdateOptionPanel(float optionFade);

    /// <summary>
    /// 選んでいる項目の左に印を置く。文字の大きさを設定した後に呼ぶ。
    /// </summary>
    /// <param name="alpha">印の濃さの倍率（0〜1）</param>
    void UpdateMarker(float alpha);

    /// <summary>
    /// 幕が閉じる間に薄める、文字の濃さの倍率（0〜1）を返す。薄め始めていなければ1。
    /// </summary>
    float CalcTextAlpha() const;

    /// <summary>
    /// 0〜1の進みを、速く動き始めてゆっくり止まる形へ変える（ease out cubic）。
    /// </summary>
    static float EaseOut(float t);

private:
    // 調整値（時間）
    float retryWaitTime_ = 1.0f;                          // 選択肢を出して決定を受け付けるまでの待ち時間（秒）
    float fadeInTime_ = 0.4f;                             // 板と見出しが現れるまでの時間（秒。見出しはこの間に縮んで止まる）
    float freezeTintTime_ = 0.8f;                         // 凍り付きの淡い水色が濃くなり切るまでの時間（秒。凍り付きと同じ長さ）（仮）

    // 調整値（見出し）
    Vector2 titlePosition_ = { 640.0f, 260.0f };          // 見出しの中心（画面座標）
    float titleSize_ = 96.0f;                             // 見出しの文字の大きさ（px）
    float titleStartScale_ = 1.15f;                       // 現れ始めの見出しの大きさの倍率（ここから1へ縮む）（仮）
    Vector4 gameOverColor_ = { 0.85f, 0.95f, 1.0f, 1.0f };  // 「GAME OVER」の色（霜の白に近い淡い水色）
    Vector4 clearColor_ = { 0.55f, 0.9f, 1.0f, 1.0f };      // 「CLEAR」の色（水色）
    Vector4 titleOutlineColor_ = { 0.03f, 0.06f, 0.16f, 1.0f }; // 見出しの縁の色（暗い紺）
    Vector4 titleShadowColor_ = { 0.0f, 0.02f, 0.08f, 0.6f };   // 見出しの影の色
    float titleOutlineRatio_ = 0.07f;                     // 見出しの縁の太さ（文字の大きさに対する割合）（仮）

    // 調整値（選択肢）
    Vector2 optionPosition_ = { 640.0f, 420.0f };         // 一番上の選択肢の中心（画面座標）
    float optionSpacing_ = 70.0f;                         // 選択肢の縦の間隔（px）
    float optionSize_ = 44.0f;                            // 選択肢の文字の大きさ（px）
    Vector4 selectedColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };       // 選んでいる項目の色（白）
    Vector4 unselectedColor_ = { 0.5f, 0.6f, 0.72f, 1.0f };    // 選んでいない項目の色（灰青）
    Vector2 panelSize_ = { 380.0f, 200.0f };              // 選択肢の後ろの板の大きさ（px）（仮）
    Vector2 panelOffset_ = { 0.0f, 35.0f };               // 板の中心の、一番上の選択肢の中心からのずれ（px）（仮）
    Vector4 panelColor_ = { 0.05f, 0.08f, 0.2f, 0.6f };   // 板の面（暗い紺。アルファが板の透明度）
    Vector4 panelEdgeColor_ = { 0.4f, 0.8f, 1.0f, 1.0f }; // 板の縁と割れ目（水色）
    float markerSize_ = 30.0f;                            // 選んでいる項目の左の印（六角キー）の一辺（px）（仮）
    float markerGap_ = 18.0f;                             // 印の右端と、選んでいる項目の左端の距離（px）（仮）
    Vector4 markerFaceColor_ = { 0.05f, 0.08f, 0.2f, 1.0f }; // 印の面（暗い紺）
    Vector4 markerRimColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };    // 印の縁（水色）
    float stickThreshold_ = 0.5f;                         // スティックを倒したと見なすしきい値（0〜1）

    // 調整値（「ボス戦から」を加えた3つの選択肢のとき。C10）
    Vector2 bossOptionPosition_ = { 640.0f, 400.0f };     // 一番上の選択肢の中心（画面座標）（仮）
    float bossOptionSpacing_ = 70.0f;                     // 選択肢の縦の間隔（px）（仮）
    Vector2 bossPanelSize_ = { 380.0f, 270.0f };          // 選択肢の後ろの板の大きさ（px）（仮）
    Vector2 bossPanelOffset_ = { 0.0f, 70.0f };           // 板の中心の、一番上の選択肢の中心からのずれ（px）（仮）

    // 調整値（画面に重ねる板）
    Vector4 dimColor_ = { 0.02f, 0.04f, 0.12f, 0.55f };   // 画面を暗くする板（暗い紺の半透明）（仮）
    Vector4 freezeTintColor_ = { 0.75f, 0.9f, 1.0f, 0.2f }; // 凍り付きで画面に重ねる淡い水色（アルファが濃さ）（仮）

    // 調整値（クリア。C9）
    float clearDimAlpha_ = 0.25f;                          // クリアのときの暗い紺の板の濃さ（普段はdimColorのアルファ）（仮）
    Vector4 clearLightColor_ = { 0.85f, 0.97f, 1.0f, 0.16f }; // 画面に重ねる淡い白水色の光（アルファが濃さ）（仮）
    float clearLightTime_ = 0.8f;                          // 光が濃くなり切るまでの時間（秒）（仮）
    Vector2 clearSlabSize_ = { 620.0f, 232.0f };           // 光る氷の板の大きさ（px。見出しの中心に置く）（仮）
    Vector4 clearSlabColor_ = { 0.6f, 0.9f, 1.0f, 0.7f };  // 光る氷の板の色（アルファが板の濃さ）（仮）
    Vector4 clearGlintColor_ = { 1.0f, 1.0f, 1.0f, 0.9f }; // きらめきの帯の色（仮）
    float clearGlintDelay_ = 0.6f;                         // 開いてから1回目のきらめきまでの時間（秒）（仮）
    float clearGlintSweepTime_ = 0.6f;                     // きらめきの帯が板を横切る時間（秒）（仮）
    float clearGlintInterval_ = 2.2f;                      // きらめきの間を空ける時間（秒）（仮）

    // 定数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr uint32_t kTitleMaxLength = 12;      // 見出しの最大文字数（「GAME OVER」が入る）
    static constexpr uint32_t kOptionMaxLength = 8;      // 選択肢の最大文字数
    static constexpr int32_t kClearGlintColumns = 4;     // きらめきの帯の絵のコマの横の数（画像の作りで決まる）
    static constexpr int32_t kClearGlintRows = 8;        // きらめきの帯の絵のコマの縦の数（画像の作りで決まる。左上から横へ順に並ぶ）
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium"; // フォントの登録名
    inline static const char* kMenuUpCommand = "MenuUp";                 // 上へ動かすコマンド（GameSceneが登録する）
    inline static const char* kMenuDownCommand = "MenuDown";             // 下へ動かすコマンド（GameSceneが登録する）
    inline static const char* kDecideCommand = "Decide";                 // 決定のコマンド（GameSceneが登録する）
    inline static const char* kDebugName = "GameOverView";

    // 状態
    bool isOpen_ = false;                       // 表示中か
    GameEndChoice choice_ = GameEndChoice::kNone;  // 選ばれた行き先
    Option selectedOption_ = Option::kRetry;    // 今選んでいる項目
    bool hasBossRetry_ = false;                 // 「ボス戦から」を加えた3つの選択肢を出すか
    GameEndType endType_ = GameEndType::kGameOver; // 終わり方
    float timer_ = 0.0f;                        // 開いてからの経過時間（秒）
    float previousStickY_ = 0.0f;               // 前のフレームの左スティックの上下（倒した瞬間の判定に使う）
    bool isFreezing_ = false;                   // 凍り付きの淡い水色を出しているか
    float freezeTimer_ = 0.0f;                  // PlayFreezeからの時間（秒）
    bool isTextFading_ = false;                 // 文字を薄めて消している途中か
    float textFadeTime_ = 0.0f;                 // 文字が消えるまでの時間（秒）
    float textFadeTimer_ = 0.0f;                // 文字を薄め始めてからの時間（秒）

    // 参照（所有しない）
    GameEngine::InputCommand* inputCommand_ = nullptr;
    std::function<void()> moveCallback_; // 項目が変わったことの通知先（GameSceneが設定する）

    // 描画
    std::unique_ptr<GameEngine::Sprite> freezeSprite_;  // 凍り付きで画面に重ねる淡い水色の板
    std::unique_ptr<GameEngine::Sprite> dimSprite_;     // 画面を暗くする板
    std::unique_ptr<GameEngine::Sprite> panelFace_;     // 選択肢の後ろの板の面
    std::unique_ptr<GameEngine::Sprite> panelEdge_;     // 選択肢の後ろの板の縁と割れ目
    std::unique_ptr<GameEngine::Sprite> markerFace_;    // 選んでいる項目の印（六角キーの面）
    std::unique_ptr<GameEngine::Sprite> markerRim_;     // 選んでいる項目の印（六角キーの縁）
    std::unique_ptr<GameEngine::Sprite> clearLightSprite_; // クリアで画面に重ねる淡い白水色の光
    std::unique_ptr<GameEngine::Sprite> clearSlab_;     // クリアの「CLEAR」の後ろの光る氷の板
    std::unique_ptr<GameEngine::Sprite> clearGlint_;    // クリアの板の上を走るきらめきの帯
    std::unique_ptr<OutlinedText> titleText_;           // 見出し
    std::unique_ptr<OutlinedText> bossRetryText_;       // 「ボス戦から」
    std::unique_ptr<OutlinedText> retryText_;           // 「やり直す」（3つの選択肢のときは「最初から」）
    std::unique_ptr<OutlinedText> backToTitleText_;     // 「タイトルへ」

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
