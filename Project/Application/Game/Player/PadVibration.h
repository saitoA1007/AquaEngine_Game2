#pragma once
#include <memory>
#include "InputCommand.h"
#include "DebugParameter.h"

/// <summary>
/// コントローラーの振動。命中と被弾と分裂の短い振動をまとめ、重なったときは最大値を出す。
/// 左右のモーターは同じ値で、強さと長さはDebugParameterで調整する。
/// エンジンの振動は次に呼ぶまで続くため、毎フレームのUpdateで長さを管理し、破棄時に止める。
/// </summary>
class PadVibration {
public:
    /// <summary>
    /// 調整値を登録する。
    /// </summary>
    /// <param name="inputCommand">振動の出力先。シーンが所有し、このオブジェクトより長く生存する。</param>
    explicit PadVibration(GameEngine::InputCommand* inputCommand);

    /// <summary>
    /// 振動を止める。
    /// </summary>
    ~PadVibration();

    /// <summary>
    /// 自機の弾が敵に命中したときの振動を始める。命中のたびに時間が延びる。
    /// </summary>
    void PlayHit() { hitTimer_ = hitTime_; }

    /// <summary>
    /// 被弾したときの振動を始める。
    /// </summary>
    void PlayDamage() { damageTimer_ = damageTime_; }

    /// <summary>
    /// 敵が割れて弾が分裂したときの振動を始める。連鎖で鳴りっぱなしにならないよう、前の分裂の振動から最低間隔が空くまでは何もしない。
    /// </summary>
    void PlaySplit();

    /// <summary>
    /// 大ボスの登場の燃え上がりと、撃破で砕けたときの強い振動を始める。長さは止まらない時間で数える（世界が止まっている間も止まる）。
    /// </summary>
    void PlayImpact() { impactTimer_ = impactTime_; }

    /// <summary>
    /// 振動の長さを進め、そのフレームの出力を最大値で決めてコントローラーへ送る。値が変わったときだけ送る。
    /// </summary>
    void Update();

    /// <summary>
    /// 全ての振動を止める。
    /// </summary>
    void Stop();

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// コントローラーへ振動の強さを送る。前回と同じ値なら送らない。
    /// </summary>
    /// <param name="strength">左右共通の強さ（0から1）</param>
    void Apply(float strength);

private:
    // 調整値
    bool isEnabled_ = true;           // 振動を出すか
    float hitStrength_ = 0.35f;       // 弾が敵に命中したときの強さ
    float hitTime_ = 0.08f;           // 命中の振動の長さ（秒）
    float damageStrength_ = 1.0f;     // 被弾したときの強さ
    float damageTime_ = 0.35f;        // 被弾の振動の長さ（秒）
    float splitStrength_ = 0.7f;      // 弾が分裂したときの強さ
    float splitTime_ = 0.06f;         // 分裂の振動の長さ（秒）
    float splitInterval_ = 0.15f;     // 分裂の振動を次に始められるまでの最低間隔（秒）
    float impactStrength_ = 1.0f;     // 大ボスの燃え上がりと砕けたときの強さ（仮）
    float impactTime_ = 0.5f;         // 大ボスの燃え上がりと砕けたときの振動の長さ（秒。止まらない時間）（仮）

    // 状態
    float hitTimer_ = 0.0f;           // 命中の振動の残り時間（秒）
    float damageTimer_ = 0.0f;        // 被弾の振動の残り時間（秒）
    float splitTimer_ = 0.0f;         // 分裂の振動の残り時間（秒）
    float splitIntervalTimer_ = 0.0f; // 分裂の振動の最低間隔の残り時間（秒）
    float impactTimer_ = 0.0f;        // 大ボスの演出の振動の残り時間（秒。止まらない時間）
    float lastStrength_ = 0.0f;       // 最後に送った強さ

    // 参照（所有しない）
    GameEngine::InputCommand* inputCommand_ = nullptr;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
