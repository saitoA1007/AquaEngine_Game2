#pragma once
#include <cstdint>

/// <summary>
/// 大ボス戦から始め直すための記録（C10）。大ボス戦に着いたかと、そのときの自機のアイテムの数、次のGameSceneを大ボス戦から始めるかを持つ。
/// エンジンはシーンを作り直すとオブジェクトを全て消すため、staticのメンバで持ち、ゲームを起動している間は残る。
/// 残る値を増やすと前のゲームの状態が混ざるので、持つのはこの4つだけにする。
/// </summary>
class BossRetryRecord {
public:
    BossRetryRecord() = delete;

    /// <summary>
    /// 大ボス戦に着いたことと、そのときのアイテムの数を覚える。大ボスが出た瞬間にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="shotCountItems">取った「弾+1」の数</param>
    /// <param name="cooldownItems">取った「CT-」の数</param>
    static void RecordArrival(int32_t shotCountItems, int32_t cooldownItems);

    /// <summary>
    /// 大ボス戦に着いたかを返す。ゲームオーバーの画面に「ボス戦から」を出すかの判定に使う。
    /// </summary>
    static bool HasArrived() { return hasArrived_; }

    /// <summary>
    /// 次に作るGameSceneを大ボス戦から始めるよう頼む。「ボス戦から」を選んだときに呼ぶ。
    /// </summary>
    static void RequestRetry() { isRetryRequested_ = true; }

    /// <summary>
    /// 大ボス戦から始めるよう頼まれているかを返し、頼みを取り下げる（1回の頼みで始め直すのは1回だけ）。
    /// </summary>
    /// <returns>頼まれていて、大ボス戦に着いた記録があればtrue</returns>
    static bool ConsumeRetryRequest();

    /// <summary>
    /// 覚えた記録と頼みを全て消す。最初から始めるとき、タイトルへ戻るときに呼ぶ。
    /// </summary>
    static void Clear();

    /// <summary>
    /// 大ボス戦に着いた時の「弾+1」の数を返す。
    /// </summary>
    static int32_t GetShotCountItems() { return shotCountItems_; }

    /// <summary>
    /// 大ボス戦に着いた時の「CT-」の数を返す。
    /// </summary>
    static int32_t GetCooldownItems() { return cooldownItems_; }

private:
    // 状態（シーンをまたいで残す）
    inline static bool hasArrived_ = false;       // 大ボス戦に着いたか
    inline static bool isRetryRequested_ = false; // 次のGameSceneを大ボス戦から始めるか
    inline static int32_t shotCountItems_ = 0;    // 着いた時の「弾+1」の数
    inline static int32_t cooldownItems_ = 0;     // 着いた時の「CT-」の数
};
