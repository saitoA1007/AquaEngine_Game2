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
#include "Camera.h"
#include "Application/Game/Enemy/EnemyManager.h"

/// <summary>
/// 自機の弾。事前に確保した弾を使い回し、移動・消滅・敵との当たり・分裂・描画を行う。
/// 凍っていない敵に当たると凍らせ、凍った敵に当たると割る。割った敵の中心からは、弾の向きを中心にした扇形の分裂弾が出る。
/// 分裂弾も同じ規則で凍らせ、割り、分裂する。分裂弾の数は分裂の段ごとに増え（調整値で2倍の2、4、8…か、+1の2、3、4…を選ぶ）、上限で止まる。扇の全体の角度にも上限がある。自機の弾1発ごとに連鎖のIDを採番し、分裂弾は受け継ぐ。
/// 凍っていない中ボスに自機の弾（段数0）が当たると、弾は小さく砕けて消え、分裂も命中の通知もしない（分裂弾でしか凍りが進まない）。
/// 画面の外（screenMarginの外側）へ出た弾は消し、当たりの判定もしない。
/// 敵の弾とは当たらない。当たりの判定はUpdateShotsで行い、IGameObject::Updateでは行わない（GameSceneからの手動呼び出しとの重複を避ける）。
/// </summary>
class PlayerShotManager : public GameEngine::IGameObject {
public:
    // 弾が飛ぶ高さ（自機の中心と同じ）。狙いの向きを求める平面にも使う
    static constexpr float kShotHeight = 0.5f;

    /// <summary>
    /// 弾を事前に確保し、見た目のインスタンス領域を作り、調整値を登録する。モデルか敵の管理がなければ例外を投げる。
    /// </summary>
    /// <param name="icicleModel">弾の見た目に使うつららのモデル（icicleShot.gltf）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">つららを1色で描くための白いテクスチャ</param>
    /// <param name="glowPlateModel">光のにじみに使うXZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="glowTextureHandle">光のにじみの丸い絵のテクスチャ（circle.png）</param>
    /// <param name="enemyManager">当たりを調べる先。GameObjectManagerが所有し、シーン終了まで有効。</param>
    /// <param name="camera">画面の外かを調べるのに読むカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="shatterEffect">弾が中ボスに弾かれたときの小さな破片を出す先。GameObjectManagerが所有し、シーン終了まで有効。</param>
    PlayerShotManager(GameEngine::Model* icicleModel, uint32_t whiteTextureHandle, GameEngine::Model* glowPlateModel, uint32_t glowTextureHandle, EnemyManager* enemyManager, const GameEngine::Camera* camera, ShatterEffectManager* shatterEffect);
    ~PlayerShotManager() override = default;

    /// <summary>
    /// 調整値の反映だけを行う。弾の更新はUpdateShotsで行う。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 飛んでいる弾を、つららのモデルと、その下に敷く加算の光の板で描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 自機の弾を1発撃つ。新しい連鎖のIDを採番する。空きがなければ撃たない。
    /// </summary>
    /// <param name="position">撃ち出す位置（XZを使う）</param>
    /// <param name="direction">進む向き（xがワールドのX、yがワールドのZ。長さは問わない。0なら撃たない）</param>
    void Fire(const Vector3& position, const Vector2& direction);

    /// <summary>
    /// 弾を進め、敵に当たった弾と、射程を超えた弾、フィールドの外へ出た弾、画面の外へ出た弾を消す。割れた敵からは分裂弾を出す。
    /// 敵の更新後の位置で判定するため、EnemyManager::UpdateEnemiesの後にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    void UpdateShots(float fieldRadius);

    /// <summary>
    /// 弾が敵に当たるたびに呼ぶ関数を設定する。凍らせた場合も割った場合も呼ぶ。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetHitCallback(const std::function<void()>& callback) { hitCallback_ = callback; }

    /// <summary>
    /// 敵が割れて分裂するたびに呼ぶ関数を設定する。割れた敵1体ごとに1回、割れた敵の中心を渡す。
    /// 弾の枠が足りずに分裂弾を出せなくても呼ぶ。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetSplitCallback(const std::function<void(const Vector3&)>& callback) { splitCallback_ = callback; }

private:
    // 弾1発の状態
    struct Shot {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // XZ平面上の位置
        Vector2 direction = { 0.0f, 1.0f };      // 進む向き（長さ1。xがワールドのX、yがワールドのZ）
        float speed = 0.0f;                      // 速さ（ワールド単位/秒）
        float remainingRange = 0.0f;             // 消えるまでに進める残りの距離
        uint32_t chainId = 0;                    // 連鎖のID（発射元の自機の弾のID）
        uint32_t generation = 0;                 // 何回目の分裂でできた弾か（自機の弾は0）
        bool isActive = false;                   // 飛んでいるか
    };

    // このフレームに割れた敵（弾を全部進めた後で、ここから分裂弾を出す）
    struct Split {
        Vector3 position = { 0.0f, 0.0f, 0.0f }; // 割れた敵の中心
        Vector2 direction = { 0.0f, 1.0f };      // 当たった弾の進む向き
        uint32_t chainId = 0;                    // 受け継ぐ連鎖のID
        uint32_t generation = 0;                 // 当たった弾の段数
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
    /// <param name="generation">何回目の分裂でできた弾か（自機の弾は0）</param>
    void Launch(const Vector3& position, const Vector2& direction, float speed, float range, uint32_t chainId, uint32_t generation);

    /// <summary>
    /// 弾を1フレーム分進める。射程を使い切るか、フィールドの外か画面の外へ出たら消す。
    /// </summary>
    void MoveShot(Shot& shot, float deltaTime, float fieldRadius) const;

    /// <summary>
    /// 弾の位置が画面の外（screenMarginの外側）かを調べる。
    /// </summary>
    /// <param name="position">調べる位置（XZを使い、高さは弾の高さにする）</param>
    /// <returns>画面の外ならtrue</returns>
    bool IsOutsideScreen(const Vector3& position) const;

    /// <summary>
    /// 弾と重なる敵がいれば、いちばん近い1体に当てて弾を消す。割れた場合は分裂の予約を残す。
    /// </summary>
    void HitEnemy(Shot& shot);

    /// <summary>
    /// 予約した分裂を行う。
    /// </summary>
    void SpawnSplits();

    /// <summary>
    /// 割れた敵1体分の分裂弾を、当たった弾の向きを中心にした扇形で、敵の中心から出す。空きが足りなければ出せる分だけ出す。
    /// </summary>
    /// <param name="split">分裂の予約</param>
    void SpawnSplit(const Split& split);

    /// <summary>
    /// 1体から出す分裂弾の数を求める。isSplitDoublingがtrueなら倍、falseなら+1で増え、maxSplitCountが上限。
    /// </summary>
    /// <param name="generation">当たった弾の段数</param>
    int32_t CalculateSplitCount(uint32_t generation) const;

    /// <summary>
    /// 倍で増える場合の数を求める。2の(段数+1)乗で、上限で打ち切る。
    /// </summary>
    /// <param name="generation">当たった弾の段数</param>
    /// <param name="maxCount">数の上限（1以上）</param>
    static int32_t CalculateDoublingCount(uint32_t generation, int32_t maxCount);

    /// <summary>
    /// +1で増える場合の数を求める。段数+2で、上限で打ち切る。
    /// </summary>
    /// <param name="generation">当たった弾の段数</param>
    /// <param name="maxCount">数の上限（1以上）</param>
    static int32_t CalculateIncrementCount(uint32_t generation, int32_t maxCount);

    /// <summary>
    /// 扇形の隣どうしの角度を求める。splitAngleDegの2倍で、扇の全体（両端の弾どうし）がmaxFanAngleDegを超えるときは上限まで縮める。
    /// その後も扇が一周以上になるときは一周を均等に分ける。
    /// </summary>
    /// <param name="count">扇に並べる弾の数（1以上）</param>
    /// <returns>角度（ラジアン）</returns>
    float CalculateSplitStep(int32_t count) const;

    /// <summary>
    /// XZの向きを回す。
    /// </summary>
    /// <param name="direction">回す前の向き（xがワールドのX、yがワールドのZ）</param>
    /// <param name="angle">回す角度（ラジアン）</param>
    static Vector2 Rotate(const Vector2& direction, float angle);

    /// <summary>
    /// 飛んでいる弾のつららの行列と色を詰める。
    /// </summary>
    /// <returns>詰めた弾の数</returns>
    uint32_t BuildIcicleInstances();

    /// <summary>
    /// 飛んでいる弾の光の板の行列と色を詰める。板は進む向きに長く伸ばし、つららの下へ置く。
    /// </summary>
    /// <returns>詰めた板の数</returns>
    uint32_t BuildGlowInstances();

private:
    // 調整値（自機の弾と分裂弾の飛び方）
    float shotSpeed_ = 12.0f;       // 自機の弾の速さ（ワールド単位/秒）
    float shotRange_ = 16.0f;       // 自機の弾の射程
    float splitSpeed_ = 12.0f;      // 分裂弾の速さ（ワールド単位/秒）
    float splitRange_ = 8.0f;       // 分裂弾の射程
    float splitAngleDeg_ = 10.0f;   // 分裂の扇の片側の角度（度。2発のV字の片側で、隣との角度はこの2倍）
    int32_t maxSplitCount_ = 16;    // 1体割るごとに出す分裂弾の数の上限
    bool isSplitDoubling_ = true;   // 分裂弾の数の増え方（trueは倍、falseは+1）
    float maxFanAngleDeg_ = 90.0f;  // 扇の全体の角度の上限（度。0以下は上限なし）

    // 調整値（当たり）
    float hitRadius_ = 0.15f;       // 弾の当たりの半径
    float deflectShardScale_ = 0.3f; // 自機の弾が中ボスに弾かれたときの破片の大きさ（破片の殻の半径）

    // 調整値（画面）
    float screenMargin_ = 0.0f;     // 画面の縁から、弾を消す位置までの距離（px。正で画面の外側へ広げる）

    // 調整値（つらら）
    float scale_ = 1.0f;                            // つららのモデルに掛ける倍率（1で長さ0.5）
    Vector4 color_ = { 0.85f, 0.95f, 1.0f, 1.0f };  // つららの色（白に近い水色）

    // 調整値（光のにじみ）
    Vector2 glowSize_ = { 0.35f, 0.9f };            // 板の幅・長さ（ワールド単位。長さを進む向きに合わせる）
    Vector4 glowColor_ = { 0.3f, 0.7f, 1.0f, 0.6f };// 板の色（濃い水色を薄く加算する）

    // 定数
    static constexpr uint32_t kMaxShots = 512;      // 事前に確保する弾の数（満杯なら撃たない・分裂しない）
    static constexpr float kIcicleHalfHeight = 0.065f; // 倍率1のつららの高さの半分（モデルのyの範囲は-0.065〜+0.065）
    static constexpr float kGlowGap = 0.01f;        // 板をつららの下面からさらに下げる高さ（重なりのちらつき防止）
    static constexpr float kScreenWidth = 1280.0f;  // 画面の幅（px。ComboPopupViewと同じ）
    static constexpr float kScreenHeight = 720.0f;  // 画面の高さ（px）
    inline static const char* kDebugName = "PlayerShot";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 加算の板を描くパス（敵の弾と同じ）

    // 状態
    std::vector<Shot> shots_;
    size_t searchStart_ = 0;                        // 空きを探し始める位置
    uint32_t shotCounter_ = 0;                      // 撃った自機の弾の数（連鎖のIDの採番に使う）
    std::vector<Split> splits_;                     // このフレームの分裂の予約（使い回す）
    std::vector<EnemyTarget> targets_;              // 当たりの検索結果（使い回す）

    // 参照（所有しない）
    GameEngine::Model* model_ = nullptr;            // つららのモデル
    GameEngine::Model* glowPlateModel_ = nullptr;   // 光のにじみの板のモデル
    EnemyManager* enemyManager_ = nullptr;
    ShatterEffectManager* shatterEffect_ = nullptr; // 弾かれたときの小さな破片
    const GameEngine::Camera* camera_ = nullptr;    // 画面の外かを調べるカメラ
    std::function<void()> hitCallback_;             // 命中の通知先（GameSceneが設定する）
    std::function<void(const Vector3&)> splitCallback_; // 分裂の通知先（GameSceneが設定する）

    // 描画
    GameEngine::Material material_;                 // 全弾共通の白い材質（色はインスタンスごとに持つ）
    GameEngine::WorldTransforms transforms_;        // つららのインスタンス
    GameEngine::WorldTransforms glowTransforms_;    // 光の板のインスタンス

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
