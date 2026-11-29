#pragma once
#include <cstdint>
#include <memory>
#include "Model.h"
#include "RenderQueue.h"
#include "WorldTransforms.h"
#include "DebugParameter.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 照準マークの見た目。指定の地点に、地面と平行な加算の板を1枚描く（仮の見た目）。
/// どこに置くか、描くかどうかはPlayerが決める。
/// </summary>
class AimMarkerView {
public:
    /// <summary>
    /// 板1枚分のインスタンス領域を作り、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">XZ平面の板のモデル（planeXZ.obj）。管理クラスが所有する。</param>
    /// <param name="textureHandle">マークの丸い絵のテクスチャ</param>
    AimMarkerView(GameEngine::Model* plateModel, uint32_t textureHandle);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// 照準マークを描画キューへ登録する。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    /// <param name="position">マークの中心</param>
    void Draw(GameEngine::RenderQueue* renderQueue, const Vector3& position);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

private:
    // 調整値
    Vector4 color_ = { 0.5f, 0.85f, 1.0f, 0.8f }; // 色（氷の水色。仮）
    float size_ = 0.6f;                           // 直径（ワールド単位。仮）

    // 定数
    inline static const char* kDebugName = "AimMarker";
    inline static const char* kAddPassName = "WBOITAccumulatePass";

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;

    // 描画
    GameEngine::WorldTransforms transforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
