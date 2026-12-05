#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Model.h"
#include "Material.h"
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
    float width = 0.8f;                       // 太さ（ワールド単位。敵一覧の値。予告の帯の幅であり、当たりの幅でもある。発射中の見た目だけ時間の倍率を掛ける）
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
/// 予告は床の帯。レーザーと同じ太さの薄い帯の上に、根元から先端へ時間とともに伸びて満ちていく帯を重ね、さらに帯の左右の縁に全長の細い線を2本重ねる（予告の時間で満ちたら撃つ。線は満ちる前から範囲を見せる）。帯と線は加算の板。発射の間も、予告と同じ幅の薄い帯を床に残す（予告の帯＝当たる範囲＝発射中の床の帯）。
/// 発射は円柱を重ねた立体。白く細い芯の円柱に、朱色の半透明の外側の円柱を重ね（どちらも加算）、外側の表面には根元から先端へ流れる模様を付ける。
/// 高さは自機の弾と同じ（beamHeight）。見た目は予告の幅から細くなりながら消える（予告の幅を超えない）。当たりの幅は予告の幅（laserWidth）のまま固定で、細くならない。
/// エフェクト: 予告の間は中ボスに炎が集まるチャージ、発射の間はビームに沿った火の粉と、根元と先端（フィールドの端）の炎（ビームの高さに出す）。
/// </summary>
class BossLaserPool {
public:
    /// <summary>
    /// レーザーの帯と円柱のインスタンス領域とエフェクトを作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">予告の帯に使うXZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="beamModel">発射の芯と外側に使う円柱のモデル（bossBeamCylinder.gltf。長さ1で+Z、根元が原点、半径1）。管理クラスが所有する。</param>
    /// <param name="whiteTextureHandle">予告の帯と芯に貼る白いテクスチャ（四角い帯にするため丸い絵は使わない）</param>
    /// <param name="flowTextureHandle">外側の円柱に貼って流す模様のテクスチャ（bossBeamFlow.png）</param>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。</param>
    BossLaserPool(GameEngine::Model* plateModel, GameEngine::Model* beamModel, uint32_t whiteTextureHandle, uint32_t flowTextureHandle, GameEngine::EffectsManager* effectsManager);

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
    /// 外側の円柱の模様もここで流す。中ボスの更新（Submit）の後に呼ぶ。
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
    /// 発射の見た目の太さの倍率を求める。始めはfireWidthStart（1以下に制限する）、終わりにfireWidthEndになり、終わりに近いほど速く細くなる。当たりには使わない。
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
    /// 根元から向きへ伸びる円柱の行列を作る（円柱のモデルは長さ1で+Z、根元が原点、半径1）。
    /// </summary>
    /// <param name="beam">レーザー（根元と向きと長さを使う）</param>
    /// <param name="radius">円柱の半径</param>
    /// <param name="height">円柱の軸を置く高さ</param>
    static Matrix4x4 MakeCylinderMatrix(const BossLaserBeam& beam, float radius, float height);

    /// <summary>
    /// このフレームに撃っているレーザーの芯と外側の円柱を並べる。予告の帯は並べない。
    /// </summary>
    /// <returns>並べた円柱の組の数（芯と外側で同じ数）</returns>
    uint32_t BuildBeamInstances();

    /// <summary>
    /// このフレームの床の帯を並べる。予告中は薄い帯と満ちる帯と左右の縁の線2本、発射中は予告と同じ幅の薄い帯を1枚並べる。
    /// </summary>
    /// <returns>並べた帯の数</returns>
    uint32_t BuildFloorInstances();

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
    Vector4 warnBackColor_ = { 1.0f, 0.3f, 0.08f, 0.25f }; // 満ちる前の全長の薄い帯の色
    Vector4 warnEdgeColor_ = { 1.0f, 0.3f, 0.08f, 0.6f };  // 予告の帯の左右の縁に引く線の色
    float warnEdgeWidth_ = 0.08f;                          // 縁の線の幅（ワールド単位。帯の内側に収める。帯の幅の半分を超えたら半分に抑える）

    // 調整値（発射）
    Vector4 fireFloorColor_ = { 1.0f, 0.3f, 0.08f, 0.25f }; // 発射中に床へ残す帯の色（予告と同じ朱色の系統。アルファが濃さ）
    Vector4 laserColor_ = { 1.0f, 0.3f, 0.08f, 0.6f };   // 発射の外側の円柱の色（敵と同じ朱色。加算で半透明に重ねる。模様のアルファが掛かる）
    Vector4 coreColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };     // 発射の芯の円柱の色（白）
    float coreWidthRatio_ = 0.35f;                        // 発射の芯の太さ（外側の円柱の太さに対する倍率）
    float fireWidthStart_ = 1.0f;                         // 発射の始めの見た目の太さ（敵一覧の太さに対する倍率。外側の円柱の直径。1を超えても1に制限する。当たりは変わらない）
    float fireWidthEnd_ = 0.2f;                           // 発射の終わりの見た目の太さ（同上）
    float height_ = 0.3f;                                 // 予告の帯を置く高さ（床の少し上）
    float beamHeight_ = 0.5f;                             // 発射の円柱の軸の高さ（自機の弾と同じ高さ。火の粉と根元・先端の炎もこの高さに出す）
    float flowSpeed_ = 1.5f;                              // 外側の模様が根元から先端へ流れる速さ（1秒に模様を何枚分ずらすか。負なら逆向き）
    float flowRepeat_ = 6.0f;                             // 外側の模様をビームの長さ方向に何回繰り返すか（全長で同じ回数。長いビームほど模様が伸びる）

    // 調整値（エフェクト）
    float chargeHeight_ = 0.8f;                           // チャージを出す高さ（中ボスの体の中ほど）

    // 定数
    static constexpr uint32_t kMaxBeams = 16;             // 1フレームに出せるレーザーの上限（中ボスは同時に少数）
    static constexpr uint32_t kLayerCount = 4;            // 予告の1本を描く板の数（薄い帯と満ちる帯と左右の縁の線2本。発射中は1枚）
    static constexpr float kMaxFireWidthScale = 1.0f;     // 発射の見た目の太さの倍率の上限（予告の幅を超えない）
    static constexpr float kLayerLift = 0.01f;            // 重ねる板を1段ごとに浮かせる高さ（重なりのちらつき防止）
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
    GameEngine::Model* beamModel_ = nullptr;

    // 状態（フレームごとに作り直す）
    std::vector<BossLaserBeam> beams_;                   // このフレームに出たレーザー
    Vector3 playerPosition_ = { 0.0f, 0.0f, 0.0f };      // 当たりに使う自機の位置
    float playerRadius_ = 0.0f;                          // 当たりに使う自機の半径
    int32_t damage_ = 0;                                 // このフレームに自機が受けるダメージ

    // 状態（エフェクトの付け先。フレームをまたいで持つ）
    std::vector<BeamEffectSlot> beamSlots_;              // 撃っているレーザーごと（kMaxBeams個）
    std::vector<ChargeEffectSlot> chargeSlots_;          // 予告中の中ボスごと（kChargeSlotCount個）

    // 状態（模様の流れ）
    float flowOffset_ = 0.0f;                            // 外側の模様をずらした量（模様1枚分を1として0〜1で回す）

    // 描画
    GameEngine::WorldTransforms transforms_;             // 床の帯（予告は1本に4枚、発射中は1枚）
    GameEngine::WorldTransforms coreTransforms_;         // 発射の芯の円柱（1本に1つ）
    GameEngine::WorldTransforms outerTransforms_;        // 発射の外側の円柱（1本に1つ）
    GameEngine::Material coreMaterial_;                  // 芯の材質（白・光を使わない。色はインスタンスごとに持つ）
    GameEngine::Material outerMaterial_;                 // 外側の材質（同上。UVの行列を毎フレーム変えて模様を流す）

    // エフェクト（シーンの開始時に作って使い回す）
    std::unique_ptr<EffectPool> chargeEffects_;
    std::unique_ptr<EffectPool> emberEffects_;
    std::unique_ptr<EffectPool> flameEffects_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
