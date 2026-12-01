#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Matrix4x4.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 中ボスのレーザー1本の、そのフレームの形と状態。中ボスが毎フレーム作ってBossLaserPoolへ出す。
/// </summary>
struct BossLaserBeam {
    Vector3 origin = { 0.0f, 0.0f, 0.0f };    // 根元（中ボスの中心。XZを使う）
    Vector3 direction = { 0.0f, 0.0f, 1.0f }; // 向き（XZ、長さ1）
    float width = 0.8f;                       // 太さ（ワールド単位）
    float length = 20.0f;                     // 長さ（ワールド単位）
    bool isFiring = false;                    // 撃っているか（falseなら予告）
    float elapsed = 0.0f;                     // 予告か発射を始めてからの時間（秒。予告の点滅に使う）
    int32_t damage = 1;                       // 撃っている間に自機に当たったときのダメージ
};

/// <summary>
/// 中ボスのレーザーと予告の、当たりと描画。中ボスが毎フレーム出したレーザーだけを、そのフレームに描く。
/// 凍った・消えた中ボスはレーザーを出さないので、予告も発射もその場で消える。
/// EnemyManagerが所有し、EnemyContextのポインタで中ボスへ渡す。
/// 予告はレーザーと同じ太さ・長さの帯を薄く点滅させ、発射は濃い帯に細い芯を重ねる。どちらも加算の板。
/// </summary>
class BossLaserPool {
public:
    /// <summary>
    /// レーザーの帯のインスタンス領域を作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">帯に使うXZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">帯に貼る白いテクスチャ（四角い帯にするため丸い絵は使わない）</param>
    BossLaserPool(GameEngine::Model* plateModel, uint32_t whiteTextureHandle);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// フレームの始めに、前のフレームのレーザーを消し、当たりに使う自機の位置を受け取る。中ボスの更新より前に呼ぶ。
    /// </summary>
    /// <param name="playerPosition">自機の位置（XZを使う）</param>
    /// <param name="playerRadius">自機の半径</param>
    void BeginFrame(const Vector3& playerPosition, float playerRadius);

    /// <summary>
    /// このフレームのレーザーを1本出す。撃っていて、当ててよく、自機と重なっていれば、ダメージを記録する。
    /// 上限の本数を超えた分は描かず、当たりも調べない。
    /// </summary>
    /// <param name="beam">レーザーの形と状態</param>
    /// <param name="canHit">当ててよいか（1回の発射で1回だけ当てるため、当たった後はfalseを渡す）</param>
    /// <returns>このフレームに自機に当たったらtrue</returns>
    bool Submit(const BossLaserBeam& beam, bool canHit);

    /// <summary>
    /// このフレームにレーザーで自機が受けるダメージを取得する（当たらなければ0。複数当たっても最大の値）。
    /// </summary>
    int32_t GetDamage() const { return damage_; }

    /// <summary>
    /// このフレームに出たレーザーと予告を描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 自機の円とレーザーの線分（太さの半分を広げた帯）が重なるかを調べる。
    /// </summary>
    bool IsTouchingPlayer(const BossLaserBeam& beam) const;

    /// <summary>
    /// レーザーの向きに長い帯の行列を作る。
    /// </summary>
    /// <param name="beam">レーザー</param>
    /// <param name="width">帯の太さ</param>
    /// <param name="height">帯を置く高さ</param>
    static Matrix4x4 MakeBandMatrix(const BossLaserBeam& beam, float width, float height);

    /// <summary>
    /// 予告の点滅の色を求める。予告の色のアルファを、点滅の下限から1倍の間で揺らす。
    /// </summary>
    /// <param name="elapsed">予告を始めてからの時間（秒）</param>
    Vector4 CalculateWarnColor(float elapsed) const;

private:
    // 調整値（見た目）
    Vector4 warnColor_ = { 1.0f, 0.3f, 0.08f, 0.35f };   // 予告の帯の色（敵と同じ朱色の系統。アルファは点滅の上限）
    float warnBlinkRate_ = 6.0f;                          // 予告の点滅の速さ（回/秒）
    float warnBlinkMin_ = 0.3f;                           // 予告の点滅のいちばん薄いときのアルファの倍率
    Vector4 laserColor_ = { 1.0f, 0.3f, 0.08f, 1.0f };   // 発射の帯の色
    Vector4 coreColor_ = { 1.0f, 0.55f, 0.3f, 1.0f };    // 発射の芯の色
    float coreWidthRatio_ = 0.4f;                         // 発射の芯の太さ（レーザーの太さに対する倍率）
    float height_ = 0.3f;                                 // 帯を置く高さ

    // 定数
    static constexpr uint32_t kMaxBeams = 16;             // 1フレームに出せるレーザーの上限（中ボスは同時に少数）
    static constexpr uint32_t kLayerCount = 2;            // 1本を描く板の数（帯と芯）
    static constexpr float kCoreLift = 0.01f;             // 芯を帯より浮かせる高さ（重なりのちらつき防止）
    inline static const char* kDebugName = "BossLaser";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 加算の板を描くパス（敵の弾と同じ）

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;

    // 状態（フレームごとに作り直す）
    std::vector<BossLaserBeam> beams_;                   // このフレームに出たレーザー
    Vector3 playerPosition_ = { 0.0f, 0.0f, 0.0f };      // 当たりに使う自機の位置
    float playerRadius_ = 0.0f;                          // 当たりに使う自機の半径
    int32_t damage_ = 0;                                 // このフレームに自機が受けるダメージ

    // 描画
    GameEngine::WorldTransforms transforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
