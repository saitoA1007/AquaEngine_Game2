#pragma once
#include <memory>
#include "DebugParameter.h"

/// <summary>
/// 大ボスの登場の演出の時間の流れ（C9）。「寄る → 昇る → 燃え上がり → 戻る → 終わり」の順に、止まらない時間で進む。
/// 演出の間は世界を止める（タイムスケール0）。何を出すかはGameSceneが決め、このクラスは時間と状態と、
/// 昇る見た目（床からの高さと大きさの倍率）とカメラ・揺れの調整値だけを持つ。GameSceneがunique_ptrで持ち、GameScene::Updateから進める。
/// </summary>
class BossIntroSequence {
public:
    // 演出の状態
    enum class State {
        kIdle,     // 始まっていない
        kFocus,    // カメラが自機から大ボスへ寄る（大ボスはまだ床の下）
        kRise,     // 大ボスが床の下から昇り、弾んで現れる（炎の輪と炎の柱、弱い揺れ）
        kBurst,    // 燃え上がり（炎の衝撃波、強い揺れ、振動）の後の間
        kReturn,   // カメラが自機へ戻る
        kFinished, // 終わり（世界を動かし、入力を戻し、「FINAL PHASE」を出す）
    };

public:
    /// <summary>
    /// 調整値を登録する。
    /// </summary>
    BossIntroSequence();
    ~BossIntroSequence() = default;

    /// <summary>
    /// 寄るところから始める。始めた瞬間が寄りの入り（GameSceneはこの呼び出しの直後に寄りを始める）。
    /// </summary>
    void Start();

    /// <summary>
    /// 止まらない時間で進め、状態が変わったらtrueを返す。変わった先はGetStateで調べる。
    /// </summary>
    /// <param name="deltaTime">止まらない時間の経過時間（秒）</param>
    /// <returns>このフレームで次の状態に入ったらtrue</returns>
    bool Update(float deltaTime);

    /// <summary>
    /// 今の状態を返す。
    /// </summary>
    State GetState() const { return state_; }

    /// <summary>
    /// 演出の途中か（始まっていて、まだ終わっていない）を返す。ポーズを開けるかとタイムスケールの判定に使う。
    /// </summary>
    bool IsActive() const { return state_ != State::kIdle && state_ != State::kFinished; }

    /// <summary>
    /// 演出の間の世界の速さを返す。演出の間は0（世界を止める）。演出の外では使わない（1を返す）。
    /// </summary>
    float GetTimeScale() const { return IsActive() ? 0.0f : 1.0f; }

    /// <summary>
    /// 大ボスの見た目の、床からの高さのずれを返す（ワールド単位。負なら床の下）。寄る間は床の下、昇る間に0へ近づく。
    /// </summary>
    float GetRiseHeight() const;

    /// <summary>
    /// 大ボスの見た目の大きさの倍率を返す。寄る間は0、昇る間に1を越えてから1へ弾んで戻る。
    /// </summary>
    float GetRiseScale() const;

    // カメラと揺れの調整値（GameSceneが読む）
    float GetFocusDistance() const { return focusDistance_; }
    float GetFocusTime() const { return focusTime_; }
    float GetReturnTime() const { return returnTime_; }
    float GetRiseShakeAmplitude() const { return riseShakeAmplitude_; }
    float GetBurstShakeAmplitude() const { return burstShakeAmplitude_; }
    float GetBurstShakeTime() const { return burstShakeTime_; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 次の状態に入り、時間を0から数え直す。
    /// </summary>
    void Enter(State state);

    /// <summary>
    /// 昇る間の進み（0〜1）を返す。寄る間は0、昇り終えた後は1。
    /// </summary>
    float GetRiseProgress() const;

private:
    // 調整値（時間。どれも止まらない時間）
    float focusTime_ = 0.6f;      // カメラが大ボスへ寄るまでの時間（秒）（仮）
    float riseTime_ = 1.2f;       // 大ボスが床の下から昇って現れるまでの時間（秒）（仮）
    float burstHoldTime_ = 0.3f;  // 燃え上がりからカメラが戻り始めるまでの間（秒）（仮）
    float returnTime_ = 0.6f;     // カメラが自機へ戻るまでの時間（秒）（仮）

    // 調整値（カメラ）
    float focusDistance_ = 18.0f; // 寄り切ったときの、大ボスからの距離（普段は25）（仮）

    // 調整値（昇る見た目）
    float riseDepth_ = 3.0f;      // 昇り始めの、床の下への深さ（ワールド単位）（仮）
    float riseOvershoot_ = 1.7f;  // 大きさの弾みの強さ（大きいほど1を大きく越える。0で弾まない）（仮）

    // 調整値（揺れ）
    float riseShakeAmplitude_ = 0.06f;  // 昇る間に続く弱い揺れの強さ（ワールド単位）（仮）
    float burstShakeAmplitude_ = 0.6f;  // 燃え上がりの強い揺れの強さ（ワールド単位）（仮）
    float burstShakeTime_ = 0.5f;       // 燃え上がりの強い揺れの長さ（秒）（仮）

    // 状態
    State state_ = State::kIdle;
    float timer_ = 0.0f;          // 今の状態に入ってからの時間（秒）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
