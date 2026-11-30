#pragma once
#include <memory>
#include "IGameObject.h"
#include "Application/Game/UI/HudInput.h"
#include "Camera.h"
#include "Application/Game/UI/HpHudView.h"

/// <summary>
/// 常時表示のUI。左上にHPアイコン（3D）を出す。フェーズは表示しない。
/// ゲームのクラスを知らず、GameSceneから受け取ったHudInputだけで表示する。
/// 演出は止まらない時間で進める。
/// </summary>
class GameHud : public GameEngine::IGameObject {
public:
    /// <summary>
    /// HPアイコンを準備する。
    /// </summary>
    /// <param name="camera">HPアイコンを画面に固定するためのカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="hpModels">HPアイコンのモデル</param>
    /// <param name="whiteTextureHandle">単色の描画に使う白いテクスチャのハンドル</param>
    GameHud(const GameEngine::Camera* camera, const HpHudModels& hpModels, uint32_t whiteTextureHandle);
    ~GameHud() override = default;

    /// <summary>
    /// HPアイコンの演出を進める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// HPアイコンを描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 表示する値を設定する。毎フレーム、GameSceneの更新の最後に呼ぶ。
    /// </summary>
    /// <param name="input">表示する値</param>
    void SetInput(const HudInput& input);

    /// <summary>
    /// 被弾の演出を始める（HPアイコンの核が砕ける）。
    /// </summary>
    void PlayDamage() { hpHudView_->PlayDamage(); }

    /// <summary>
    /// 描くかどうかを設定する。falseの間も、HPアイコンの演出などの状態は保たれ、trueに戻すと元どおり描く。毎フレーム呼ぶ。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetVisible(bool isVisible) { isVisible_ = isVisible; }

private:
    // 状態
    bool isVisible_ = true;           // 描くか（強化の選択中などはGameSceneが隠す）

    // 描画
    std::unique_ptr<HpHudView> hpHudView_;                    // HPアイコン（3D）
};
