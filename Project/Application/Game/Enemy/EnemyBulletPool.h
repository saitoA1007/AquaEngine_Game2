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
/// 敵の弾。事前に確保した弾を使い回し、移動・消滅・自機との当たり・描画を行う。
/// 弾は敵と当たらず（凍った敵を貫通する）、自機の弾でも消えず、撃った敵が倒れても残る。
/// EnemyManagerが所有し、EnemyContextのポインタで敵へ渡す。どの敵からも同じ形で撃てる。
/// </summary>
class EnemyBulletPool {
public:
    /// <summary>
    /// 弾を上限の数だけ事前に確保し、見た目のインスタンス領域を作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">弾の板に使うXZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="textureHandle">弾の丸い絵のテクスチャ</param>
    EnemyBulletPool(GameEngine::Model* plateModel, uint32_t textureHandle);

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
    /// 飛んでいる弾を全て消す（大ボスが砕けたとき。C9）。
    /// </summary>
    void Clear();

    /// <summary>
    /// 飛んでいる弾を、にじみと芯の2層の加算の板で描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    // 弾1発の状態
    struct Bullet {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // XZ平面上の位置
        Vector3 velocity = { 0.0f, 0.0f, 0.0f }; // 速度（ワールド単位/秒）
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
    /// XZ平面に寝かせた正方形の板の行列を作る。
    /// </summary>
    /// <param name="position">板の中心</param>
    /// <param name="halfSize">一辺の半分の長さ</param>
    static Matrix4x4 MakePlateMatrix(const Vector3& position, float halfSize);

private:
    // 調整値（見た目）
    Vector4 coreColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };   // 芯の色
    float coreSize_ = 0.3f;                            // 芯の直径（ワールド単位）
    Vector4 glowColor_ = { 1.0f, 0.45f, 0.1f, 0.8f };  // にじみの色
    float glowSize_ = 0.8f;                            // にじみの直径（ワールド単位）
    float height_ = 0.5f;                              // 弾を置く高さ

    // 調整値（当たり）
    float hitRadius_ = 0.15f;                          // 弾の当たりの半径

    // 定数
    static constexpr uint32_t kMaxBullets = 2048;      // 同時に飛べる弾の上限（満杯なら撃たない）
    static constexpr uint32_t kLayerCount = 2;         // 1発を描く板の数（にじみと芯）
    static constexpr float kCoreLift = 0.01f;          // 芯をにじみより浮かせる高さ（重なりのちらつき防止）
    inline static const char* kDebugName = "EnemyBullet";
    inline static const char* kAddPassName = "WBOITAccumulatePass";

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;

    // 状態
    std::vector<Bullet> bullets_;
    size_t searchStart_ = 0;                           // 空きを探し始める位置

    // 描画
    GameEngine::WorldTransforms transforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
