#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "EffectObject.h"
#include "DebugParameter.h"
#include "Vector3.h"

/// <summary>
/// 弾が分裂したとき（敵が割れたとき）に、割れた位置へ閃光のエフェクトを出す。
/// エフェクトの絵はエフェクトエディタで作る「SplitFlash」を使い、生成時に決まった数だけ事前に作って使い回す（連鎖の最中に新しく作らない）。
/// アセットがまだなければ、ログを1回出して何も出さない（ゲームは止めない）。
/// エンジンのEffectsManagerの更新・描画は呼ばず、自分で持つEffectObjectだけを更新・描画する。
/// </summary>
class SplitFlashEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。アセットがなければ空のまま作り、ログを1回出す。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit SplitFlashEffect(GameEngine::EffectsManager* effectsManager);
    ~SplitFlashEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトをゲームの時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 閃光を1つ出す。再生していないエフェクトがなければ出さない。
    /// </summary>
    /// <param name="position">出す位置（XZを使い、高さは調整値のheightにする）</param>
    void Play(const Vector3& position);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// エフェクトを事前に作ってプールへ入れる。アセットがなければプールを空のままにし、ログを出す。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元</param>
    void CreatePool(GameEngine::EffectsManager* effectsManager);

    /// <summary>
    /// 再生していないエフェクトを探す。なければnullptr。
    /// </summary>
    GameEngine::EffectObject* AcquireEffect();

private:
    // 調整値
    float height_ = 0.5f;                           // 閃光を出す高さ（弾の高さと同じ）

    // 定数
    static constexpr uint32_t kPoolSize = 32;       // 事前に作る閃光の数（同時に出せる上限）
    inline static const char* kEffectName = "SplitFlash"; // エフェクトエディタで作るエフェクトの名前
    inline static const char* kDebugName = "SplitFlashEffect";

    // 状態
    std::vector<std::unique_ptr<GameEngine::EffectObject>> pool_; // 事前に作った閃光（アセットがなければ空）
    size_t searchStart_ = 0;                        // 空きを探し始める位置

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
