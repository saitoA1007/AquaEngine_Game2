#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>
#include "IGameObject.h"
#include "Model.h"
#include "Material.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/Enemy/EnemyManager.h"

/// <summary>
/// 自機の弾。事前に確保した弾を使い回し、移動・消滅・敵との当たり・分裂・描画を行う。
/// 凍っていない敵に当たると凍らせ、凍った敵に当たると割る。割った敵の中心からは、弾の向きを左右に回した2発の分裂弾が出る。
/// 分裂弾も同じ規則で凍らせ、割り、分裂する。自機の弾1発ごとに連鎖のIDを採番し、分裂弾は受け継ぐ。
/// 敵の弾とは当たらない。当たりの判定はUpdateShotsで行い、IGameObject::Updateでは行わない（GameSceneからの手動呼び出しとの重複を避ける）。
/// </summary>
class PlayerShotManager : public GameEngine::IGameObject {
public:
    // 弾が飛ぶ高さ（自機の中心と同じ）。狙いの向きを求める平面にも使う
    static constexpr float kShotHeight = 0.5f;

    /// <summary>
    /// 弾を事前に確保し、見た目のインスタンス領域を作り、調整値を登録する。モデルか敵の管理がなければ例外を投げる。
    /// </summary>
    /// <param name="sphereModel">弾の仮の見た目に使う球のモデル（sphere.obj）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">弾を1色で描くための白いテクスチャ</param>
    /// <param name="enemyManager">当たりを調べる先。GameObjectManagerが所有し、シーン終了まで有効。</param>
    PlayerShotManager(GameEngine::Model* sphereModel, uint32_t whiteTextureHandle, EnemyManager* enemyManager);
    ~PlayerShotManager() override = default;

    /// <summary>
    /// 調整値の反映だけを行う。弾の更新はUpdateShotsで行う。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 飛んでいる弾を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 自機の弾を1発撃つ。新しい連鎖のIDを採番する。空きがなければ撃たない。
    /// </summary>
    /// <param name="position">撃ち出す位置（XZを使う）</param>
    /// <param name="direction">進む向き（xがワールドのX、yがワールドのZ。長さは問わない。0なら撃たない）</param>
    void Fire(const Vector3& position, const Vector2& direction);

    /// <summary>
    /// 弾を進め、敵に当たった弾と、射程を超えた弾、フィールドの外へ出た弾を消す。割れた敵からは分裂弾を出す。
    /// 敵の更新後の位置で判定するため、EnemyManager::UpdateEnemiesの後にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    void UpdateShots(float fieldRadius);

    /// <summary>
    /// 弾が敵に当たるたびに呼ぶ関数を設定する。凍らせた場合も割った場合も呼ぶ。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetHitCallback(const std::function<void()>& callback) { hitCallback_ = callback; }

private:
    // 弾1発の状態
    struct Shot {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // XZ平面上の位置
        Vector2 direction = { 0.0f, 1.0f };      // 進む向き（長さ1。xがワールドのX、yがワールドのZ）
        float speed = 0.0f;                      // 速さ（ワールド単位/秒）
        float remainingRange = 0.0f;             // 消えるまでに進める残りの距離
        uint32_t chainId = 0;                    // 連鎖のID（発射元の自機の弾のID）
        bool isActive = false;                   // 飛んでいるか
    };

    // このフレームに割れた敵（弾を全部進めた後で、ここから分裂弾を出す）
    struct Split {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // 割れた敵の中心
        Vector2 direction = { 0.0f, 1.0f };      // 当たった弾の進む向き
        uint32_t chainId = 0;                    // 受け継ぐ連鎖のID
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 空いている弾を探す。なければnullptr。
    /// </summary>
    Shot* AcquireShot();

    /// <summary>
    /// 空いている弾を1発使い始める。空きがなければ何もしない。
    /// </summary>
    /// <param name="position">撃ち出す位置</param>
    /// <param name="direction">進む向き（長さ1）</param>
    /// <param name="speed">速さ</param>
    /// <param name="range">射程</param>
    /// <param name="chainId">連鎖のID</param>
    void Launch(const Vector3& position, const Vector2& direction, float speed, float range, uint32_t chainId);

    /// <summary>
    /// 弾を1フレーム分進める。射程を使い切るか、フィールドの外へ出たら消す。
    /// </summary>
    void MoveShot(Shot& shot, float deltaTime, float fieldRadius) const;

    /// <summary>
    /// 弾と重なる敵がいれば、いちばん近い1体に当てて弾を消す。割れた場合は分裂の予約を残す。
    /// </summary>
    void HitEnemy(Shot& shot);

    /// <summary>
    /// 予約した分裂を行う。当たった弾の向きを左右に回した2発を、割れた敵の中心から出す。
    /// </summary>
    void SpawnSplits();

    /// <summary>
    /// XZの向きを回す。
    /// </summary>
    /// <param name="direction">回す前の向き（xがワールドのX、yがワールドのZ）</param>
    /// <param name="angle">回す角度（ラジアン）</param>
    static Vector2 Rotate(const Vector2& direction, float angle);

private:
    // 調整値（自機の弾と分裂弾の飛び方）
    float shotSpeed_ = 12.0f;       // 自機の弾の速さ（ワールド単位/秒）
    float shotRange_ = 16.0f;       // 自機の弾の射程
    float splitSpeed_ = 12.0f;      // 分裂弾の速さ（ワールド単位/秒）
    float splitRange_ = 8.0f;       // 分裂弾の射程
    float splitAngleDeg_ = 10.0f;   // 分裂のV字の片側の角度（度）

    // 調整値（当たり）
    float hitRadius_ = 0.15f;       // 弾の当たりの半径

    // 調整値（段階1の仮の見た目。進む向きに伸ばした球）
    Vector3 size_ = { 0.1f, 0.1f, 0.4f };           // 横・高さ・長さ
    Vector4 color_ = { 0.6f, 0.9f, 1.0f, 1.0f };    // 色（水色系）

    // 定数
    static constexpr uint32_t kMaxShots = 512;      // 事前に確保する弾の数（満杯なら撃たない・分裂しない）
    static constexpr uint32_t kSplitCount = 2;      // 1体割るごとに出す分裂弾の数
    inline static const char* kDebugName = "PlayerShot";

    // 状態
    std::vector<Shot> shots_;
    size_t searchStart_ = 0;                        // 空きを探し始める位置
    uint32_t shotCounter_ = 0;                      // 撃った自機の弾の数（連鎖のIDの採番に使う）
    std::vector<Split> splits_;                     // このフレームの分裂の予約（使い回す）
    std::vector<EnemyTarget> targets_;              // 当たりの検索結果（使い回す）

    // 参照（所有しない）
    GameEngine::Model* model_ = nullptr;
    EnemyManager* enemyManager_ = nullptr;
    std::function<void()> hitCallback_;             // 命中の通知先（GameSceneが設定する）

    // 描画
    GameEngine::Material material_;                 // 全弾共通の白い材質（色はインスタンスごとに持つ）
    GameEngine::WorldTransforms transforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
