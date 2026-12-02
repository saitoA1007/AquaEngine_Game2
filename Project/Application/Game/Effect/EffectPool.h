#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "EffectsManager.h"
#include "EffectObject.h"
#include "Vector3.h"

/// <summary>
/// エンジンのEffectのアセット1つ分を、事前に決まった数だけ作って使い回す入れ物。
/// ゲームの途中で新しく作らない（エンジンのEffectsManager::Playは空きがないと新しく作るため使わない）。
/// アセットがまだなければ、ログを1回出して空のままにし、何も出さない（ゲームは止めない。SplitFlashEffectと同じ扱い）。
/// 持ち主が毎フレームUpdateとDrawを呼ぶ。EffectsManagerの更新・描画は呼ばない。
/// </summary>
class EffectPool {
public:
    /// <summary>
    /// エフェクトを事前に作る。アセットがなければ空のまま作り、ログを1回出す。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、この入れ物より長く生存する。nullなら例外を投げる。</param>
    /// <param name="effectName">エフェクトのアセットの名前（Resources/Json/Effects/の名前）</param>
    /// <param name="count">事前に作る数（同時に出せる上限）</param>
    EffectPool(GameEngine::EffectsManager* effectsManager, const std::string& effectName, uint32_t count);

    /// <summary>
    /// 再生していないエフェクトを1つ、最初から再生する。空きがなければ（アセットがないときも）出さない。
    /// </summary>
    /// <param name="position">再生する位置</param>
    /// <returns>再生したエフェクト。出せなければnullptr。この入れ物が所有し、再生が終わると使い回される</returns>
    GameEngine::EffectObject* Play(const Vector3& position);

    /// <summary>
    /// 再生中のエフェクトを進める。
    /// </summary>
    /// <param name="deltaTime">経過時間（秒。ゲームの時間を渡す）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw();

private:
    // 状態
    std::vector<std::unique_ptr<GameEngine::EffectObject>> pool_; // 事前に作ったエフェクト（アセットがなければ空）
    size_t searchStart_ = 0;                                      // 空きを探し始める位置
};
