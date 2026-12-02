#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "IGameObject.h"
#include "FontManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"
#include "Application/Game/UI/OutlinedText.h"

/// <summary>
/// フェーズが進んだことの表示。画面の中央より少し上に、上に小さく「PHASE」、真ん中に大きく数字、数字の右下に小さく「/ 10」を出す。
/// 最後のフェーズは、上に小さく「FINAL」、真ん中に大きく「PHASE」（分母は出さない）。文字は白で縁は紺、後ろにHIT表示と同じ水色の半透明の氷の破裂を置く。
/// 待ち時間の後に、「PHASE」「FINAL」は字の間が広い状態から詰まりながら止まり、大きな文字は弾んで止まる。
/// しばらくとどまった後、文字は一瞬で消え、文字のあった範囲から氷のかけらの絵が外へ飛び散り、回りながら薄れる。常時表示はしない。
/// 出た瞬間に、GameSceneが渡した関数を呼ぶ（自機の足元の衝撃波に使う）。
/// PhaseDirectorを知らず、GameSceneからフェーズの番号と数を受け取る。動きはゲームの時間で進める。
/// </summary>
class PhaseBannerView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 文字・破裂・かけらのスプライトを作り、調整値を登録する。フォントが見つからなければ例外を投げる。
    /// </summary>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="burstTextureHandle">氷の破裂の画像（ComboBurst.png）のハンドル</param>
    /// <param name="shardTextureHandles">氷のかけらの画像（PhaseShard01〜04.png。白一色で形はアルファ）のハンドル。空なら例外を投げる</param>
    PhaseBannerView(GameEngine::FontManager* fontManager, uint32_t burstTextureHandle, const std::vector<uint32_t>& shardTextureHandles);
    ~PhaseBannerView() override = default;

    /// <summary>
    /// 待ち時間と表示の時間を進め、文字・破裂・かけらを更新する。とどまる時間を過ぎたら文字を割り、かけらも消えたら表示を終える。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 表示中で、待ち時間が過ぎていて、描く設定のときだけ、破裂・かけら・文字の順に描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// フェーズの表示を始める。表示中なら新しいフェーズで始め直す（飛んでいるかけらも消す）。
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

    /// <summary>
    /// 文字が出た瞬間（待ち時間が過ぎたとき）に呼ぶ関数を設定する。
    /// </summary>
    /// <param name="callback">呼ぶ関数。空なら何も呼ばない</param>
    void SetAppearCallback(std::function<void()> callback) { appearCallback_ = std::move(callback); }

private:
    // 飛び散る氷のかけら1つ
    struct Shard {
        std::unique_ptr<GameEngine::Sprite> sprite;
        Vector2 start = { 0.0f, 0.0f };          // 飛び始めた位置（画面の座標）
        Vector2 velocity = { 0.0f, 0.0f };       // 飛び始めの速さ（px/秒。だんだん遅くなり、消えるときに0）
        float size = 0.0f;                       // 飛び始めの一辺（px）
        float angle = 0.0f;                      // 飛び始めの向き（ラジアン）
        float spin = 0.0f;                       // 回る速さ（ラジアン/秒）
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    // 文字の置き方を決めた結果（かけらを散らす範囲にも使う）
    struct Layout {
        Vector2 min = { 0.0f, 0.0f };            // 文字のあった範囲の左上（画面の座標）
        Vector2 max = { 0.0f, 0.0f };            // 文字のあった範囲の右下
        float bigFontSize = 0.0f;                // 大きな文字の、弾みを含む大きさ（px）
        float groupWidth = 0.0f;                 // 大きな文字と分母を合わせた幅（px）
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 時間と弾みの調整値を登録する。
    /// </summary>
    void RegisterTimeParameters();

    /// <summary>
    /// 文字の組み方（位置・大きさ・字の間）の調整値を登録する。
    /// </summary>
    void RegisterLayoutParameters();

    /// <summary>
    /// 色と破裂の調整値を登録する。
    /// </summary>
    void RegisterLookParameters();

    /// <summary>
    /// 氷のかけらの調整値を登録する。
    /// </summary>
    void RegisterShardParameters();

    /// <summary>
    /// 出てからの時間で、弾みの大きさの倍率を求める。0から始まり、1を越えてから1へ戻る（ease out back）。
    /// </summary>
    float CalcPopScale() const;

    /// <summary>
    /// 出てからの時間で、字の間が詰まる進み具合を求める。0で一番広く、1で止まる（ease out cubic）。
    /// </summary>
    float CalcSpreadProgress() const;

    /// <summary>
    /// 上の小さな文字・大きな文字・分母の位置・大きさ・字の間・色を反映し、文字のあった範囲を返す。
    /// </summary>
    Layout PlaceTexts();

    /// <summary>
    /// 破裂の位置・大きさ・色を反映する。文字が割れた後は、割れたときの大きさのまま薄れる。
    /// </summary>
    void PlaceBurst();

    /// <summary>
    /// 文字を消し、文字のあった範囲から氷のかけらを外へ飛ばし始める。
    /// </summary>
    void Shatter();

    /// <summary>
    /// 飛んでいる氷のかけらの位置・向き・大きさ・色を反映する。
    /// </summary>
    void PlaceShards();

    /// <summary>
    /// 範囲[min, max]の一様な乱数を返す（シード固定）。
    /// </summary>
    float RandomRange(float min, float max);

    /// <summary>
    /// 縁取り文字の見た目の設定を作る。
    /// </summary>
    OutlinedText::Style MakeStyle() const;

private:
    // 調整値（時間）
    float popTime_ = 0.35f;                                // 大きな文字が弾んで出る時間（秒）（仮）
    float popOvershoot_ = 2.5f;                            // 弾む大きさ（ease out backの強さ）（仮）
    float spreadTime_ = 0.45f;                             // 「PHASE」「FINAL」の字の間が詰まって止まるまでの時間（秒。この間に薄い所から濃くなる）（仮）
    float holdTime_ = 1.5f;                                // 出てから文字が割れるまでの時間（秒。弾む時間を含む）（仮）
    float fadeTime_ = 0.4f;                                // 割れた後、後ろの破裂が薄れて消えるまでの時間（秒）（仮）

    // 調整値（組み方）
    Vector2 center_ = { 640.0f, 250.0f };                  // 大きな文字の中心（画面の座標。中央より少し上）（仮）
    float numberFontSize_ = 128.0f;                        // 大きな数字の大きさ（px）（仮）
    float finalFontSize_ = 100.0f;                         // 最後のフェーズの大きな「PHASE」の大きさ（px）（仮）
    float labelFontSize_ = 34.0f;                          // 上の小さな「PHASE」「FINAL」の大きさ（px）（仮）
    float totalFontSize_ = 40.0f;                          // 右下の小さな「/ 10」の大きさ（px）（仮）
    float labelOffsetRatio_ = 0.62f;                       // 上の小さな文字の中心の、大きな文字の中心からの高さ（大きな文字の大きさに対する割合。上へ）（仮）
    Vector2 totalOffsetRatio_ = { 0.06f, 0.26f };          // 「/ 10」の左端の、大きな文字の右端からのずれと、中心の、大きな文字の中心からの下へのずれ（大きな文字の大きさに対する割合）（仮）
    float letterSpacing_ = 0.25f;                          // 止まったときの「PHASE」「FINAL」の字の間（em）（仮）
    float spreadSpacing_ = 1.4f;                           // 出始めに、止まったときの字の間へ足す分（em）（仮）

    // 調整値（見た目）
    Vector2 burstSizeRatio_ = { 1.5f, 2.2f };              // 破裂の大きさ（横は大きな文字と分母の幅、縦は大きな文字の大きさに対する割合）（仮）
    Vector4 textColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };       // 文字の色（白）
    Vector4 outlineColor_ = { 0.05f, 0.08f, 0.2f, 1.0f };  // 縁の色（暗い紺。HIT表示と同じ）
    Vector4 shadowColor_ = { 0.02f, 0.03f, 0.1f, 0.6f };   // 影の色（HIT表示と同じ）
    Vector4 burstColor_ = { 0.4f, 0.8f, 1.0f, 0.45f };     // 破裂の色（水色の半透明。HIT表示と同じ）
    float outlineRatio_ = 0.06f;                           // 縁の太さ（文字の大きさに対する割合）
    Vector2 shadowRatio_ = { 0.06f, 0.06f };               // 影のずれ（文字の大きさに対する割合。右下）

    // 調整値（氷のかけら）
    int32_t shardCount_ = 14;                              // 飛び散るかけらの数（kMaxShardsまで）（仮）
    Vector2 shardSpeed_ = { 280.0f, 620.0f };              // 飛び始めの速さの最小と最大（px/秒）（仮）
    Vector2 shardSize_ = { 26.0f, 54.0f };                 // 一辺の最小と最大（px）（仮）
    float shardSpin_ = 9.0f;                               // 回る速さの最大（ラジアン/秒。向きは乱数）（仮）
    float shardLifeTime_ = 0.75f;                          // 飛び始めてから消えるまでの時間（秒）（仮）
    float shardEndScale_ = 0.5f;                           // 消えるときの大きさの倍率（仮）
    Vector4 shardColorA_ = { 0.4f, 0.8f, 1.0f, 1.0f };     // かけらの色1（水色）。半分ずつ色1と色2にする
    Vector4 shardColorB_ = { 1.0f, 1.0f, 1.0f, 1.0f };     // かけらの色2（白）

    // 定数
    static constexpr uint32_t kMaxLength = 8;              // 1つの文字の最大文字数（「PHASE」「FINAL」「/ 10」が入る）
    static constexpr int32_t kMaxShards = 32;              // かけらの最大数（事前に作るスプライトの数）
    static constexpr uint32_t kRandomSeed = 20261202u;     // かけらの乱数のシード
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium"; // フォントの登録名
    inline static const char* kPhaseText = "PHASE";
    inline static const char* kFinalText = "FINAL";
    inline static const char* kDebugName = "PhaseBannerView";

    // 状態
    bool isActive_ = false;                                // 表示中か（待ち時間と、かけらが飛んでいる間を含む）
    bool hasAppeared_ = false;                             // 待ち時間が過ぎて文字が出たか
    bool isShattered_ = false;                             // 文字が割れたか
    bool isFinal_ = false;                                 // 最後のフェーズの表示か
    int32_t activeShardCount_ = 0;                         // 飛ばしているかけらの数（割れたときの数）
    float delayTimer_ = 0.0f;                              // 出るまでの残りの待ち時間（秒）
    float timer_ = 0.0f;                                   // 出てからの時間（秒）
    Layout layout_;                                        // 最後に置いた文字の範囲（割れた後の破裂とかけらに使う）
    bool isVisible_ = true;                                // 描くか
    std::mt19937 random_{ kRandomSeed };                   // かけらの乱数
    std::function<void()> appearCallback_;                 // 文字が出た瞬間に呼ぶ関数

    // 描画
    std::unique_ptr<OutlinedText> label_;                  // 上の小さな「PHASE」「FINAL」
    std::unique_ptr<OutlinedText> big_;                    // 真ん中の大きな数字（最後のフェーズは「PHASE」）
    std::unique_ptr<OutlinedText> total_;                  // 右下の小さな「/ 10」（最後のフェーズは出さない）
    std::unique_ptr<GameEngine::Sprite> burst_;            // 氷の破裂（文字の後ろ）
    std::array<Shard, kMaxShards> shards_;                 // 氷のかけら
    std::vector<uint32_t> shardTextureHandles_;            // かけらの画像のハンドル（どれを使うかは乱数）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
