#pragma once
#include <cstdint>
#include <memory>
#include "DebugParameter.h"

/// <summary>
/// 大ボスの撃破の演出の時間の流れ（C9）。「スローで寄る → ひび×3 → 砕ける → 引いて戻る → 終わり」の順に、止まらない時間で進む。
/// 寄ってから砕けた後の少しの間までは世界をslowScale倍で動かし、引いて戻る間は1倍で動かす。
/// 何を出すかはGameSceneが決め、このクラスは時間と状態と世界の速さと、カメラ・ひび・砕けの強さの調整値だけを持つ。
/// GameSceneがunique_ptrで持ち、GameScene::Updateから進める。
/// </summary>
class BossVictorySequence {
public:
    // 演出の状態
    enum class State {
        kIdle,     // 始まっていない
        kZoom,     // とどめの後、スローでカメラが大ボスへ寄る
        kCrack,    // 割れ目が3回広がる（回ごとにUpdateがtrueを返す）
        kShatter,  // 砕けた（大ボス、残った雑魚、弾）。破片がスローで飛ぶ間
        kPullBack, // 世界を1倍に戻し、カメラが自機へ引いて戻る。クリアの画面を開くまでの間
        kFinished, // 終わり（クリアの画面を開く）
    };

public:
    /// <summary>
    /// 調整値を登録する。
    /// </summary>
    BossVictorySequence();
    ~BossVictorySequence() = default;

    /// <summary>
    /// スローの寄りから始める。始めた瞬間が寄りの入り（GameSceneはこの呼び出しの直後に寄りを始める）。
    /// </summary>
    void Start();

    /// <summary>
    /// 演出の途中なら、そこで打ち切って終わった状態にする（ゲームオーバーを優先するとき）。
    /// 終わった状態なので、同じゲームで2回始めず、Updateも進まない。演出の途中でなければ何もしない。
    /// </summary>
    void Abort();

    /// <summary>
    /// 止まらない時間で進め、状態が変わったとき、または割れ目が1回広がったときにtrueを返す。変わった先はGetStateとGetCrackCountで調べる。
    /// </summary>
    /// <param name="deltaTime">止まらない時間の経過時間（秒）</param>
    /// <returns>このフレームで次の状態に入った、または割れ目が広がったらtrue</returns>
    bool Update(float deltaTime);

    /// <summary>
    /// 今の状態を返す。
    /// </summary>
    State GetState() const { return state_; }

    /// <summary>
    /// 始めたことがあるか（演出の途中か、終わった後）を返す。同じゲームで2回始めないために使う。
    /// </summary>
    bool IsStarted() const { return state_ != State::kIdle; }

    /// <summary>
    /// 演出の途中か（始まっていて、まだ終わっていない）を返す。ポーズを開けるかとタイムスケールの判定に使う。
    /// </summary>
    bool IsActive() const { return state_ != State::kIdle && state_ != State::kFinished; }

    /// <summary>
    /// 演出の間の世界の速さを返す。寄り・ひび・砕けた直後はslowScale、引いて戻る間は1。演出の外では使わない（1を返す）。
    /// </summary>
    float GetTimeScale() const;

    /// <summary>
    /// 今までに広がった割れ目の回数を返す（0〜crackCount）。
    /// </summary>
    int32_t GetCrackCount() const { return crackCount_; }

    /// <summary>
    /// 割れ目の回数の最大を返す（ひびの最後の回）。
    /// </summary>
    int32_t GetMaxCrackCount() const { return kMaxCrackCount; }

    /// <summary>
    /// 回ごとに強める演出の倍率を返す。1回目で1、回を追うごとにcrackGrowthずつ増える。
    /// </summary>
    /// <param name="crackCount">何回目のひびか（1から）</param>
    float GetCrackStrength(int32_t crackCount) const;

    // カメラ・ひび・砕けの調整値（GameSceneが読む）
    float GetSlowScale() const { return slowScale_; }
    float GetZoomDistance() const { return zoomDistance_; }
    float GetZoomTime() const { return zoomTime_; }
    float GetReturnTime() const { return returnTime_; }
    float GetCrackFlashTime() const { return crackFlashTime_; }
    float GetCrackShardRadius() const { return crackShardRadius_; }
    float GetCrackShakeAmplitude() const { return crackShakeAmplitude_; }
    float GetCrackShakeTime() const { return crackShakeTime_; }
    float GetShatterRadiusScale() const { return shatterRadiusScale_; }
    float GetShatterShakeAmplitude() const { return shatterShakeAmplitude_; }
    float GetShatterShakeTime() const { return shatterShakeTime_; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 次の状態に入り、時間を0から数え直す。
    /// </summary>
    void Enter(State state);

private:
    // 調整値（時間。どれも止まらない時間）
    float slowScale_ = 0.2f;          // 寄り・ひび・砕けた直後の世界の速さ（倍）（仮）
    float zoomTime_ = 0.8f;           // カメラが大ボスへ寄るまでの時間（秒。寄り切ったら1回目のひび）（仮）
    float crackInterval_ = 0.35f;     // ひびの間隔（秒。3回目のひびからこの時間で砕ける）（仮）
    float shatterSlowTime_ = 0.5f;    // 砕けてから世界を1倍に戻すまでの、破片がスローで飛ぶ間（秒）（仮）
    float returnTime_ = 0.8f;         // カメラが自機へ引いて戻るまでの時間（秒）（仮）
    float clearDelay_ = 0.8f;         // 世界を1倍に戻してから、クリアの画面を開くまでの時間（秒）（仮）

    // 調整値（カメラ）
    float zoomDistance_ = 14.0f;      // 寄り切ったときの、大ボスからの距離（普段は25）（仮）

    // 調整値（ひび。回ごとに強める）
    float crackGrowth_ = 0.5f;        // 回を追うごとに増える演出の倍率（1回目が1、2回目が1+crackGrowth）（仮）
    float crackFlashTime_ = 0.08f;    // ひびで大ボスが白く光る時間（秒。止まらない時間）（仮）
    float crackShardRadius_ = 1.0f;   // ひびで飛ぶ小さな破片が収まる球の半径（1回目。ワールド単位）（仮）
    float crackShakeAmplitude_ = 0.12f; // ひびの小さな揺れの強さ（1回目。ワールド単位）（仮）
    float crackShakeTime_ = 0.2f;     // ひびの小さな揺れの長さ（秒）（仮）

    // 調整値（砕ける）
    float shatterRadiusScale_ = 2.0f; // 砕けるときの破片の半径の倍率（普段の割れる半径に対する倍率）（仮）
    float shatterShakeAmplitude_ = 0.7f; // 砕けるときの強い揺れの強さ（ワールド単位）（仮）
    float shatterShakeTime_ = 0.6f;   // 砕けるときの強い揺れの長さ（秒）（仮）

    // 定数
    static constexpr int32_t kMaxCrackCount = 3; // ひびの回数（ユーザーが選んだ「寄ってひび→砕ける」の3回）

    // 状態
    State state_ = State::kIdle;
    float timer_ = 0.0f;              // 今の状態に入ってからの時間（秒）
    int32_t crackCount_ = 0;          // 今までに広がった割れ目の回数

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
