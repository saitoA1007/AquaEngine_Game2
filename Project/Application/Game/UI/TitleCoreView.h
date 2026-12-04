#pragma once
#include <memory>
#include "IGameObject.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Application/Game/Player/PlayerView.h"

/// <summary>
/// タイトルの中央に浮かぶ自機の核と枠（C7）。見た目はゲームと同じPlayerViewを使い、
/// フィールドの中心の少し上でゆっくり上下させ、向きをゆっくり回す。決定の入力でPlayDecideを呼ぶと、核が一瞬大きくなり白く光る。
/// 時間は止まらない時間で進める。GameObjectManagerが所有する。
/// </summary>
class TitleCoreView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 核と枠の見た目を作り、調整値を登録する。モデルが足りなければ例外を投げる（PlayerViewと同じ）。
    /// </summary>
    /// <param name="assets">自機の見た目のモデルと画像。核と枠だけを使う</param>
    explicit TitleCoreView(const PlayerViewAssets& assets);
    ~TitleCoreView() override = default;

    /// <summary>
    /// 上下の揺れと向きの回転を進め、見た目を更新する。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 核と枠を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 決定の反応を出す。核と枠が一瞬大きくなり（PlayPulse）、白く光る（PlayFlash）。
    /// </summary>
    void PlayDecide();

    /// <summary>
    /// 核の中心の位置を返す（揺れを含まない基準の位置。PlayerViewが浮かせる高さを足した所）。冷気の粒をここから出す。
    /// </summary>
    Vector3 GetCoreCenter() const;

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    Vector3 basePosition_ = { 0.0f, 1.2f, 0.0f }; // 浮かべる基準の位置（フィールドの中心の少し上。PlayerViewがさらに浮かせる）（仮）
    float bobHeight_ = 0.25f;     // 上下の揺れの幅（片側）（仮）
    float bobPeriod_ = 3.2f;      // 上下の揺れの周期（秒）（仮）
    float turnPeriod_ = 12.0f;    // 向きが1周する時間（秒）（仮）
    float coreLiftHeight_ = 0.6f; // PlayerViewが核を浮かせる高さ（PlayerViewのliftHeightと同じ値。粒を出す高さに使う）

    // 状態
    float timer_ = 0.0f;          // 経過時間（秒。止まらない時間）
    Vector3 position_ = { 0.0f, 0.0f, 0.0f }; // 揺れを含めた今の位置

    // 見た目と調整値の機能
    std::unique_ptr<PlayerView> view_;
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
