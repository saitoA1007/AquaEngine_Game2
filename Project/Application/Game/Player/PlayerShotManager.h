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
/// 凍っていない中ボスに自機の弾（段数0）が当たると、弾は消えずに跳ね返り、当たった向きと反対へ短く飛んで回りながら縮んで消える。
/// 跳ね返った弾は当たりを調べない。当たった所の六角形の盾はEnemyManagerが出す（弾の位置を渡す）。分裂も命中の通知もしない（分裂弾でしか凍りが進まない）。
/// 画面の外（screenMarginの外側）へ出た弾は消し、当たりの判定もしない（中ボスの弾と同じScreenUtilityの判定を使う）。
/// ただし分裂弾だけは、画面の縁からsplitOffscreenMarginまでは消さずに残し、凍っていない中ボス・大ボスにだけ当たる（雑魚と凍ったボスにはすり抜ける。割るのは画面の中だけ）。
/// 分裂弾（段数1以上）は自機の弾と見分けられるよう、白く光り、後ろに光の筋を引き、出た瞬間に大きく光る（調整値のサブグループSplit）。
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
    PlayerShotManager(GameEngine::Model* icicleModel, uint32_t whiteTextureHandle, GameEngine::Model* glowPlateModel, uint32_t glowTextureHandle, EnemyManager* enemyManager, const GameEngine::Camera* camera);
    ~PlayerShotManager() override = default;

    /// <summary>
    /// 調整値の反映。弾の更新はUpdateShotsで行う。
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
    /// 中ボスに弾かれた弾は、跳ね返りの時間が過ぎたら消す。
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
        bool isDeflected = false;                // 中ボスに弾かれて跳ね返っているか（当たりを調べない）
        float deflectElapsed = 0.0f;             // 跳ね返ってからの時間（秒）
        float age = 0.0f;                        // 出てからの時間（秒。ゲームの時間で進める）
        bool isOffscreen = false;                // 画面の外（screenMarginの外）に残っている分裂弾か（凍っていないボスにだけ当たる）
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
    /// 弾を1フレーム分進める。射程を使い切るか、フィールドの外へ出たら消す。画面の外へ出たら、分裂弾はsplitOffscreenMarginの内側なら画面の外の状態で残し、それ以外は消す。
    /// </summary>
    void MoveShot(Shot& shot, float deltaTime, float fieldRadius) const;

    /// <summary>
    /// 中ボスに弾かれた弾を、跳ね返りの向きへ進める。跳ね返りの時間が過ぎたら消す。
    /// </summary>
    void MoveDeflectedShot(Shot& shot, float deltaTime) const;

    /// <summary>
    /// 中ボスに弾かれた弾を跳ね返りの状態にし、当たった所に火花を出す。
    /// </summary>
    void Deflect(Shot& shot);

    /// <summary>
    /// 跳ね返りの進み具合（0〜1）を求める。跳ね返っていない弾は0。
    /// </summary>
    float CalculateDeflectProgress(const Shot& shot) const;

    /// <summary>
    /// 分裂弾（段数1以上）かを返す。分裂弾は自機の弾と見分けられるよう、白く光り、光の筋を引き、出た瞬間に大きく光る。
    /// </summary>
    static bool IsSplitShot(const Shot& shot) { return shot.generation > 0; }

    /// <summary>
    /// 出た瞬間に大きく光る倍率を求める。分裂弾は出た瞬間にbirthScale、birthTime秒で1へ直線で戻る。
    /// 自機の弾と、birthTimeが0以下のときは常に1。
    /// </summary>
    /// <returns>つららと光の板の大きさに掛ける倍率</returns>
    float CalculateBirthScale(const Shot& shot) const;

    /// <summary>
    /// 弾と重なる敵がいれば、いちばん近い1体に当てて弾を消す。割れた場合は分裂の予約を残す。
    /// 画面の外の弾は、凍っていない中ボス・大ボスだけを候補にする。
    /// </summary>
    void HitEnemy(Shot& shot);

    /// <summary>
    /// 弾と重なる当たりの候補（targets_）から、いちばん近い1体を選ぶ。
    /// </summary>
    /// <returns>候補がなければnullptr</returns>
    const EnemyTarget* SelectNearestTarget(const Shot& shot) const;

    /// <summary>
    /// 選んだ敵へ弾を当てた結果を処理する（跳ね返り、弾の消滅、分裂の予約、命中の通知）。
    /// </summary>
    void ApplyHit(Shot& shot, const EnemyTarget& target);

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
    /// 分裂弾の板は長い筋にし、進む向きの逆へずらして弾の後ろに残して見せる。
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

    // 調整値（中ボスに弾かれたときの跳ね返り）
    float deflectTime_ = 0.35f;      // 跳ね返ってから消えるまでの時間（秒）
    float deflectDistance_ = 1.2f;   // 跳ね返って飛ぶ距離（ワールド単位）
    float deflectSpinSpeed_ = 20.0f; // 跳ね返った弾が回る速さ（Y軸まわり。ラジアン/秒）

    // 調整値（画面）
    float screenMargin_ = 0.0f;     // 画面の縁から、弾を消す位置までの距離（px。正で画面の外側へ広げる）
    float splitOffscreenMargin_ = 320.0f; // 分裂弾を画面の縁から残す距離（px。screenMargin以下なら画面の外ですぐ消す）

    // 調整値（つらら）
    float scale_ = 1.0f;                            // つららのモデルに掛ける倍率（1で長さ0.5）
    Vector4 color_ = { 0.85f, 0.95f, 1.0f, 1.0f };  // つららの色（白に近い水色）

    // 調整値（光のにじみ）
    Vector2 glowSize_ = { 0.35f, 0.9f };            // 板の幅・長さ（ワールド単位。長さを進む向きに合わせる）
    Vector4 glowColor_ = { 0.3f, 0.7f, 1.0f, 0.6f };// 板の色（濃い水色を薄く加算する）

    // 調整値（分裂弾の見た目。自機の弾と見分けるため。自機の弾には使わない）
    Vector4 splitColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };     // 分裂弾のつららの色（白）
    Vector4 splitGlowColor_ = { 1.0f, 1.0f, 1.0f, 0.9f }; // 分裂弾の光の板の色（白）
    Vector2 splitGlowSize_ = { 0.35f, 2.4f };             // 分裂弾の光の板の幅・長さ（ワールド単位。長く伸ばして筋にする）
    float splitGlowBackOffset_ = 0.75f;                   // 分裂弾の光の板を進む向きの逆へずらす距離（ワールド単位）
    float birthScale_ = 2.0f;                             // 分裂弾が出た瞬間の大きさの倍率
    float birthTime_ = 0.12f;                             // 出た瞬間の倍率が1に戻るまでの時間（秒）

    // 定数
    static constexpr uint32_t kMaxShots = 512;      // 事前に確保する弾の数（満杯なら撃たない・分裂しない）
    static constexpr float kIcicleHalfHeight = 0.065f; // 倍率1のつららの高さの半分（モデルのyの範囲は-0.065〜+0.065）
    static constexpr float kGlowGap = 0.01f;        // 板をつららの下面からさらに下げる高さ（重なりのちらつき防止）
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
