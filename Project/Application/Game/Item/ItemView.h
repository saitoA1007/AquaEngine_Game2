#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include "Camera.h"
#include "DebugParameter.h"
#include "FontManager.h"
#include "Model.h"
#include "ModelComponent.h"
#include "RenderQueue.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/UI/OutlinedText.h"

// アイテムの種類
enum class ItemType {
    kShotCount, // 弾+1（1回に撃つ弾の数が増える）
    kCooldown,  // CT-（撃つクールタイムが減る）
};

/// <summary>
/// アイテムの見た目。文字（「弾+1」「CT-」）と、その足元でゆっくり回る小さな正八面体を描く。
/// 表示は枠の数だけ事前に作って使い回す。落ちる・取る・消えるのルールは知らない。
/// </summary>
class ItemView {
public:
    // 事前に作る表示の枠の数（同時に置けるアイテムの上限）
    static constexpr size_t kSlotCount = 32;

public:
    /// <summary>
    /// 表示を枠の数だけ作り、調整値を登録する。モデルやフォントが足りなければ例外を投げる。
    /// </summary>
    /// <param name="camera">文字の画面位置を求めるカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="fontManager">フォント取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="gemModel">正八面体のモデル（hpCore.gltf）。管理クラスが所有する。</param>
    ItemView(const GameEngine::Camera* camera, GameEngine::FontManager* fontManager, GameEngine::Model* gemModel);
    ~ItemView() = default;

    /// <summary>
    /// 調整値を反映し、正八面体の回転を進める。
    /// </summary>
    /// <param name="deltaTime">ゲームの経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// アイテム1個分の正八面体と文字を描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    /// <param name="slotIndex">使う表示の枠の番号（kSlotCount未満）</param>
    /// <param name="type">アイテムの種類</param>
    /// <param name="position">床の上の位置（xがワールドのX、yがワールドのZ）</param>
    void Draw(GameEngine::RenderQueue* renderQueue, size_t slotIndex, ItemType type, const Vector2& position);

    /// <summary>
    /// 文字を描くかを設定する。幕が閉じる間は文字が幕の上に出るため、GameSceneが消す。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetLabelVisible(bool isVisible) { isLabelVisible_ = isVisible; }

private:
    // 表示の枠1つ
    struct Slot {
        std::unique_ptr<GameEngine::ModelComponent> gem; // 正八面体
        std::unique_ptr<OutlinedText> label;             // 文字
        ItemType labelType = ItemType::kShotCount;       // 今の文字の種類
    };

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 表示の枠を作る。
    /// </summary>
    /// <param name="font">文字のフォント</param>
    /// <param name="gemModel">正八面体のモデル</param>
    void CreateSlots(const GameEngine::Font* font, GameEngine::Model* gemModel);

    /// <summary>
    /// 正八面体の位置・大きさ・回転・色を決めて登録する。
    /// </summary>
    void DrawGem(GameEngine::RenderQueue* renderQueue, Slot& slot, ItemType type, const Vector2& position);

    /// <summary>
    /// 文字の画面位置を求めて登録する。カメラの描画範囲の外（後ろ側）なら描かない。
    /// </summary>
    void DrawLabel(GameEngine::RenderQueue* renderQueue, Slot& slot, ItemType type, const Vector2& position);

    /// <summary>
    /// 種類に対応する文字列を返す。
    /// </summary>
    static const char* GetLabelText(ItemType type);

private:
    // 調整値（正八面体）
    float gemScale_ = 0.35f;     // 大きさ（モデルへ掛ける倍率）（仮）
    float gemHeight_ = 0.5f;     // 中心の高さ（仮）
    float gemSpinSpeed_ = 1.5f;  // Y軸まわりに回る速さ（ラジアン/秒）（仮）
    Vector4 shotCountColor_ = { 0.95f, 0.97f, 1.0f, 1.0f }; // 弾+1の色（白に近い水色。仮）
    Vector4 cooldownColor_ = { 0.3f, 0.6f, 0.9f, 1.0f };    // CT-の色（濃い水色。仮）

    // 調整値（文字）
    float textSize_ = 30.0f;     // 文字の大きさ（px）（仮）
    float textHeight_ = 1.1f;    // 文字の下端を置く高さ（ワールド座標）（仮）
    Vector4 textColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };          // 文字の色
    Vector4 textOutlineColor_ = { 0.05f, 0.08f, 0.2f, 1.0f }; // 縁の色（暗い紺色）

    // 定数
    static constexpr uint32_t kLabelMaxLength = 4;  // 文字の最大文字数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr float kTwoPi = 6.2831853f;     // 回転角を巻き戻す周期（ラジアン）
    inline static const char* kFontName = "源直ゴシック EMG 2 - Medium"; // フォントの登録名
    inline static const char* kShotCountText = "弾+1";
    inline static const char* kCooldownText = "CT-";

    // 状態
    float spinAngle_ = 0.0f;     // 正八面体の回転角（全部で共通。ラジアン）
    bool isLabelVisible_ = true; // 文字を描くか（幕が閉じる間は消す）
    std::array<Slot, kSlotCount> slots_;

    // 参照（所有しない）
    const GameEngine::Camera* camera_ = nullptr;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
