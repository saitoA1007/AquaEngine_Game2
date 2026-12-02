#pragma once
#include <memory>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "DebugParameter.h"
#include "Matrix4x4.h"
#include "Vector3.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// 自機の周りの回復のエフェクト。中ボスを倒してHPが戻ったときに、水色と白の粒が核の高さから上へ上がる。
/// エフェクトの絵はエンジンのEffectのアセット「PlayerHeal」を使い、EffectPoolで事前に作る（アセットがなければログを1回出して何も出さない）。
/// 粒は自機の位置の行列を親にして、自機が動いたら付いていく。自機の位置はGameSceneが毎フレーム渡す。
/// 動きはゲームの時間で進める。
/// </summary>
class PlayerHealEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit PlayerHealEffect(GameEngine::EffectsManager* effectsManager);
    ~PlayerHealEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトをゲームの時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 自機の位置を渡す。粒はこの位置に付いていく。毎フレーム、GameSceneが呼ぶ。
    /// </summary>
    /// <param name="playerPosition">自機の位置</param>
    void SetFollowPosition(const Vector3& playerPosition);

    /// <summary>
    /// 回復のエフェクトを1回出す。再生していないエフェクトがなければ（アセットがないときも）出さない。
    /// </summary>
    void Play();

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    float height_ = 0.6f;                           // 粒を出す高さ（自機の位置から。PlayerViewの核を浮かせる高さliftHeightと同じ）

    // 定数
    static constexpr uint32_t kPoolSize = 2;        // 事前に作るエフェクトの数（続けて倒したときに重ねて出せる数）
    inline static const char* kEffectName = "PlayerHeal"; // エフェクトのアセットの名前（Resources/Json/Effects）
    inline static const char* kDebugName = "PlayerHealEffect";

    // 状態
    std::unique_ptr<EffectPool> pool_;              // 回復のエフェクト
    Matrix4x4 followMatrix_ = Matrix4x4::MakeIdentity(); // 粒の親の行列（自機の位置への平行移動）。粒が参照するので、このオブジェクトが持つ

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
