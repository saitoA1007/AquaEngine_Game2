#pragma once
#include <memory>
#include <random>
#include "Camera.h"
#include "DebugParameter.h"
#include "Vector3.h"

/// <summary>
/// このゲーム専用のカメラ。ターゲットを追従する固定角度の見下ろしカメラ。
/// 調整値と指数補間を持ち、エンジンのCameraを所有する。
/// 被弾などで画面を揺らすときは、追従の位置はそのままに、カメラの位置へ揺れだけを足す。
/// </summary>
class GameCamera {
public:
    /// <summary>
    /// エンジンのCameraと調整値を準備する。
    /// </summary>
    /// <param name="clientWidth">画面の横幅</param>
    /// <param name="clientHeight">画面の縦幅</param>
    GameCamera(int clientWidth, int clientHeight);
    ~GameCamera() = default;

    /// <summary>
    /// ターゲット位置へ補間しながら追従し、Cameraを更新する。初回の呼び出しは補間せず目標位置へ合わせる。
    /// </summary>
    /// <param name="targetPosition">追従するターゲットのワールド位置</param>
    void Update(const Vector3& targetPosition);

    /// <summary>
    /// 描画に登録するエンジンのCameraを取得する。所有はGameCamera。
    /// </summary>
    GameEngine::Camera* GetCamera() { return camera_.get(); }

    /// <summary>
    /// 画面の揺れを始める。揺れている途中なら、最初の強さからやり直す。
    /// 揺れは止まらない時間で進むため、ヒットストップ中も見える。
    /// </summary>
    void StartShake();

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 揺れの残り時間を止まらない時間で進め、今のフレームでカメラの位置へ足すずれを返す。
    /// 揺れは残り時間に比例して弱まり、揺れていなければ0を返す。
    /// </summary>
    /// <returns>カメラの位置へ足すずれ（ワールド単位）</returns>
    Vector3 UpdateShake();

private:
    // 調整値
    float distance_ = 25.0f;   // ターゲットからの距離
    float pitchDeg_ = 60.0f;   // 見下ろす角度（度）。90で真上
    float followRate_ = 8.0f;  // 追従の速さ（1/秒）。大きいほど早く追いつく

    // 調整値（画面の揺れ）
    float shakeTime_ = 0.25f;      // 揺れの長さ（秒。止まらない時間で進む）（仮）
    float shakeAmplitude_ = 0.3f;  // 揺れ始めの、各軸の最大のずれ（ワールド単位）（仮）

    // 定数
    static constexpr uint32_t kShakeSeed = 12345u; // 揺れの乱数のシード（毎回同じ揺れ方にする）

    // 状態
    Vector3 position_ = { 0.0f, 0.0f, 0.0f }; // カメラの現在位置（追従の位置。揺れは含まない）
    bool isInitialized_ = false;               // 初回の位置合わせが済んだか
    float shakeTimer_ = 0.0f;                  // 揺れの残り時間（秒）。0なら揺れていない
    std::mt19937 shakeRandom_{ kShakeSeed };   // 揺れの向きを決める乱数

    // エンジン機能
    std::unique_ptr<GameEngine::Camera> camera_;
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
