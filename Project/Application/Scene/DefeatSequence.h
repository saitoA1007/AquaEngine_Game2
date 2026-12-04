#pragma once
#include <memory>
#include "DebugParameter.h"

/// <summary>
/// ゲームオーバーの演出の時間の流れ（C7）。「スロー → 凍り付き → 終わり」の順に、止まらない時間で進む。
/// スローの間は世界をslowScale倍で動かし、凍り付きからは世界を止める。何を出すかはGameSceneが決め、
/// このクラスは時間と状態と世界の速さだけを持つ。GameSceneがunique_ptrで持ち、GameScene::Updateから進める。
/// </summary>
class DefeatSequence {
public:
    // 演出の状態
    enum class State {
        kIdle,     // 始まっていない
        kSlow,     // スロー（核が砕け、カメラが寄る）
        kFreeze,   // 凍り付き（世界が止まり、画面の端から霜が張る）
        kFinished, // 終わり（終わりの表示を開く）
    };

public:
    /// <summary>
    /// 調整値を登録する。
    /// </summary>
    DefeatSequence();
    ~DefeatSequence() = default;

    /// <summary>
    /// スローから始める。始めた瞬間がスローの入り（GameSceneはこの呼び出しの直後にスローの入りの演出を出す）。
    /// </summary>
    void Start();

    /// <summary>
    /// 止まらない時間で進め、状態が変わったらtrueを返す。変わった先はGetStateで調べる。
    /// </summary>
    /// <param name="deltaTime">止まらない時間の経過時間（秒）</param>
    /// <returns>このフレームで凍り付きか終わりに入ったらtrue</returns>
    bool Update(float deltaTime);

    /// <summary>
    /// 今の状態を返す。
    /// </summary>
    State GetState() const { return state_; }

    /// <summary>
    /// ゲームが終わった後の世界の速さを返す。スローの間はslowScale、それ以外（凍り付き・終わり・始まっていない）は0。
    /// ゲームが終わっていない間の速さ（1）は、GameSceneが決める。
    /// </summary>
    float GetTimeScale() const;

    /// <summary>
    /// 終わり（終わりの表示を開く時）に入ったかを返す。
    /// </summary>
    bool IsFinished() const { return state_ == State::kFinished; }

    /// <summary>
    /// 凍り付きの長さ（秒）を返す。凍り付きの間に霜を張る時間に使う。
    /// </summary>
    float GetFreezeTime() const { return freezeTime_; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    float slowScale_ = 0.25f;   // スローの間の世界の速さ（倍）（仮）
    float slowTime_ = 1.2f;     // スローの長さ（秒。止まらない時間）（仮）
    float freezeTime_ = 0.8f;   // 凍り付きの長さ（秒。止まらない時間。この間に霜が張る）（仮）

    // 状態
    State state_ = State::kIdle;
    float timer_ = 0.0f;        // 今の状態に入ってからの時間（秒）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
