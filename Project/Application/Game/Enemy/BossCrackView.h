#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "Model.h"
#include "Camera.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 大ボスの撃破の演出の「光る割れ目の板」（C9）。凍った大ボスの手前に、カメラへ向けた板（ビルボード）を重ね、割れ目の画像を貼る。
/// ひびの回ごとに板を大きくして割れ目を広げ、広がった瞬間だけ明るく光らせる。加算で描く。
/// 板はXZ平面のモデル（planeXZ.obj）を、カメラの向きから作った行列でカメラへ向ける。時間は止まらない時間で進める。
/// 出す・隠すはGameSceneが決める。GameObjectManagerが所有する。
/// </summary>
class BossCrackView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 板1枚分のインスタンス領域を作り、調整値を登録する。モデルかカメラがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">XZ平面の板のモデル（planeXZ.obj）。管理クラスが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="textureHandle">割れ目の画像（BossFinaleCrack.png。白一色で形はアルファ）のハンドル</param>
    /// <param name="camera">板を向けるカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    BossCrackView(GameEngine::Model* plateModel, uint32_t textureHandle, const GameEngine::Camera* camera);
    ~BossCrackView() override = default;

    /// <summary>
    /// 調整値の反映と、広がった瞬間の光を止まらない時間で弱める。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 出している間、板を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 割れ目を広げる（初めてなら出す）。回が進むほど板が大きくなり、広がった瞬間に明るく光る。
    /// </summary>
    /// <param name="center">大ボスの体の中心の位置</param>
    /// <param name="shellRadius">大ボスの氷の殻の半径（板の大きさと、手前へ出す量の基準）</param>
    /// <param name="crackCount">何回目のひびか（1から）</param>
    /// <param name="maxCrackCount">ひびの回数の最大（最後の回で板が一番大きくなる）</param>
    void Show(const Vector3& center, float shellRadius, int32_t crackCount, int32_t maxCrackCount);

    /// <summary>
    /// 板を隠す（大ボスが砕けたとき）。
    /// </summary>
    void Hide() { isVisible_ = false; }

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    Vector4 color_ = { 0.65f, 0.95f, 1.0f, 0.9f }; // 割れ目の色（白に近い水色。加算で重ねる）（仮）
    float startSize_ = 0.7f;      // 1回目の板の半径（殻の半径に対する倍率）（仮）
    float endSize_ = 1.5f;        // 最後の回の板の半径（殻の半径に対する倍率）（仮）
    float frontOffset_ = 1.05f;   // 板を体の中心からカメラへ出す量（殻の半径に対する倍率。殻の手前に出す）（仮）
    float pulseBoost_ = 1.5f;     // 広がった瞬間に色を明るくする倍率の上乗せ（1.5で2.5倍から1へ戻る）（仮）
    float pulseTime_ = 0.25f;     // 広がった瞬間の光が弱まり切るまでの時間（秒。止まらない時間）（仮）

    // 定数
    inline static const char* kDebugName = "BossCrackView";
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 光の板を加算で描くパス

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;
    const GameEngine::Camera* camera_ = nullptr;

    // 状態
    bool isVisible_ = false;                   // 板を出しているか
    Vector3 center_ = { 0.0f, 0.0f, 0.0f };    // 大ボスの体の中心
    float shellRadius_ = 1.0f;                 // 大ボスの氷の殻の半径
    float sizeRatio_ = 0.0f;                   // 今の回の板の半径（殻の半径に対する倍率）
    float pulseTimer_ = 0.0f;                  // 広がった瞬間の光の残り時間（秒）

    // 描画
    GameEngine::WorldTransforms transforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
