#pragma once
#include <memory>
#include "Camera.h"
#include "DebugParameter.h"
#include "Vector3.h"

/// <summary>
/// タイトルのカメラ（C7）。斜め上からフィールドの中心を見下ろし、そのまわりをゆっくり回る。
/// 時間は止まらない時間で進める。TitleSceneがunique_ptrで持ち、毎フレームUpdateを呼ぶ。
/// </summary>
class TitleCamera {
public:
    /// <summary>
    /// カメラを作り、調整値を登録する。
    /// </summary>
    /// <param name="clientWidth">画面の幅（px）</param>
    /// <param name="clientHeight">画面の高さ（px）</param>
    TitleCamera(int clientWidth, int clientHeight);
    ~TitleCamera() = default;

    /// <summary>
    /// 回る角度を進め、カメラの位置と向きを決める。
    /// </summary>
    void Update();

    /// <summary>
    /// 描画に使うカメラを返す。このオブジェクトが所有する。
    /// </summary>
    GameEngine::Camera* GetCamera() { return camera_.get(); }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    float orbitPeriod_ = 40.0f;   // 1周にかかる時間（秒）
    float distance_ = 12.0f;      // 注視点からの距離（核が画面の中央で見える大きさ）（仮）
    float pitchDeg_ = 22.0f;      // 見下ろす角度（度）。90で真上（仮）
    float lookHeight_ = 1.8f;     // 注視点の高さ（フィールドの中心から上へ。核の高さ）（仮）

    // 状態
    float angle_ = 0.0f;          // 回った角度（ラジアン）

    // カメラと調整値の機能
    std::unique_ptr<GameEngine::Camera> camera_;
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
