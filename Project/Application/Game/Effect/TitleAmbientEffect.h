#pragma once
#include <memory>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// タイトルの飾りのエフェクト（C7）。核から昇る冷気の粒（TitleCoreAura）と、フィールドに舞う氷の粒（TitleIceDust）を出し続ける。
/// どちらもループするエンジンのEffectのアセットで、EffectPoolで事前に作る（アセットがなければログを1回出して何も出さない）。
/// 時間は止まらない時間で進める。GameObjectManagerが所有する。
/// </summary>
class TitleAmbientEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit TitleAmbientEffect(GameEngine::EffectsManager* effectsManager);
    ~TitleAmbientEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトを止まらない時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 2つのエフェクトを出し始める（ループするので、出し続ける）。TitleSceneが作った直後に1回呼ぶ。
    /// </summary>
    /// <param name="coreCenter">核の中心の位置。冷気の粒はここから昇る</param>
    void Start(const Vector3& coreCenter);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    Vector3 dustCenter_ = { 0.0f, 3.0f, 0.0f }; // 氷の粒を漂わせる範囲の中心（フィールドの中心の上）（仮）

    // 定数
    static constexpr uint32_t kPoolSize = 1;                    // ループするので、それぞれ1つだけ作る
    inline static const char* kAuraEffectName = "TitleCoreAura"; // 核から昇る冷気の粒（Resources/Json/Effects）
    inline static const char* kDustEffectName = "TitleIceDust";  // フィールドに舞う氷の粒（Resources/Json/Effects）

    // 状態
    std::unique_ptr<EffectPool> auraPool_;
    std::unique_ptr<EffectPool> dustPool_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
