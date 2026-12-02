#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "EffectsManager.h"
#include "EffectObject.h"
#include "Matrix4x4.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// 中ボスのレーザー1本の、そのフレームの形と状態。中ボスが毎フレーム作ってBossLaserPoolへ出す。
/// </summary>
struct BossLaserBeam {
    Vector3 origin = { 0.0f, 0.0f, 0.0f };    // 根元（中ボスの中心。XZを使う）
    Vector3 direction = { 0.0f, 0.0f, 1.0f }; // 向き（XZ、長さ1）
    float width = 0.8f;                       // 太さ（ワールド単位。敵一覧の値。発射中はここに時間の倍率を掛ける）
    float length = 20.0f;                     // 長さ（ワールド単位。根元からフィールドの端まで）
    bool isFiring = false;                    // 撃っているか（falseなら予告）
    float elapsed = 0.0f;                     // 予告か発射を始めてからの時間（秒）
    float duration = 1.0f;                    // 予告か発射の時間（秒。予告の満ち具合と発射の太さの変化に使う）
    uint32_t ownerSerial = 0;                 // 出した中ボスの出現ごとの連番（エフェクトを同じレーザーへ付け続けるのに使う）
    int32_t index = 0;                        // 同じ中ボスが同時に出すレーザーの番号（扇の何本目か）
};

/// <summary>
/// 中ボスのレーザーと予告の、当たりと描画とエフェクト。中ボスが毎フレーム出したレーザーだけを、そのフレームに描く。
/// 凍った・消えた中ボスはレーザーを出さないので、予告も発射もその場で消え、付けていたエフェクトは発生を止める。
/// EnemyManagerが所有し、EnemyContextのポインタで中ボスへ渡す。
/// 予告は、レーザーと同じ太さの薄い帯の上に、根元から先端へ時間とともに伸びて満ちていく帯を重ねる（予告の時間で満ちたら撃つ）。
/// 発射は太く出て、細くなりながら消える（当たりの太さも見た目と同じ）。帯は加算の板。
/// エフェクト: 予告の間は中ボスに炎が集まるチャージ、発射の間は帯に沿った火の粉と、根元と先端（フィールドの端）の炎。
/// </summary>
class BossLaserPool {
public:
    /// <summary>
    /// レーザーの帯のインスタンス領域とエフェクトを作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">帯に使うXZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">帯に貼る白いテクスチャ（四角い帯にするため丸い絵は使わない）</param>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。</param>
    BossLaserPool(GameEngine::Model* plateModel, uint32_t whiteTextureHandle, GameEngine::EffectsManager* effectsManager);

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
    /// このフレームのレーザーを1本出す。撃っていて、当ててよく、自機と重なっていれば、ダメージ（1）を記録する。
    /// 上限の本数を超えた分は描かず、当たりも調べない。
    /// </summary>
    /// <param name="beam">レーザーの形と状態</param>
    /// <param name="canHit">当ててよいか（1回の発射で1回だけ当てるため、当たった後はfalseを渡す）</param>
    /// <returns>このフレームに自機に当たったらtrue</returns>
    bool Submit(const BossLaserBeam& beam, bool canHit);

    /// <summary>
    /// このフレームに出たレーザーにエフェクトを付け直し、出なくなったレーザーのエフェクトの発生を止め、エフェクトを進める。
    /// 中ボスの更新（Submit）の後に呼ぶ。
    /// </summary>
    /// <param name="deltaTime">経過時間（秒。ゲームの時間を渡す）</param>
    void UpdateEffects(float deltaTime);

    /// <summary>
    /// このフレームにレーザーで自機が受けるダメージを取得する（当たらなければ0。当たれば1）。
    /// </summary>
    int32_t GetDamage() const { return damage_; }

    /// <summary>
    /// このフレームに出たレーザーと予告と、エフェクトを描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    void Draw(GameEngine::RenderQueue* renderQueue);

private:
    // 撃っているレーザー1本に付けるエフェクト
    struct BeamEffectSlot {
        uint32_t ownerSerial = 0;                     // 付けているレーザーの中ボスの連番
        int32_t index = 0;                            // 付けているレーザーの番号
        bool isUsed = false;                          // 使っているか
        bool isSeen = false;                          // このフレームにそのレーザーが出たか
        float emberPoint = 0.0f;                      // 火の粉を出す点の、根元からの割合（0〜1。毎フレーム動かして帯に沿って散らす）
        GameEngine::EffectObject* embers = nullptr;   // 帯に沿った火の粉（emberEffects_が所有する）
        GameEngine::EffectObject* rootFlame = nullptr; // 根元の炎（flameEffects_が所有する）
        GameEngine::EffectObject* tipFlame = nullptr;  // 先端の炎（flameEffects_が所有する）
    };

    // 予告中の中ボス1体に付けるチャージ
    struct ChargeEffectSlot {
        uint32_t ownerSerial = 0;                     // 付けている中ボスの連番
        bool isUsed = false;                          // 使っているか
        bool isSeen = false;                          // このフレームにその中ボスが予告を出したか
        GameEngine::EffectObject* charge = nullptr;   // 炎が集まるチャージ（chargeEffects_が所有する）
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 発射の太さの倍率を求める。始めはfireWidthStart、終わりにfireWidthEndになり、終わりに近いほど速く細くなる。
    /// </summary>
    /// <param name="beam">撃っているレーザー</param>
    float CalculateFireWidthScale(const BossLaserBeam& beam) const;

    /// <summary>
    /// 予告の帯の満ち具合（0〜1）を求める。
    /// </summary>
    /// <param name="beam">予告中のレーザー</param>
    static float CalculateWarnFill(const BossLaserBeam& beam);

    /// <summary>
    /// 自機の円とレーザーの線分（太さの半分を広げた帯）が重なるかを調べる。
    /// </summary>
    /// <param name="beam">レーザー</param>
    /// <param name="width">当たりの太さ</param>
    bool IsTouchingPlayer(const BossLaserBeam& beam, float width) const;

    /// <summary>
    /// 根元から向きへ長い帯の行列を作る。
    /// </summary>
    /// <param name="beam">レーザー（根元と向きを使う）</param>
    /// <param name="length">帯の長さ</param>
    /// <param name="width">帯の太さ</param>
    /// <param name="height">帯を置く高さ</param>
    static Matrix4x4 MakeBandMatrix(const BossLaserBeam& beam, float length, float width, float height);

    /// <summary>
    /// 予告中のレーザーに、中ボスのチャージを付ける（同じ中ボスの2本目以降は付けない）。
    /// </summary>
    void SyncChargeEffect(const BossLaserBeam& beam);

    /// <summary>
    /// 撃っているレーザーに、火の粉と根元・先端の炎を付けて、位置を合わせる。
    /// </summary>
    void SyncBeamEffect(const BossLaserBeam& beam);

    /// <summary>
    /// このフレームに出なかったレーザーと中ボスのエフェクトの発生を止め、枠を空ける（出ている粒は寿命まで残る）。
    /// </summary>
    void ReleaseUnseenEffects();

    /// <summary>
    /// エフェクトの発生を止める。nullptrなら何もしない。
    /// </summary>
    static void StopEffect(GameEngine::EffectObject*& effect);

private:
    // 調整値（予告）
    Vector4 warnColor_ = { 1.0f, 0.3f, 0.08f, 0.45f };     // 満ちていく帯の色（敵と同じ朱色の系統）
    Vector4 warnBackColor_ = { 1.0f, 0.3f, 0.08f, 0.12f }; // 満ちる前の全長の薄い帯の色

    // 調整値（発射）
    Vector4 laserColor_ = { 1.0f, 0.3f, 0.08f, 1.0f };   // 発射の帯の色
    Vector4 coreColor_ = { 1.0f, 0.55f, 0.3f, 1.0f };    // 発射の芯の色
    float coreWidthRatio_ = 0.4f;                         // 発射の芯の太さ（帯の太さに対する倍率）
    float fireWidthStart_ = 1.4f;                         // 発射の始めの太さ（敵一覧の太さに対する倍率。当たりも同じ）
    float fireWidthEnd_ = 0.2f;                           // 発射の終わりの太さ（同上）
    float height_ = 0.3f;                                 // 帯を置く高さ（火の粉と根元・先端の炎もこの高さに出す）

    // 調整値（エフェクト）
    float chargeHeight_ = 0.8f;                           // チャージを出す高さ（中ボスの体の中ほど）

    // 定数
    static constexpr uint32_t kMaxBeams = 16;             // 1フレームに出せるレーザーの上限（中ボスは同時に少数）
    static constexpr uint32_t kLayerCount = 2;            // 1本を描く板の数（予告は薄い帯と満ちる帯、発射は帯と芯）
    static constexpr float kLayerLift = 0.01f;            // 2枚目を1枚目より浮かせる高さ（重なりのちらつき防止）
    static constexpr int32_t kDamage = 1;                 // 自機に当たったときのダメージ（固定）
    static constexpr uint32_t kChargeSlotCount = 4;       // チャージを同時に付けられる中ボスの数
    static constexpr uint32_t kChargeCount = 6;           // 事前に作るチャージの数（止めた後に粒が残る分の余裕を足す）
    static constexpr uint32_t kEmberCount = 24;           // 事前に作る火の粉の数（同上）
    static constexpr uint32_t kFlameCount = 48;           // 事前に作る根元・先端の炎の数（1本に2つ。同上）
    static constexpr float kEmberPointStep = 0.618034f;   // 火の粉を出す点を毎フレーム進める割合（黄金比。帯の上にむらなく散らす）
    inline static const char* kChargeEffectName = "BossLaserCharge"; // 予告の間に中ボスへ炎が集まる
    inline static const char* kEmberEffectName = "BossLaserEmbers";  // 発射の帯に沿った火の粉
    inline static const char* kFlameEffectName = "BossLaserFlame";   // 発射の根元と先端の炎
    inline static const char* kDebugName = "BossLaser";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 加算の板を描くパス（敵の弾と同じ）

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;

    // 状態（フレームごとに作り直す）
    std::vector<BossLaserBeam> beams_;                   // このフレームに出たレーザー
    Vector3 playerPosition_ = { 0.0f, 0.0f, 0.0f };      // 当たりに使う自機の位置
    float playerRadius_ = 0.0f;                          // 当たりに使う自機の半径
    int32_t damage_ = 0;                                 // このフレームに自機が受けるダメージ

    // 状態（エフェクトの付け先。フレームをまたいで持つ）
    std::vector<BeamEffectSlot> beamSlots_;              // 撃っているレーザーごと（kMaxBeams個）
    std::vector<ChargeEffectSlot> chargeSlots_;          // 予告中の中ボスごと（kChargeSlotCount個）

    // 描画
    GameEngine::WorldTransforms transforms_;

    // エフェクト（シーンの開始時に作って使い回す）
    std::unique_ptr<EffectPool> chargeEffects_;
    std::unique_ptr<EffectPool> emberEffects_;
    std::unique_ptr<EffectPool> flameEffects_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
