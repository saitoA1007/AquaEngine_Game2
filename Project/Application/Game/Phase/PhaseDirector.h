#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "IGameObject.h"
#include "DebugParameter.h"
#include "Application/Game/Enemy/EnemyDefinition.h"
#include "Application/Game/Phase/PhaseTable.h"
#ifdef USE_IMGUI
#include "Application/Game/Phase/PhaseTableEditor.h"
#endif

/// <summary>
/// フェーズと中ボスの出現を管理する。フェーズの始まりからbossDelay秒後に、そのフェーズの中ボスを出す通知を1回出し、
/// 中ボスが倒されたら次のフェーズへ進める。最後のフェーズの中ボス（大ボス）が倒されたらクリアの状態にする。
/// フェーズ表を持つが、EnemyManagerは知らない（GameSceneが間をつなぐ）。
/// 待ち時間はゲームの時間で数える（ゲームオーバー中は止まる）。
/// </summary>
class PhaseDirector : public GameEngine::IGameObject {
public:
    /// <summary>
    /// フェーズ表を読み込み、1フェーズ目の中ボスの待ち時間を数え始める。ファイルがない、または検証に失敗したときは例外を投げる。
    /// </summary>
    /// <param name="definitions">重みと中ボスのIDの検証と編集画面に使う敵一覧。コピーして保持する。</param>
    explicit PhaseDirector(const std::vector<EnemyDefinition>& definitions);
    ~PhaseDirector() override = default;

    /// <summary>
    /// 調整値を反映し、中ボスを待っている間はゲームの時間で待ち時間を数え、bossDelayに届いたら中ボスを出す通知を出す。
    /// </summary>
    void Update() override;

    /// <summary>
    /// フェーズ表の編集画面と、現在の状態を表示する。USE_IMGUIのときだけ動く。
    /// </summary>
    void DebugUpdate() override;

    /// <summary>
    /// 中ボスが倒されたときに呼ぶ。中ボスが出ている間だけ受け付ける。
    /// 最後のフェーズならクリアの状態にし、そうでなければ次のフェーズへ進めて、出現ルールの変更を通知し、中ボスの待ち時間を数え直す。
    /// </summary>
    void OnBossDefeated();

    /// <summary>
    /// 指定したフェーズへ飛ぶ（デバッグ用）。出ている中ボスを消す通知を出し、出現ルールの変更を通知し、中ボスの待ち時間を数え直す。
    /// </summary>
    /// <param name="phase">飛び先のフェーズ番号（1から表の行数まで）</param>
    void JumpToPhase(int32_t phase);

    /// <summary>
    /// 最後のフェーズ（大ボス）から、中ボスの待ち時間を終えた状態で始める（大ボス戦から始め直すとき）。
    /// 止めていなければ次の更新で大ボスを出す。出現ルールの変更は通知しない（GameSceneが大ボスの登場の演出の後に渡す）。
    /// </summary>
    void StartAtFinalBoss();

    /// <summary>
    /// 中ボスの待ち時間を数えるのを止める・再開する。止めている間は中ボスを出さない（開始のワンクッションの間）。
    /// </summary>
    /// <param name="isPaused">止めるならtrue</param>
    void SetPaused(bool isPaused) { isPaused_ = isPaused; }

    /// <summary>
    /// 現在のフェーズを取得する（1から）。
    /// </summary>
    int32_t GetPhase() const { return phase_; }

    /// <summary>
    /// フェーズの数（フェーズ表の行の数）を取得する。フェーズの表示の分母に使う。
    /// </summary>
    int32_t GetPhaseCount() const { return static_cast<int32_t>(table_.phases.size()); }

    /// <summary>
    /// 最後のフェーズの中ボス（大ボス）を倒して、クリアの状態になったかを返す。
    /// </summary>
    bool IsCleared() const { return isCleared_; }

    /// <summary>
    /// 現在のフェーズがボーナスかを返す。
    /// </summary>
    bool IsBonusPhase() const { return GetCurrentRow().type == PhaseType::kBonus; }

    /// <summary>
    /// 現在のフェーズがボスかを返す。
    /// </summary>
    bool IsBossPhase() const { return GetCurrentRow().type == PhaseType::kBoss; }

    /// <summary>
    /// 現在のフェーズの表の行を取得する。
    /// </summary>
    const PhaseRow& GetCurrentRow() const { return table_.phases[static_cast<size_t>(phase_ - 1)]; }

    /// <summary>
    /// 中ボスを出すときに呼ぶ関数を設定する。
    /// </summary>
    /// <param name="callback">中ボスのID（敵一覧の行）を受け取り、出せたらtrueを返す関数。出せなければ次のフレームにまた呼ぶ。
    /// 呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetBossSpawnCallback(const std::function<bool(const std::string&)>& callback) { bossSpawnCallback_ = callback; }

    /// <summary>
    /// 出ている中ボスを消すとき（デバッグの飛び先）に呼ぶ関数を設定する。
    /// </summary>
    /// <param name="callback">消す処理。呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetBossRemoveCallback(const std::function<void()>& callback) { bossRemoveCallback_ = callback; }

#ifdef USE_IMGUI
    /// <summary>
    /// 編集画面に出す、今いる敵の数を設定する。毎フレーム、GameSceneが呼ぶ。
    /// </summary>
    /// <param name="count">使用中の敵の数</param>
    void SetActiveEnemyCount(int32_t count) { activeEnemyCount_ = count; }
#endif

    /// <summary>
    /// 現在のフェーズの出現ルールが変わったとき（編集画面の反映、デバッグの飛び先、中ボスを倒して進んだとき）に呼ぶ関数を設定する。
    /// </summary>
    /// <param name="callback">変更を受け取る関数。呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetRuleChangedCallback(const std::function<void()>& callback) { ruleChangedCallback_ = callback; }

private:
    // 中ボスの状態
    enum class BossState {
        kWaiting,  // フェーズの始まりから、中ボスが出るのを待っている
        kAppeared, // 中ボスが出ている
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 中ボスを待つ状態にし、待ち時間を0から数え直す。
    /// </summary>
    void StartBossWait();

    /// <summary>
    /// 出現ルールの変更を通知する。
    /// </summary>
    void NotifyRuleChanged();

#ifdef USE_IMGUI
    /// <summary>
    /// 編集画面に出す、中ボスの状態の文を作る。
    /// </summary>
    std::string MakeBossStatusText() const;
#endif

private:
    // 調整値
    float bossDelay_ = 3.0f;            // フェーズの始まりから中ボスが出るまで（秒。全フェーズ共通）

    // 状態
    PhaseTable table_;                  // 読み込んだフェーズ表（編集画面で反映すると差し替わる）
    int32_t phase_ = 1;                 // 現在のフェーズ（1から）
    BossState bossState_ = BossState::kWaiting;
    float bossTimer_ = 0.0f;            // 中ボスを待ち始めてからの時間（秒。ゲームの時間）
    bool isCleared_ = false;            // 最後のフェーズの中ボスを倒したか
    bool isPaused_ = false;             // 中ボスの待ち時間を数えるのを止めているか

    // 通知先（所有しない）
    std::function<bool(const std::string&)> bossSpawnCallback_;
    std::function<void()> bossRemoveCallback_;
    std::function<void()> ruleChangedCallback_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;

#ifdef USE_IMGUI
    // フェーズ表の編集画面
    std::unique_ptr<PhaseTableEditor> editor_;
    int32_t activeEnemyCount_ = 0;      // 編集画面に出す今いる敵の数
#endif
};
