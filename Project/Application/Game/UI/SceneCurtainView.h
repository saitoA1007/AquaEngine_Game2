#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>
#include "IGameObject.h"
#include "TextureManager.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector4.h"

/// <summary>
/// 氷の幕に使う画像のハンドル（Resources/Textures/UI/Curtain。白一色で形はアルファ、色はプログラムで掛ける）。
/// </summary>
struct SceneCurtainTextures {
    uint32_t white = 0;                  // 紺の地に使う白い画像（white2x2.png）
    uint32_t frostEdge = 0;              // 一辺の霜（CurtainFrostEdge.png。上の辺に付いた形で、4辺で回して使う）
    uint32_t frostFace = 0;              // 全面の霜の模様（CurtainFrostFace.png）
    uint32_t crack = 0;                  // 開くときの割れ目（CurtainCrack.png）
    std::vector<uint32_t> shards;        // 開くときに飛び散るかけら（PhaseShard01〜04.pngを大きくして流用）
};

/// <summary>
/// シーンの切り替えに使う氷の幕（C7）。閉じるときは四辺から霜が中央へ伸びて全面を覆い、
/// 開くときは水色の割れ目が走ってから、幕が消えると同時に大きな氷のかけらが画面の外へ飛び散る。
/// 各シーンが最後に1つ作る（絵の中で一番手前に描くため）。幕は文字を隠せないので、文字は各シーンが薄めて消す。
/// 「閉じたままシーンが切り替わったか」は静的なメンバで持ち、次のシーンの幕は閉じた状態から始まる。
/// 時間は止まらない時間（FpsCounter::GetDeltaTime）で進む。
/// </summary>
class SceneCurtainView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 幕の絵を作り、調整値を登録する。前のシーンが閉じたまま切り替わっていれば、閉じた状態から始める。
    /// </summary>
    /// <param name="textures">幕の画像のハンドル。かけらの画像が空なら例外を投げる</param>
    explicit SceneCurtainView(const SceneCurtainTextures& textures);
    ~SceneCurtainView() override = default;

    /// <summary>
    /// 幕の画像を取得する。取得できなかった画像はassertで知らせる。各シーンのアセットの取得で呼ぶ。
    /// </summary>
    /// <param name="textureManager">画像の取得元</param>
    /// <returns>幕の画像のハンドル</returns>
    static SceneCurtainTextures LoadTextures(GameEngine::TextureManager* textureManager);

    /// <summary>
    /// 閉じる・開くの時間を進め、絵の位置・大きさ・色を反映する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 開いている間は何も描かない。それ以外は紺の地、霜、割れ目、かけらを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 幕を閉じ切る。途中まで閉じていれば、今の進み具合から閉じ切る。閉じ切ったら「閉じたまま切り替わる」印を立てる。
    /// </summary>
    void Close();

    /// <summary>
    /// 霜を途中まで伸ばして止める（ゲームオーバーの凍り付き）。その後のCloseは今の進み具合から閉じ切る。
    /// </summary>
    /// <param name="progress">閉じ切りを1とした、霜を伸ばす割合（0〜1）</param>
    /// <param name="time">伸ばし切るまでの時間（秒）</param>
    void CloseTo(float progress, float time);

    /// <summary>
    /// 閉じた幕を開く。閉じていなければ何もしない。「閉じたまま切り替わる」印を下ろす。
    /// </summary>
    void Open();

    /// <summary>
    /// 閉じ切っているかを返す。
    /// </summary>
    bool IsClosed() const { return state_ == State::kClosed; }

    /// <summary>
    /// 開き切っている（何も描いていない）かを返す。
    /// </summary>
    bool IsOpened() const { return state_ == State::kOpened; }

    /// <summary>
    /// 閉じ切るまでの残り時間（秒）を返す。閉じていく途中でなければ0。Closeの直後に呼ぶと、文字を薄める時間に使える。
    /// </summary>
    float GetRemainingCloseTime() const;

    /// <summary>
    /// 幕に合わせた文字の濃さ（0〜1）を返す。開き切っていれば1、閉じていく間は霜の進みに合わせて薄くなり、
    /// 閉じ切っている間と開いていく間は0（幕は文字を隠せないため、開き切るまで文字を出さない）。
    /// </summary>
    float GetTextAlpha() const;

private:
    // 幕の状態
    enum class State {
        kOpened,   // 開き切っている（何も描かない）
        kClosing,  // 霜が伸びている（途中で止める場合も含む）
        kHolding,  // 霜を途中まで伸ばして止めている
        kClosed,   // 閉じ切っている
        kOpening,  // 割れ目が走り、かけらが飛び散っている
    };

    // 一辺（上・下・左・右）
    struct Edge {
        std::unique_ptr<GameEngine::Sprite> fill;   // 紺の地
        std::unique_ptr<GameEngine::Sprite> frost;  // 霜
    };

    // 飛び散るかけら1つ
    struct Shard {
        std::unique_ptr<GameEngine::Sprite> sprite;
        Vector2 start = { 0.0f, 0.0f };      // 飛び始めの位置（画面の座標）
        Vector2 velocity = { 0.0f, 0.0f };   // 速さ（px/秒。一定）
        float size = 0.0f;                   // 飛び始めの一辺（px）
        float angle = 0.0f;                  // 飛び始めの向き（ラジアン）
        float spin = 0.0f;                   // 回る速さ（ラジアン/秒）
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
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
    /// 色と霜の帯の調整値を登録する。
    /// </summary>
    void RegisterLookParameters();

    /// <summary>
    /// かけらの調整値を登録する。
    /// </summary>
    void RegisterShardParameters();

    /// <summary>
    /// 紺の地・霜・模様・割れ目・かけらの絵を作る。
    /// </summary>
    void CreateSprites(const SceneCurtainTextures& textures);

    /// <summary>
    /// 霜を今の進み具合から目標まで伸ばし始める。
    /// </summary>
    /// <param name="target">目標の進み具合（0〜1）</param>
    /// <param name="time">伸ばし切るまでの時間（秒）</param>
    void StartClosing(float target, float time);

    /// <summary>
    /// 閉じていく時間を進め、目標に届いたら閉じ切りか途中で止める状態にする。
    /// </summary>
    void UpdateClosing(float deltaTime);

    /// <summary>
    /// 開いていく時間を進め、終わったら開き切りにする。
    /// </summary>
    void UpdateOpening(float deltaTime);

    /// <summary>
    /// 四辺の紺の地と霜、全面の地と模様を、霜の進み具合に合わせて置く。
    /// </summary>
    /// <param name="progress">閉じ切りを1とした霜の進み具合</param>
    void PlaceFrost(float progress);

    /// <summary>
    /// 一辺の紺の地と霜を置く。
    /// </summary>
    /// <param name="edge">置く辺</param>
    /// <param name="origin">辺の中央の点（画面の座標）</param>
    /// <param name="rotate">回転（上の辺が0。内側へ伸びる向きになる）</param>
    /// <param name="length">辺の長さ（px）</param>
    /// <param name="depth">霜の先端の、辺からの深さ（px）</param>
    void PlaceEdge(Edge& edge, const Vector2& origin, float rotate, float length, float depth);

    /// <summary>
    /// 割れ目を、開き始めからの時間に合わせて置く。
    /// </summary>
    void PlaceCrack();

    /// <summary>
    /// かけらを画面全体に散らし、中心から外へ飛ばし始める。
    /// </summary>
    void StartShards();

    /// <summary>
    /// 飛んでいるかけらの位置・向き・大きさ・色を反映する。
    /// </summary>
    void PlaceShards();

    /// <summary>
    /// 範囲[min, max]の一様な乱数を返す（シード固定）。
    /// </summary>
    float RandomRange(float min, float max);

    /// <summary>
    /// 割れ目が走り終えて、幕が消えたかを返す。
    /// </summary>
    bool IsCrackFinished() const { return openTimer_ >= crackTime_; }

    /// <summary>
    /// 0〜1の進みを、ゆっくり始まりゆっくり止まる形へ変える（ease in out cubic）。
    /// </summary>
    static float EaseInOut(float t);

private:
    // 調整値（時間）
    float closeTime_ = 0.5f;                                // 開き切りから閉じ切るまでの時間（秒）（仮）
    float openTime_ = 0.6f;                                 // 開き始めから、かけらが消えるまでの時間（秒）（仮）
    float crackTime_ = 0.15f;                               // 割れ目が走ってから幕が消えるまでの時間（秒。openTimeに含む）（仮）

    // 調整値（見た目）
    Vector4 curtainColor_ = { 0.03f, 0.06f, 0.14f, 1.0f };  // 紺の地の色
    Vector4 frostColor_ = { 0.75f, 0.92f, 1.0f, 0.9f };     // 四辺の霜の色（淡い水色）
    Vector4 faceColor_ = { 0.55f, 0.8f, 1.0f, 0.35f };      // 閉じ切った幕の霜の模様の色
    Vector4 crackColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };       // 割れ目の色（水色）
    float frostHeight_ = 160.0f;                            // 霜の帯の高さ（px）（仮）
    float fillRatio_ = 0.6f;                                // 霜の帯の中で紺の地が終わる位置（帯の先端からの割合）（仮）
    float faceStart_ = 0.5f;                                // 霜の模様が見え始める進み具合（ここから閉じ切りまでに濃くなる）（仮）

    // 調整値（かけら）
    int32_t shardCount_ = 18;                               // 飛び散るかけらの数（kMaxShardsまで）（仮）
    Vector2 shardSize_ = { 120.0f, 260.0f };                // 一辺の最小と最大（px）（仮）
    Vector2 shardSpeed_ = { 500.0f, 1100.0f };              // 中心から外へ飛ぶ速さの最小と最大（px/秒）（仮）
    float shardSpin_ = 4.0f;                                // 回る速さの最大（ラジアン/秒。向きは乱数）（仮）
    float shardEndScale_ = 1.4f;                            // 消えるときの大きさの倍率（手前へ飛ぶように大きくする）（仮）
    Vector4 shardColorA_ = { 0.12f, 0.22f, 0.42f, 1.0f };   // かけらの色1（幕の紺に近い青）
    Vector4 shardColorB_ = { 0.75f, 0.92f, 1.0f, 1.0f };    // かけらの色2（霜の淡い水色）

    // 定数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr uint32_t kEdgeCount = 4;               // 辺の数（上・下・左・右）
    static constexpr int32_t kMaxShards = 32;               // かけらの最大数（事前に作るスプライトの数）
    static constexpr uint32_t kRandomSeed = 20261204u;      // かけらの乱数のシード
    inline static const char* kDebugName = "SceneCurtain";

    // 状態
    State state_ = State::kOpened;
    float progress_ = 0.0f;                                 // 霜の進み具合（0で何もなし、1で閉じ切り）
    float segmentStart_ = 0.0f;                             // 今の閉じる動きを始めたときの進み具合
    float segmentTarget_ = 0.0f;                            // 今の閉じる動きの目標の進み具合
    float segmentTime_ = 0.0f;                              // 今の閉じる動きの長さ（秒）
    float segmentTimer_ = 0.0f;                             // 今の閉じる動きの経過時間（秒）
    float openTimer_ = 0.0f;                                // 開き始めてからの時間（秒）
    int32_t activeShardCount_ = 0;                          // 飛ばしているかけらの数
    std::mt19937 random_{ kRandomSeed };                    // かけらの乱数

    // 閉じたままシーンが切り替わったか（シーンをまたいで残す。InputDeviceTracker::lastDevice_と同じやり方）
    inline static bool isCarriedClosed_ = false;

    // 描画
    std::array<Edge, kEdgeCount> edges_;                    // 上・下・左・右の紺の地と霜
    std::unique_ptr<GameEngine::Sprite> fullFill_;          // 閉じ切りの近くで全面を覆う紺の地
    std::unique_ptr<GameEngine::Sprite> face_;              // 全面の霜の模様
    std::unique_ptr<GameEngine::Sprite> crack_;             // 開くときの割れ目
    std::array<Shard, kMaxShards> shards_;                  // 飛び散るかけら
    std::vector<uint32_t> shardTextureHandles_;             // かけらの画像（どれを使うかは乱数）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
