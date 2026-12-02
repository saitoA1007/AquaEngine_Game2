#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "Material.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Matrix4x4.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/Enemy/Enemy.h"

/// <summary>
/// 自機の弾が中ボスに弾かれたときの、六角形の盾の光。EnemyManagerが所有する。
/// 中ボスを囲む見えない球（半径は中ボスの見た目の大きさ × radiusScale）の表面に、当たった向きを中心にして
/// 六角形の板を中心1枚と周りringCount枚並べ、加算で短く光らせて消す。板は表面に沿う向き（球の外向きの法線が板の向き）。
/// 周りの板は中心より少し遅れて、薄く光る。光っている間は中ボスに付いて動く。中ボスの本体には何もしない。
/// 当たった向きは、中ボスの中心から弾の位置へのXZの向き（弾は床と平行に飛ぶため、盾は中ボスの中心の高さに出る）。
/// </summary>
class BossBarrierView {
public:
    /// <summary>
    /// 盾の板のインスタンス領域を作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="hexModel">六角形の板のモデル（bossBarrierHex.gltf）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">板を1色で描くための白いテクスチャ</param>
    BossBarrierView(GameEngine::Model* hexModel, uint32_t whiteTextureHandle);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// 中ボスに自機の弾が弾かれた所に、盾の光を1つ出す。空きがなければ、いちばん古い光を置き換える。
    /// </summary>
    /// <param name="boss">弾いた中ボス。EnemyManagerのプールが所有し、シーン終了まで有効（使い終えたかは連番で調べる）</param>
    /// <param name="hitPosition">当たったときの弾の位置（XZを使う）</param>
    void Play(const Enemy& boss, const Vector3& hitPosition);

    /// <summary>
    /// 光の経過時間を進め、光り終えたもの、中ボスが割れた・消えたものを止める。
    /// </summary>
    /// <param name="deltaTime">経過時間（秒。ゲームの時間を渡す）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 光っている盾の板を描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    // 1回の弾かれで出す盾の光
    struct Flash {
        const Enemy* owner = nullptr;            // 付いていく中ボス（所有しない）
        uint32_t ownerSerial = 0;                // 出したときの中ボスの出現ごとの連番（再利用された個体に付かないため）
        Vector3 normal = { 0.0f, 0.0f, 1.0f };   // 当たった向き（中ボスの中心から外へ。XZ、長さ1）
        float elapsed = 0.0f;                    // 出してからの時間（秒）
        bool isActive = false;                   // 光っているか
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 光の付いている中ボスが、出したときと同じ個体のまま生きているかを調べる。
    /// </summary>
    static bool IsOwnerAlive(const Flash& flash);

    /// <summary>
    /// 1回の光が出し終わるまでの時間（周りの板の遅れを含む）を求める。
    /// </summary>
    float GetFlashDuration() const;

    /// <summary>
    /// 周りの板の数を、調整値から上限の範囲に収めて取得する。
    /// </summary>
    uint32_t GetRingCount() const;

    /// <summary>
    /// 球の表面に置く板の行列を作る。板のモデルの+Yを法線へ、+Xを基準の接線を表面へ写した向きへ合わせる。
    /// </summary>
    /// <param name="center">球の中心</param>
    /// <param name="direction">球の中心から板の中心への向き（長さ1。板の法線になる）</param>
    /// <param name="tangent">板の+Xを合わせる基準の接線（中心の板の接線。周りの板では表面へ写して使う）</param>
    /// <param name="sphereRadius">球の半径</param>
    /// <param name="size">板の大きさ（外接円の半径）</param>
    static Matrix4x4 MakePlateMatrix(const Vector3& center, const Vector3& direction, const Vector3& tangent, float sphereRadius, float size);

    /// <summary>
    /// 光っている盾の板の行列と色を並べる。
    /// </summary>
    /// <returns>並べた板の数</returns>
    uint32_t BuildInstances();

private:
    // 調整値（形）
    float radiusScale_ = 1.25f;    // 盾を並べる球の半径（中ボスの見た目の大きさに対する倍率。本体の舌の先より少し外）
    float hexSize_ = 0.3f;         // 板の大きさ（外接円の半径。見た目の大きさ1のとき。大ボスは見た目の大きさに比例して大きくなる）
    float hexSpacing_ = 0.56f;     // 中心の板と周りの板の中心の間（球の表面に沿った距離。同上）
    int32_t ringCount_ = 6;        // 周りの板の数（6で蜂の巣の1周）

    // 調整値（光り方）
    Vector4 color_ = { 0.3f, 0.7f, 1.0f, 0.9f }; // 板の色（自機の弾の光と同じ水色。加算で重ね、アルファは時間とともに0へ）
    float flashTime_ = 0.25f;      // 1枚の板が光ってから消えるまでの時間（秒）
    float ringDelay_ = 0.05f;      // 周りの板が中心より遅れて光り始める時間（秒）
    float ringAlpha_ = 0.6f;       // 周りの板の明るさ（中心の板に対する倍率）
    float growStart_ = 0.85f;      // 光り始めの板の大きさ（光り終わりに1になる倍率。少し広がって見せる）

    // 定数
    static constexpr uint32_t kMaxFlashes = 16;    // 同時に出せる光の数（自機の弾の連射で重なる分）
    static constexpr uint32_t kMaxRingCount = 12;  // 周りの板の数の上限（インスタンス領域を事前に確保するため）
    inline static const char* kDebugName = "BossBarrier";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 加算の板を描くパス（敵の光の板と同じ）

    // 参照（所有しない）
    GameEngine::Model* hexModel_ = nullptr;

    // 状態
    std::vector<Flash> flashes_;   // 光（kMaxFlashes個を事前に確保して使い回す）

    // 描画
    GameEngine::Material material_;            // 全板共通の白い材質（色はインスタンスごとに持つ）
    GameEngine::WorldTransforms transforms_;   // 板のインスタンス（光の数 × (1 + 周りの板の上限)）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
