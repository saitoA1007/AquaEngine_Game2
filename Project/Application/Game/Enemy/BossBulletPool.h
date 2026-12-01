#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "Material.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 中ボスの弾（炎の弾）。事前に確保した弾を使い回し、移動・消滅・自機との当たり・描画を行う。
/// 雑魚の弾（EnemyBulletPool）とは別に持ち、見た目は「火の玉+尾」のモデルを進む向きへ向けて、下に光の板を敷く。
/// 弾は敵と当たらず、自機の弾でも消えず、撃った中ボスが倒れても残る。
/// EnemyManagerが所有し、EnemyContextのポインタで中ボスへ渡す。
/// </summary>
class BossBulletPool {
public:
    /// <summary>
    /// 弾を上限の数だけ事前に確保し、見た目のインスタンス領域を作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="bulletModel">弾のモデル（bossBullet.gltf）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">弾のモデルに貼る白いテクスチャ</param>
    /// <param name="glowPlateModel">光の板に使うXZ平面のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="glowTextureHandle">光の板の丸い絵のテクスチャ</param>
    BossBulletPool(GameEngine::Model* bulletModel, uint32_t whiteTextureHandle, GameEngine::Model* glowPlateModel, uint32_t glowTextureHandle);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// 弾を1発撃つ。空きがなければ撃たない。
    /// </summary>
    /// <param name="position">撃ち出す位置（XZを使う）</param>
    /// <param name="direction">進む向き（XZを使う。長さは問わない。0なら撃たない）</param>
    /// <param name="speed">速さ（ワールド単位/秒）</param>
    /// <param name="range">射程（ワールド単位）。この距離を進むと消える</param>
    /// <param name="damage">自機に当たったときのダメージ</param>
    /// <returns>撃てたらtrue</returns>
    bool Fire(const Vector3& position, const Vector3& direction, float speed, float range, int32_t damage);

    /// <summary>
    /// 弾を進め、射程を超えた弾とフィールドの外へ出た弾を消す。
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    void Update(float deltaTime, float fieldRadius);

    /// <summary>
    /// 自機と重なった弾を消し、受けるダメージを返す。複数当たっても最大の値だけを返す。
    /// </summary>
    /// <param name="playerPosition">自機の位置（XZを使う）</param>
    /// <param name="playerRadius">自機の半径</param>
    /// <returns>受けるダメージ（当たらなければ0）</returns>
    int32_t HitPlayer(const Vector3& playerPosition, float playerRadius);

    /// <summary>
    /// 飛んでいる弾のモデルと光の板を描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    // 弾1発の状態
    struct Bullet {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // XZ平面上の位置
        Vector3 velocity = { 0.0f, 0.0f, 0.0f }; // 速度（ワールド単位/秒）
        float yaw = 0.0f;                        // 進む向き（Y軸まわり。モデルの前+Zが向く角度）
        float remainingRange = 0.0f;             // 消えるまでに進める残りの距離
        int32_t damage = 0;                      // 自機に当たったときのダメージ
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
    float height_ = 0.5f;                              // 弾を置く高さ
    float glowHeight_ = 0.1f;                          // 光の板を置く高さ（弾の下に敷く）

    // 調整値（当たり）
    float hitRadius_ = 0.25f;                          // 弾の当たりの半径

    // 定数
    static constexpr uint32_t kMaxBullets = 512;       // 同時に飛べる弾の上限（満杯なら撃たない）
    inline static const char* kDebugName = "BossBullet";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 光の板を加算で描くパス（敵の弾と同じ）

    // 参照（所有しない）
    GameEngine::Model* bulletModel_ = nullptr;
    GameEngine::Model* glowPlateModel_ = nullptr;

    // 状態
    std::vector<Bullet> bullets_;
    size_t searchStart_ = 0;                           // 空きを探し始める位置

    // 描画
    GameEngine::Material material_;                    // 全弾共通の白い材質（色はインスタンスごとに持つ）
    GameEngine::WorldTransforms transforms_;           // 弾のモデルのインスタンス
    GameEngine::WorldTransforms glowTransforms_;       // 光の板のインスタンス

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
