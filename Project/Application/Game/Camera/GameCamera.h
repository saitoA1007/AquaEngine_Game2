#pragma once
#include <algorithm>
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
/// 大ボスの登場・撃破の演出（C9）では、見る点を自機から大ボスへ移して戻す（StartFocus、StartFocusReturn）。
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

    /// <summary>
    /// 見る点（注視点）をターゲットから指定の点へ移し、距離を変え始める（大ボスの登場・撃破の演出）。
    /// 今見ている点と距離から、timeの間にease in outで移す。移し終えたら、戻すまでその点と距離のまま止める。時間は止まらない時間で進む。
    /// </summary>
    /// <param name="point">見る点（高さは使わない）</param>
    /// <param name="distance">見る点からの距離</param>
    /// <param name="time">移し終えるまでの時間（秒）</param>
    void StartFocus(const Vector3& point, float distance, float time);

    /// <summary>
    /// 見る点を指定の点からターゲットへ、距離を普段の距離（distance）へ戻し始める。今見ている点と距離から、timeの間にease in outで戻す。
    /// 戻し終えたら、普段の追従に戻る。見る点を移していなければ何もしない。
    /// </summary>
    /// <param name="time">戻し終えるまでの時間（秒）</param>
    void StartFocusReturn(float time);

    /// <summary>
    /// 見る点を移しているか（移す途中・止めている間・戻す途中）を返す。
    /// </summary>
    bool IsFocusActive() const { return focusState_ != FocusState::kNone; }

    /// <summary>
    /// 強さと長さを指定して、画面の揺れを始める。揺れは残り時間に比例して弱まる。揺れている途中なら、強い方を残してやり直す。
    /// </summary>
    /// <param name="amplitude">揺れ始めの、各軸の最大のずれ（ワールド単位）</param>
    /// <param name="time">揺れの長さ（秒。止まらない時間）</param>
    void StartShake(float amplitude, float time);

    /// <summary>
    /// 弱まらずに続く揺れの強さを設定する（大ボスが昇る間）。0で止める。時間で弱まる揺れ（StartShake）とは別に足す。
    /// </summary>
    /// <param name="amplitude">各軸の最大のずれ（ワールド単位）</param>
    void SetContinuousShake(float amplitude) { continuousShakeAmplitude_ = (std::max)(amplitude, 0.0f); }

private:
    // 見る点を移す状態
    enum class FocusState {
        kNone,      // 移していない（ターゲットを追従する）
        kMoving,    // 指定の点へ移す途中と、移し終えて止めている間
        kReturning, // ターゲットへ戻す途中
    };

    /// <summary>
    /// 見る点を移す時間を止まらない時間で進め、このフレームに見る点と距離を求める。
    /// 移していないときは、追従している点と、降下・寄りで決まる距離をそのまま返す。
    /// </summary>
    /// <param name="followDistance">移していないときの距離（UpdateDistanceの結果）</param>
    /// <param name="outPoint">このフレームに見る点</param>
    /// <param name="outDistance">このフレームの距離</param>
    void UpdateFocus(float followDistance, Vector3& outPoint, float& outDistance);

    /// <summary>
    /// 0〜1の進みを、ゆっくり動き始めてゆっくり止まる形へ変える（ease in out cubic）。
    /// </summary>
    static float EaseInOut(float t);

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
    float shakeAmplitudeNow_ = 0.0f;           // 今の時間で弱まる揺れの、揺れ始めの強さ（StartShakeで決まる）
    float shakeTimeNow_ = 0.0f;                // 今の時間で弱まる揺れの長さ（秒。StartShakeで決まる）
    float continuousShakeAmplitude_ = 0.0f;    // 弱まらずに続く揺れの強さ（0なら揺れない）
    FocusState focusState_ = FocusState::kNone; // 見る点を移す状態
    float focusTimer_ = 0.0f;                  // 移す・戻すを始めてからの時間（秒）
    float focusTime_ = 0.0f;                   // 移す・戻すのにかける時間（秒）
    Vector3 focusFromPoint_ = { 0.0f, 0.0f, 0.0f }; // 移す・戻すを始めたときに見ていた点
    float focusFromDistance_ = 0.0f;           // 移す・戻すを始めたときの距離
    Vector3 focusPoint_ = { 0.0f, 0.0f, 0.0f }; // 移す先の点
    float focusDistance_ = 0.0f;               // 移す先の距離
    Vector3 viewPoint_ = { 0.0f, 0.0f, 0.0f }; // 前のフレームに見ていた点（移す・戻すの始まりに使う）
    float viewDistance_ = 0.0f;                // 前のフレームの距離（移す・戻すの始まりに使う）

    // エンジン機能
    std::unique_ptr<GameEngine::Camera> camera_;
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
