#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "EffectObject.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// 大ボスの登場と撃破の演出のエフェクト（C9）。
/// 登場: 床に広がる炎の色の輪（BossIntroRing）、上へ昇る炎の粒の柱（BossIntroPillar。ループし、止めるまで出し続ける）、燃え上がりの炎の衝撃波（BossIntroBurst）。
/// 撃破: 砕けたときの白と水色の衝撃波（BossShatterWave）、散った炎の残り火が水色の粒に変わって消える「炎が吹き消える」粒（BossFlameBlowout）。
/// 絵はエンジンのEffectのアセットを使い、EffectPoolで事前に作る（アセットがなければログを1回出して何も出さない）。
/// 登場の間は世界が止まっているため、時間は止まらない時間で進める。GameObjectManagerが所有する。
/// </summary>
class BossFinaleEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit BossFinaleEffect(GameEngine::EffectsManager* effectsManager);
    ~BossFinaleEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトを止まらない時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 大ボスが昇り始めるときに、足元の床の炎の色の輪と、上へ昇る炎の粒の柱を出す。柱はStopIntroPillarまで出し続ける。
    /// </summary>
    /// <param name="footPosition">大ボスの足元の位置（高さは使わない）</param>
    void PlayIntroRise(const Vector3& footPosition);

    /// <summary>
    /// 炎の粒の柱の発生を止める（出ている粒は寿命まで残る）。出していなければ何もしない。
    /// </summary>
    void StopIntroPillar();

    /// <summary>
    /// 燃え上がりの炎の衝撃波を出す。
    /// </summary>
    /// <param name="footPosition">大ボスの足元の位置（高さは使わない）</param>
    void PlayIntroBurst(const Vector3& footPosition);

    /// <summary>
    /// 大ボスが砕けたときの、白と水色の衝撃波と、炎が吹き消える粒を出す。
    /// </summary>
    /// <param name="footPosition">大ボスの足元の位置（高さは使わない）</param>
    /// <param name="centerHeight">大ボスの体の中心の高さ（炎が吹き消える粒はここから散る）</param>
    void PlayShatter(const Vector3& footPosition, float centerHeight);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    float floorHeight_ = 0.06f;  // 床に寝かせる輪を出す高さ（床から。フェーズの衝撃波の0.05より上）（仮）

    // 定数
    static constexpr uint32_t kPoolSize = 1; // 1回のゲームで1度ずつしか出さないので、それぞれ1つだけ作る
    inline static const char* kIntroRingName = "BossIntroRing";       // 床に広がる炎の色の輪（Resources/Json/Effects）
    inline static const char* kIntroPillarName = "BossIntroPillar";   // 上へ昇る炎の粒の柱（ループ）
    inline static const char* kIntroBurstName = "BossIntroBurst";     // 燃え上がりの炎の衝撃波
    inline static const char* kShatterWaveName = "BossShatterWave";   // 砕けたときの白と水色の衝撃波
    inline static const char* kFlameBlowoutName = "BossFlameBlowout"; // 炎が吹き消える粒
    inline static const char* kDebugName = "BossFinaleEffect";

    // 状態
    std::unique_ptr<EffectPool> introRingPool_;
    std::unique_ptr<EffectPool> introPillarPool_;
    std::unique_ptr<EffectPool> introBurstPool_;
    std::unique_ptr<EffectPool> shatterWavePool_;
    std::unique_ptr<EffectPool> flameBlowoutPool_;
    GameEngine::EffectObject* introPillar_ = nullptr; // 出している炎の粒の柱（introPillarPool_が所有する。止めたらnullptr）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
