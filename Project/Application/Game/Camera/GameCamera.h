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
/// 開始のワンクッションでは高い所から降り、ゲームオーバーでは自機へ寄る（どちらも距離だけを変える）。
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

    /// <summary>
    /// 開始のワンクッションのカメラの降下を始める。高い所（introDistance）から今の距離（distance）へ、
    /// introTimeの間にゆっくり止まるように降りる。時間は止まらない時間で進む。
    /// </summary>
    void StartIntro();

    /// <summary>
    /// 降下が終わったか（降下を始めていなければtrue）を返す。
    /// </summary>
    bool IsIntroFinished() const { return !isIntroActive_ || introTimer_ >= introTime_; }

    /// <summary>
    /// ゲームオーバーの寄りを始める。今の距離からdefeatDistanceへ、defeatZoomTimeの間に止まらない時間で寄せる。
    /// 追従はゲームの時間のまま（世界が止まっても、距離だけは縮む）。
    /// </summary>
    void StartDefeatZoom();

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

    /// <summary>
    /// 降下と寄りの時間を止まらない時間で進め、今のフレームのターゲットからの距離を返す。
    /// 降下中は高い所から、寄りの間は寄り始めの距離から、どちらもease out cubicで目標の距離へ近づける。
    /// </summary>
    /// <returns>ターゲットからの距離</returns>
    float UpdateDistance();

    /// <summary>
    /// 0〜1の進みを、速く動き始めてゆっくり止まる形へ変える（ease out cubic）。
    /// </summary>
    static float EaseOut(float t);

private:
    // 調整値
    float distance_ = 25.0f;   // ターゲットからの距離
    float pitchDeg_ = 60.0f;   // 見下ろす角度（度）。90で真上
    float followRate_ = 8.0f;  // 追従の速さ（1/秒）。大きいほど早く追いつく

    // 調整値（画面の揺れ）
    float shakeTime_ = 0.25f;      // 揺れの長さ（秒。止まらない時間で進む）（仮）
    float shakeAmplitude_ = 0.3f;  // 揺れ始めの、各軸の最大のずれ（ワールド単位）（仮）

    // 調整値（開始のワンクッションの降下）
    float introDistance_ = 60.0f;  // 降り始めの、ターゲットからの距離（仮）
    float introTime_ = 1.6f;       // 降り切るまでの時間（秒。止まらない時間）（仮）

    // 調整値（ゲームオーバーの寄り）
    float defeatDistance_ = 15.0f;  // 寄り切ったときの、ターゲットからの距離（仮）
    float defeatZoomTime_ = 1.2f;   // 寄り切るまでの時間（秒。止まらない時間。敗北のスローと同じ長さ）（仮）

    // 定数
    static constexpr uint32_t kShakeSeed = 12345u; // 揺れの乱数のシード（毎回同じ揺れ方にする）

    // 状態
    Vector3 followPosition_ = { 0.0f, 0.0f, 0.0f }; // 追従している点（ターゲットへ補間で近づく。カメラの位置はここに距離の分のずれと揺れを足す）
    bool isInitialized_ = false;               // 初回の位置合わせが済んだか
    float shakeTimer_ = 0.0f;                  // 揺れの残り時間（秒）。0なら揺れていない
    std::mt19937 shakeRandom_{ kShakeSeed };   // 揺れの向きを決める乱数
    bool isIntroActive_ = false;               // 降下を始めたか（降り切っても立てたまま。IsIntroFinishedで時間を見る）
    float introTimer_ = 0.0f;                  // 降下を始めてからの時間（秒）
    bool isDefeatZoomActive_ = false;          // ゲームオーバーの寄りを始めたか
    float defeatZoomTimer_ = 0.0f;             // 寄りを始めてからの時間（秒）
    float defeatZoomStartDistance_ = 0.0f;     // 寄り始めたときの距離

    // エンジン機能
    std::unique_ptr<GameEngine::Camera> camera_;
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
