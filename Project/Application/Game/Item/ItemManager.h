#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include "IGameObject.h"
#include "Camera.h"
#include "DebugParameter.h"
#include "FontManager.h"
#include "Model.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Application/Game/Item/ItemView.h"
#include "Application/Game/Player/Player.h"

/// <summary>
/// アイテム。撃破で一定確率で落とし、寿命を進め、近くの自機へ寄せ、触れたらプレイヤーへ伝える。
/// 見た目はItemViewが描く。時間はゲームの時間で進める。シーンを作り直すと、乱数も最初からになる。
/// </summary>
class ItemManager : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 見た目を作り、調整値を登録する。
    /// </summary>
    /// <param name="player">取ったことを伝える相手。GameObjectManagerが所有し、シーン終了まで有効。</param>
    /// <param name="camera">文字の画面位置を求めるカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="gemModel">正八面体のモデル（hpCore.gltf）。管理クラスが所有する。</param>
    ItemManager(Player* player, const GameEngine::Camera* camera, GameEngine::FontManager* fontManager, GameEngine::Model* gemModel);
    ~ItemManager() override = default;

    /// <summary>
    /// 寿命と吸い寄せを進め、自機に触れたアイテムを取る。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 置いてあるアイテムを描く。消える前は点滅する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 敵を倒した位置を伝える。確率に当たり、置ける数と種類に空きがあれば1個落とす。
    /// </summary>
    /// <param name="position">撃破した位置（XZを使う）</param>
    void TryDrop(const Vector3& position);

    /// <summary>
    /// アイテムの文字を描くかを設定する。幕が閉じる間は文字が幕の上に出るため、GameSceneが消す。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetLabelVisible(bool isVisible) { view_.SetLabelVisible(isVisible); }

    /// <summary>
    /// アイテムを取るたびに呼ぶ関数を設定する（効果が上限で出ないときも呼ぶ）。
    /// </summary>
    /// <param name="callback">呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetPickupCallback(const std::function<void()>& callback) { pickupCallback_ = callback; }

private:
    // 置いてあるアイテム1個
    struct Item {
        bool isActive = false;
        ItemType type = ItemType::kShotCount;
        Vector2 position = { 0.0f, 0.0f }; // xがワールドのX、yがワールドのZ
        float age = 0.0f;                  // 落ちてからの時間（秒）
    };

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// まだ上限に達していない種類から、等確率で1つ選ぶ。
    /// </summary>
    /// <param name="type">選んだ種類の書き込み先</param>
    /// <returns>どの種類も上限ならfalse</returns>
    bool ChooseType(ItemType& type);

    /// <summary>
    /// 空きの枠を返す。置いてある数が上限に達していればnullptr。
    /// </summary>
    Item* FindFreeItem();

    /// <summary>
    /// アイテム1個の時間を進め、吸い寄せて、触れていれば取る。
    /// </summary>
    void UpdateItem(Item& item, float deltaTime);

    /// <summary>
    /// 吸い寄せの範囲に入っていれば、自機へ近づける。
    /// </summary>
    void AttractToPlayer(Item& item, float deltaTime);

    /// <summary>
    /// 取ったアイテムの効果をプレイヤーへ伝える。上限なら効果はない（Playerが判定する）。
    /// </summary>
    void ApplyToPlayer(ItemType type);

    /// <summary>
    /// アイテムから自機への向きと距離（XZ平面）を返す。
    /// </summary>
    Vector2 GetOffsetToPlayer(const Item& item) const;

    /// <summary>
    /// 点滅で今のフレームに描くかを返す。
    /// </summary>
    bool IsVisibleItem(const Item& item) const;

private:
    // 調整値（落ち方と寿命）
    float dropChance_ = 0.05f;       // 撃破1回で落とす確率（0〜1）
    int32_t maxItemsOnField_ = 10;   // 同時に置ける数（上限はItemView::kSlotCount）
    float lifeTime_ = 8.0f;          // 消えるまでの時間（秒）
    float blinkTime_ = 2.0f;         // 消える前に点滅する時間（秒）
    float blinkInterval_ = 0.15f;    // 点滅の間隔（秒）。この間隔ごとに描く・描かないを切り替える（仮）

    // 調整値（取り方）
    float pickupRadius_ = 0.6f;      // 自機の半径にこの距離を足した範囲で取る（仮）
    float attractRadius_ = 3.0f;     // 自機へ寄り始める距離（仮）
    float attractSpeed_ = 12.0f;     // 自機へ寄る速さ（ワールド単位/秒。自機の移動より速くする）（仮）

    // 定数
    static constexpr uint32_t kRandomSeed = 20261201; // 落とす判定と種類の乱数のシード（固定）

    // 状態
    std::array<Item, ItemView::kSlotCount> items_;    // 添字はItemViewの枠の番号と同じ
    std::mt19937 random_{ kRandomSeed };

    // 参照（所有しない）
    Player* player_ = nullptr;
    std::function<void()> pickupCallback_; // 取ったことの通知先（GameSceneが設定する）

    // 描画
    ItemView view_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
