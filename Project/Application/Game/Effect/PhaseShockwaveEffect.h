#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// フェーズの表示と同時に、自機の足元に出す衝撃波のエフェクト。水色と白の輪が床を広がり、水色と白の氷の粒が舞い上がる。
/// エフェクトの絵はエンジンのEffectのアセット「PhaseShockwave」を使い、EffectPoolで事前に作る（アセットがなければログを1回出して何も出さない）。
/// 出した位置にとどまり、自機には付いていかない。動きはゲームの時間で進める。
/// </summary>
class PhaseShockwaveEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit PhaseShockwaveEffect(GameEngine::EffectsManager* effectsManager);
    ~PhaseShockwaveEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトをゲームの時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 衝撃波を1回出す。再生していないエフェクトがなければ（アセットがないときも）出さない。
    /// </summary>
    /// <param name="footPosition">中心にする足元の位置（自機の位置）。高さは使わず、床からheightの高さに出す</param>
    void Play(const Vector3& footPosition);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    float height_ = 0.05f;                          // 輪を出す高さ（床から。自機の丸影の0.02より上）（仮）

    // 定数
    static constexpr uint32_t kPoolSize = 2;        // 事前に作るエフェクトの数（続けてフェーズが進んだときに重ねて出せる数）
    inline static const char* kEffectName = "PhaseShockwave"; // エフェクトのアセットの名前（Resources/Json/Effects）
    inline static const char* kDebugName = "PhaseShockwaveEffect";

    // 状態
    std::unique_ptr<EffectPool> pool_;              // 衝撃波のエフェクト

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
