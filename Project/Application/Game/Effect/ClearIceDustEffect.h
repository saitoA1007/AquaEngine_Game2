#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "EffectsManager.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Application/Game/Effect/EffectPool.h"

/// <summary>
/// クリアの画面で、フィールドに舞って、ときどききらめく氷の粒（C9「氷の世界が輝く」）。
/// タイトルのエフェクトのアセット「TitleIceDust」（ループ）をそのまま使い、EffectPoolで事前に作る（アセットがなければログを1回出して何も出さない）。
/// クリアのときだけGameSceneがPlayで出す。クリアの後は世界が止まっているため、時間は止まらない時間で進める。GameObjectManagerが所有する。
/// </summary>
class ClearIceDustEffect : public GameEngine::IGameObject {
public:
    /// <summary>
    /// エフェクトを事前に作り、調整値を登録する。
    /// </summary>
    /// <param name="effectsManager">エフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。nullなら例外を投げる。</param>
    explicit ClearIceDustEffect(GameEngine::EffectsManager* effectsManager);
    ~ClearIceDustEffect() override = default;

    /// <summary>
    /// 調整値の反映と、再生中のエフェクトを止まらない時間で進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 再生中のエフェクトを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 氷の粒を出し始める（ループするので、シーンが終わるまで出し続ける）。2回目からは何もしない。
    /// </summary>
    /// <param name="viewCenter">画面の中心に見えている床の位置（自機の位置）。粒はここからcenterOffsetだけずらした範囲に舞う</param>
    void Play(const Vector3& viewCenter);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    Vector3 centerOffset_ = { 0.0f, 3.0f, 0.0f }; // 粒を漂わせる範囲の中心の、自機の位置からのずれ（タイトルと同じ高さ）（仮）

    // 定数
    static constexpr uint32_t kPoolSize = 1;                  // ループするので1つだけ作る
    inline static const char* kEffectName = "TitleIceDust";   // タイトルのフィールドに舞う氷の粒（Resources/Json/Effects）
    inline static const char* kDebugName = "ClearIceDustEffect";

    // 状態
    std::unique_ptr<EffectPool> pool_;
    bool isPlaying_ = false;                     // 出し始めたか

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
