#pragma once
#include <cstdint>
#include <memory>
#include "Model.h"
#include "ModelComponent.h"
#include "RenderQueue.h"
#include "DebugParameter.h"
#include "Matrix4x4.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 自機と照準の描画に使うモデルと画像。GameSceneが取得して渡す。モデルは管理クラスが所有する。
/// </summary>
struct PlayerViewAssets {
    GameEngine::Model* core = nullptr;  // 宙に浮くつらら核（playerCore.gltf。先端が+Z、原点は太い所の中心）
    GameEngine::Model* frame = nullptr; // 核を囲む六角形の枠（hpFrame.gltf。輪はXY平面にある）
    GameEngine::Model* aimPlate = nullptr; // 照準マークの板（planeXZ.obj）
    uint32_t aimTextureHandle = 0;         // 照準マークの丸い絵
    GameEngine::Model* shadowPlate = nullptr; // 丸影の板（planeXZ.obj）
    uint32_t shadowDiscTextureHandle = 0;     // 丸影の暗い円の絵（PlayerShadowDisc.png）
    uint32_t shadowRingTextureHandle = 0;     // 丸影の水色の輪の絵（PlayerShadowRing.png）
};

/// <summary>
/// 自機の見た目。浮いたつらら核と、撃つ向きに直交して前後の軸まわりに回る2つの六角形の枠（銃身の輪）で描く。
/// 核と枠はまとめて狙いの向きへ滑らかに向く。
/// 位置と状態（狙いの向き・チャージの進み具合・連鎖中か・氷霧の発生）はPlayerから渡され、ゲームのルールは知らない。
/// 枠の回転はチャージで遅くなり、氷塊が飛んでいる間は速くなる。氷霧を出した瞬間は核と枠が一瞬大きくなる。
/// Update / Draw / PlayPulseの形を保てば、このクラスごと差し替えられる。
/// </summary>
class PlayerView {
public:
    /// <summary>
    /// 核と枠のモデルから描画の部品を作り、調整値を登録する。モデルが足りなければ例外を投げる。
    /// </summary>
    explicit PlayerView(const PlayerViewAssets& assets);

    /// <summary>
    /// 調整値を反映し、向き・回転の速さ・回転角・拡縮の時間を進める。
    /// </summary>
    /// <param name="deltaTime">ゲームの経過時間（秒）</param>
    /// <param name="chargeRatio">チャージの進み具合（0〜1。チャージしていなければ0）</param>
    /// <param name="isChainActive">氷塊が1つでも飛んでいるか（連鎖中か）</param>
    /// <param name="aimDirection">狙いの向き（xがワールドのX、yがワールドのZ。長さ1）</param>
    void Update(float deltaTime, float chargeRatio, bool isChainActive, const Vector2& aimDirection);

    /// <summary>
    /// 氷霧を出した瞬間に呼ぶ。核と枠をまとめて一瞬大きくして戻す。
    /// </summary>
    void PlayPulse();

    /// <summary>
    /// 被弾した瞬間に呼ぶ。核と枠を閃光の色（白）にし、閃光の時間が過ぎたら元の色へ戻す。
    /// </summary>
    void PlayFlash();

    /// <summary>
    /// 開始のワンクッションで呼ぶ。appearDelayの後、核と枠の大きさを0から弾ませて1へ戻し（ease out back）、
    /// 枠の回転は速い倍率（appearSpinScale）から1へ落ち着かせる。時間はUpdateに渡す経過時間で進む。
    /// </summary>
    void PlayAppear();

    /// <summary>
    /// 閃光の色で描いている間かを返す。Playerはこの間、点滅で自機を消さない。
    /// </summary>
    bool IsFlashing() const { return flashTimer_ > 0.0f; }

    /// <summary>
    /// 核と枠2つを描画キューへ登録する。浮かせる高さはここで足し、位置そのものは変えない。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    /// <param name="position">自機の位置（当たり判定の位置。この真上に浮かせて描く）</param>
    void Draw(GameEngine::RenderQueue* renderQueue, const Vector3& position);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// モデルがnullptrなら例外を投げ、そうでなければそのまま返す。コンポーネントの初期化の前に確かめるために使う。
    /// </summary>
    static GameEngine::Model* RequireModel(GameEngine::Model* model);

    /// <summary>
    /// 回転の速さの倍率を、チャージと連鎖の目標へ滑らかに近づける。
    /// </summary>
    void UpdateSpinSpeed(float deltaTime, float chargeRatio, bool isChainActive);

    /// <summary>
    /// 向き（Y軸まわりの角度）を、狙いの向きへ最短の回り方で滑らかに近づける。
    /// </summary>
    /// <param name="deltaTime">ゲームの経過時間（秒）</param>
    /// <param name="aimDirection">狙いの向き（xがワールドのX、yがワールドのZ）</param>
    void UpdateFacing(float deltaTime, const Vector2& aimDirection);

    /// <summary>
    /// 氷霧の瞬間の拡縮を進め、今の倍率を求める。
    /// </summary>
    void UpdatePulse(float deltaTime);

    /// <summary>
    /// 被弾の閃光の残り時間を減らす。
    /// </summary>
    void UpdateFlash(float deltaTime);

    /// <summary>
    /// 出現の時間を進め、大きさの倍率と回転の速さの倍率を求める。出現していなければどちらも1。
    /// </summary>
    void UpdateAppear(float deltaTime);

    /// <summary>
    /// 描画の行列を作り、核と枠へ書き込む。
    /// </summary>
    /// <param name="position">自機の位置</param>
    void ApplyTransforms(const Vector3& position);

    /// <summary>
    /// 枠1つの、向きと位置を掛ける前の行列を作る。拡縮 → 前後の軸（Z）まわりの回転 → 前後への移動の順。
    /// </summary>
    /// <param name="scale">枠の大きさ（ワールドの倍率）</param>
    /// <param name="spinAngle">前後の軸まわりの回転角（ラジアン）</param>
    /// <param name="offset">核の中心から前へずらす量（ワールドの単位。負なら後ろ）</param>
    /// <returns>枠の行列（向きと位置はこの後に掛ける）</returns>
    static Matrix4x4 MakeFrameMatrix(float scale, float spinAngle, float offset);

    /// <summary>
    /// 核と枠の色を、調整値から材質へ書き込む。閃光の間は閃光の色にする。
    /// </summary>
    void ApplyColors();

private:
    // 調整値（大きさ・位置）
    float viewScale_ = 0.6f;           // 見た目の基準の大きさ（モデルの大きさへ掛ける倍率）（仮）
    float liftHeight_ = 0.6f;          // 核の中心を、自機の位置から浮かせる高さ（仮）
    float frameScaleA_ = 1.0f;         // 枠Aの大きさ（核との重なりを防ぐため、2つで変える）（仮）
    float frameScaleB_ = 1.2f;         // 枠Bの大きさ（仮）
    float frameOffsetA_ = 0.3f;        // 枠Aを核の中心から前へずらす量（モデルの単位。viewScale等を掛ける前）（仮）
    float frameOffsetB_ = -0.2f;       // 枠Bを核の中心から前へずらす量（負なら後ろ。モデルの単位）（仮）

    // 調整値（回転）
    float spinSpeedA_ = 1.5f;          // 枠Aが前後の軸まわりに回る基準の速さ（ラジアン/秒）（仮）
    float spinSpeedB_ = 1.1f;          // 枠Bが前後の軸まわりに回る基準の速さ（ラジアン/秒）（仮）
    float minChargeSpinScale_ = 0.15f; // フルチャージでの回転の速さの倍率（チャージしていなければ1）（仮）
    float chainSpinScale_ = 2.5f;      // 氷塊が飛んでいる間の回転の速さの倍率。チャージと重なったら掛け合わせる（仮）
    float spinFollowSpeed_ = 6.0f;     // 回転の速さが目標へ追いつく速さ（1/秒。大きいほど速く追いつく）（仮）

    // 調整値（向き）
    float turnFollowSpeed_ = 20.0f;    // 核と枠が狙いの向きへ追いつく速さ（1/秒。大きいほど速く向く）

    // 調整値（氷霧の拡縮）
    float pulseScale_ = 1.3f;          // 氷霧の瞬間に一番大きくなったときの倍率（仮）
    float pulseTime_ = 0.25f;          // 大きくなって戻るまでの時間（秒）（仮）

    // 調整値（色。核と枠は別々。点滅は3つまとめて行うのでここでは扱わない）
    Vector4 coreColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };  // 核の色（水色。仮）
    Vector4 frameColor_ = { 0.4f, 0.8f, 1.0f, 1.0f }; // 枠の色（水色。仮）

    // 調整値（被弾の閃光）
    Vector4 flashColor_ = { 1.0f, 1.0f, 1.0f, 1.0f }; // 閃光の間の核と枠の色（白）
    float flashTime_ = 0.1f;                           // 閃光の長さ（秒。ゲームの時間で進む）（仮）

    // 調整値（開始のワンクッションの出現）
    float appearDelay_ = 0.3f;         // 出現を始めてから、核が現れ始めるまでの時間（秒）（仮）
    float appearTime_ = 0.7f;          // 大きさ0から弾んで1に戻るまでの時間（秒）（仮）
    float appearOvershoot_ = 1.7f;     // 弾む大きさ（ease out backの強さ）（仮）
    float appearSpinScale_ = 6.0f;     // 現れ始めの枠の回転の速さの倍率（仮）
    float appearSpinTime_ = 1.4f;      // 回転の速さが1に落ち着くまでの時間（秒。出現を始めてから）（仮）

    // 定数
    static constexpr float kTwoPi = 6.2831853f;       // 回転角を巻き戻す周期（ラジアン）
    static constexpr float kPi = 3.1415927f;          // 拡縮の山の形（sin）と、向きの差を-π〜πに巻くのに使う
    inline static const char* kDebugName = "PlayerView";

    // 状態
    float facingAngle_ = 0.0f;         // 核と枠の向き（Y軸まわりのラジアン。+Zが0。初めは+Zを向く）
    float angleA_ = 0.0f;              // 枠Aの回転角（ラジアン）
    float angleB_ = 0.0f;              // 枠Bの回転角（ラジアン）
    float spinScale_ = 1.0f;           // 今の回転の速さの倍率（目標へ滑らかに近づく）
    float pulseTimer_ = 0.0f;          // 拡縮の残り時間（秒）。0なら出ていない
    float pulseMultiplier_ = 1.0f;     // 今の拡縮の倍率（核と枠に共通）
    float flashTimer_ = 0.0f;          // 閃光の残り時間（秒）。0なら出ていない
    bool isAppearing_ = false;         // 出現の途中か
    float appearTimer_ = 0.0f;         // 出現を始めてからの時間（秒）
    float appearScale_ = 1.0f;         // 今の出現の大きさの倍率（核と枠に共通。0なら描かない）
    float appearSpinMultiplier_ = 1.0f; // 今の出現の回転の速さの倍率

    // 描画（核と枠2つ。モデルのコンポーネントは別々）
    GameEngine::ModelComponent core_;
    GameEngine::ModelComponent frameA_;
    GameEngine::ModelComponent frameB_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
