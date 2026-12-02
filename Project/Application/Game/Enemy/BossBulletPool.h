#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "Material.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Camera.h"
#include "EffectsManager.h"
#include "EffectObject.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// 中ボスの弾（炎の弾）。事前に確保した弾を使い回し、移動・消滅・自機との当たり・描画を行う。
/// 雑魚の弾（EnemyBulletPool）とは別に持ち、見た目は「火の玉+尾」のモデルを進む向きへ向けて、下に光の板を敷く。
/// 弾ごとに火の粉の尾のエフェクトを付けて動かし、自機に当たったら小さく弾けるエフェクトを出す。
/// 全方位の発射の瞬間に中ボスから広がる炎の輪のエフェクトもここで出す（全方位の攻撃の出し先がこのクラスのため）。
/// 弾は画面の外（screenMarginの外側）へ出るまで飛び（射程は持たない）、ダメージは1で固定。
/// 弾は敵と当たらず、自機の弾でも消えず、撃った中ボスが倒れても残る。
/// EnemyManagerが所有し、EnemyContextのポインタで中ボスへ渡す。
/// </summary>
class BossBulletPool {
public:
    /// <summary>
    /// 弾を上限の数だけ事前に確保し、見た目のインスタンス領域とエフェクトを作り、調整値を登録する。モデルかカメラがなければ例外を投げる。
    /// </summary>
    /// <param name="bulletModel">弾のモデル（bossBullet.gltf）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">弾のモデルに貼る白いテクスチャ</param>
    /// <param name="glowPlateModel">光の板に使うXZ平面のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="glowTextureHandle">光の板の丸い絵のテクスチャ</param>
    /// <param name="camera">画面の外かを調べるのに読むカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。</param>
    BossBulletPool(GameEngine::Model* bulletModel, uint32_t whiteTextureHandle, GameEngine::Model* glowPlateModel, uint32_t glowTextureHandle,
        const GameEngine::Camera* camera, GameEngine::EffectsManager* effectsManager);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// 弾を1発撃ち、火の粉の尾を付ける。空きがなければ撃たない（尾の空きがなければ尾なしで撃つ）。
    /// </summary>
    /// <param name="position">撃ち出す位置（XZを使う）</param>
    /// <param name="direction">進む向き（XZを使う。長さは問わない。0なら撃たない）</param>
    /// <param name="speed">速さ（ワールド単位/秒）</param>
    /// <returns>撃てたらtrue</returns>
    bool Fire(const Vector3& position, const Vector3& direction, float speed);

    /// <summary>
    /// 全方位の発射の瞬間に、中ボスから広がる炎の輪を出す。
    /// </summary>
    /// <param name="position">中ボスの位置（XZを使い、高さは調整値のringHeightにする）</param>
    void PlayFireRing(const Vector3& position);

    /// <summary>
    /// 弾を進め、画面の外へ出た弾を消す。尾を弾の位置へ動かし、エフェクトをゲームの時間で進める。
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 自機と重なった弾を消して弾けるエフェクトを出し、受けるダメージを返す。
    /// </summary>
    /// <param name="playerPosition">自機の位置（XZを使う）</param>
    /// <param name="playerRadius">自機の半径</param>
    /// <returns>受けるダメージ（当たらなければ0。当たれば1）</returns>
    int32_t HitPlayer(const Vector3& playerPosition, float playerRadius);

    /// <summary>
    /// 飛んでいる弾のモデルと光の板と、エフェクトを描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    // 弾1発の状態
    struct Bullet {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // XZ平面上の位置
        Vector3 velocity = { 0.0f, 0.0f, 0.0f }; // 速度（ワールド単位/秒）
        float yaw = 0.0f;                        // 進む向き（Y軸まわり。モデルの前+Zが向く角度）
        GameEngine::EffectObject* trail = nullptr; // 火の粉の尾（trailEffects_が所有する。尾の空きがなければnullptr）
        bool isActive = false;                   // 飛んでいるか
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 空いている弾を探す。なければnullptr。
    /// </summary>
    Bullet* AcquireBullet();

    /// <summary>
    /// 弾を消し、尾の発生を止める（出ている火の粉は寿命まで残る）。
    /// </summary>
    void Deactivate(Bullet& bullet);

    /// <summary>
    /// 弾の描く高さの位置を返す。
    /// </summary>
    Vector3 GetViewPosition(const Bullet& bullet) const { return { bullet.position.x, height_, bullet.position.z }; }

    /// <summary>
    /// 飛んでいる弾のモデルの行列と色を詰める。
    /// </summary>
    /// <returns>詰めた弾の数</returns>
    uint32_t BuildBulletInstances();

    /// <summary>
    /// 飛んでいる弾の光の板の行列と色を詰める。
    /// </summary>
    /// <returns>詰めた板の数</returns>
    uint32_t BuildGlowInstances();

private:
    // 調整値（見た目）
    float modelScale_ = 0.35f;                         // 弾のモデルに掛ける倍率（モデルは半径1の球に収まる）
    Vector4 color_ = { 1.0f, 0.38f, 0.1f, 1.0f };      // 弾のモデルの色（敵と同じ朱色の系統。光を使わない）
    float glowSize_ = 1.3f;                            // 光の板の直径（ワールド単位）
    Vector4 glowColor_ = { 1.0f, 0.3f, 0.08f, 0.7f };  // 光の板の色（加算で重ねる）
    float height_ = 0.5f;                              // 弾を置く高さ（尾と弾けるエフェクトもこの高さに出す）
    float glowHeight_ = 0.1f;                          // 光の板を置く高さ（弾の下に敷く）

    // 調整値（当たり）
    float hitRadius_ = 0.25f;                          // 弾の当たりの半径

    // 調整値（画面）
    float screenMargin_ = 60.0f;                       // 画面の縁から、弾を消す位置までの距離（px。正で画面の外側へ広げる。尾が見えなくなってから消す）

    // 調整値（エフェクト）
    float ringHeight_ = 0.1f;                          // 全方位の発射の炎の輪を出す高さ（床の少し上）

    // 定数
    static constexpr uint32_t kMaxBullets = 512;       // 同時に飛べる弾の上限（満杯なら撃たない）
    static constexpr uint32_t kTrailCount = 64;        // 事前に作る尾の数（同時に尾を付けられる弾の上限。超えた弾は尾なし）
    static constexpr uint32_t kPopCount = 16;          // 事前に作る弾けるエフェクトの数
    static constexpr uint32_t kRingCount = 4;          // 事前に作る炎の輪の数
    static constexpr int32_t kDamage = 1;              // 自機に当たったときのダメージ（固定）
    inline static const char* kTrailEffectName = "BossBulletTrail"; // 炎の弾の火の粉の尾
    inline static const char* kPopEffectName = "BossBulletPop";     // 炎の弾が自機に当たって弾ける
    inline static const char* kRingEffectName = "BossRadialRing";   // 全方位の発射の炎の輪
    inline static const char* kDebugName = "BossBullet";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 光の板を加算で描くパス（敵の弾と同じ）

    // 参照（所有しない）
    GameEngine::Model* bulletModel_ = nullptr;
    GameEngine::Model* glowPlateModel_ = nullptr;
    const GameEngine::Camera* camera_ = nullptr;       // 画面の外かを調べるカメラ

    // 状態
    std::vector<Bullet> bullets_;
    size_t searchStart_ = 0;                           // 空きを探し始める位置

    // 描画
    GameEngine::Material material_;                    // 全弾共通の白い材質（色はインスタンスごとに持つ）
    GameEngine::WorldTransforms transforms_;           // 弾のモデルのインスタンス
    GameEngine::WorldTransforms glowTransforms_;       // 光の板のインスタンス

    // エフェクト（シーンの開始時に作って使い回す）
    std::unique_ptr<EffectPool> trailEffects_;
    std::unique_ptr<EffectPool> popEffects_;
    std::unique_ptr<EffectPool> ringEffects_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
