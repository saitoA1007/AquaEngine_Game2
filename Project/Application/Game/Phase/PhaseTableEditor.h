#pragma once
#ifdef USE_IMGUI
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "Application/Game/Enemy/EnemyDefinition.h"
#include "Application/Game/Phase/PhaseTable.h"

/// <summary>
/// フェーズ表を表示・編集・保存するImGui画面。USE_IMGUIのときだけ存在する。
/// 全フェーズを1つの表で編集する。編集は読み込み済みの表とは別の写しに対して行い、
/// Apply、Save、Reloadのときに通知で現在の表へ反映する。
/// </summary>
class PhaseTableEditor {
public:
    /// <summary>
    /// 保存先のJSONから編集用の写しを読み込む。
    /// </summary>
    /// <param name="filePath">フェーズ表のJSON</param>
    /// <param name="definitions">重みを並べる敵一覧と、検証に使う。コピーして保持する。</param>
    PhaseTableEditor(const std::string& filePath, const std::vector<EnemyDefinition>& definitions);

    /// <summary>
    /// 表を現在のゲームへ反映するときに呼ぶ関数を設定する。Apply、Save、Reloadが成功すると呼ぶ。
    /// </summary>
    /// <param name="callback">反映する表を受け取る関数。呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetApplyCallback(const std::function<void(const PhaseTable&)>& callback) { applyCallback_ = callback; }

    /// <summary>
    /// 指定したフェーズへ飛ぶボタンを押したときに呼ぶ関数を設定する。
    /// </summary>
    /// <param name="callback">フェーズ番号（1から）を受け取る関数。呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetJumpCallback(const std::function<void(int32_t)>& callback) { jumpCallback_ = callback; }

    /// <summary>
    /// 編集画面を描画する。現在の状態と目安の数字の表示、全フェーズの編集、反映、保存、読み直し、飛び先の指定ができる。
    /// </summary>
    /// <param name="phase">現在のフェーズ</param>
    /// <param name="activeEnemyCount">今いる敵の数</param>
    /// <param name="bossStatus">中ボスの状態の文（待ち中・出現中）</param>
    void Draw(int32_t phase, int32_t activeEnemyCount, const std::string& bossStatus);

private:
    /// <summary>
    /// 現在のフェーズ、中ボスの状態、今いる敵の数を表示する。
    /// </summary>
    void DrawSummary(int32_t phase, int32_t activeEnemyCount, const std::string& bossStatus) const;

    /// <summary>
    /// Apply、Save、Reloadのボタンと、結果の文を表示する。
    /// </summary>
    void DrawButtons();

    /// <summary>
    /// 全フェーズを1つの表で表示して編集する。
    /// </summary>
    /// <param name="currentPhase">目立たせる現在のフェーズ</param>
    void DrawTable(int32_t currentPhase);

    /// <summary>
    /// 表の列と見出しの行を作る。
    /// </summary>
    void SetUpColumns() const;

    /// <summary>
    /// 表の1行を表示して編集する。
    /// </summary>
    /// <param name="phase">行のフェーズ番号（1から）</param>
    /// <param name="isCurrent">現在のフェーズの行か</param>
    void DrawRow(int32_t phase, bool isCurrent);

    /// <summary>
    /// フェーズの種類を選ぶ。
    /// </summary>
    /// <param name="type">編集する種類</param>
    void DrawTypeCombo(PhaseType& type) const;

    /// <summary>
    /// 中ボスを、敵一覧の種類がBoss…の行から選ぶ。
    /// </summary>
    /// <param name="bossId">編集する中ボスのID</param>
    void DrawBossCombo(std::string& bossId) const;

    /// <summary>
    /// 検証して、保存せずに反映する。結果をmessage_へ入れる。
    /// </summary>
    void Apply();

    /// <summary>
    /// 検証して保存し、反映する。結果をmessage_へ入れる。
    /// </summary>
    void Save();

    /// <summary>
    /// ファイルから読み直して反映する。結果をmessage_へ入れる。
    /// </summary>
    void Reload();

    /// <summary>
    /// 編集中の写しを通知先へ渡す。
    /// </summary>
    void NotifyApply() const;

private:
    std::string filePath_;                          // 保存先
    std::vector<EnemyDefinition> definitions_;      // 敵一覧の写し
    PhaseTable editing_;                            // 編集中の写し
    std::string message_;                           // 画面に出す結果の文
    std::function<void(const PhaseTable&)> applyCallback_; // 反映の通知先
    std::function<void(int32_t)> jumpCallback_;     // フェーズ移動の通知先
};
#endif
