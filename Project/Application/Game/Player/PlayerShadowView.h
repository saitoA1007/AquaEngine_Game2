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
/// 自機の丸影の見た目。当たり判定の円を、地面のすぐ上に「暗い紺の円」と「水色の加算の輪」の2枚の板で描く。
/// 位置と半径はPlayerから渡され、描くかどうかもPlayerが決める。
/// </summary>
class PlayerShadowView {
public:
    /// <summary>
    /// 円と輪の板を1枚ずつ用意し、調整値を登録する。モデルがなければ例外を投げる。
    /// </summary>
    /// <param name="plateModel">XZ平面の板のモデル（planeXZ.obj。半径1）。管理クラスが所有する。</param>
    /// <param name="discTextureHandle">塗りつぶしの円の画像（白。縁の1〜2pxだけなめらか）</param>
    /// <param name="ringTextureHandle">外周に沿った細い輪の画像（白。外周は円と同じ位置）</param>
    PlayerShadowView(GameEngine::Model* plateModel, uint32_t discTextureHandle, uint32_t ringTextureHandle);

    /// <summary>
    /// 調整値に変更があれば反映する。
    /// </summary>
    void ApplyDebugParameters();

    /// <summary>
    /// 円と輪を描画キューへ登録する。高さは調整値で決め、渡された位置のXZの真下に置く。
    /// </summary>
    /// <param name="renderQueue">登録先</param>
    /// <param name="position">自機の位置（XZを使う）</param>
    /// <param name="radius">当たり判定の半径（ワールド単位）。円と輪の外周の半径になる</param>
    void Draw(GameEngine::RenderQueue* renderQueue, const Vector3& position, float radius);

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 板1枚を、地面と平行に半径と位置を合わせて書き込む。
    /// </summary>
    /// <param name="transforms">書き込む先（1枚分）</param>
    /// <param name="position">中心の位置</param>
    /// <param name="radius">半径（ワールド単位）</param>
    /// <param name="color">掛ける色（アルファ込み）</param>
    static void WritePlate(GameEngine::WorldTransforms& transforms, const Vector3& position, float radius, const Vector4& color);

private:
    // 調整値
    Vector4 discColor_ = { 0.02f, 0.04f, 0.10f, 0.6f }; // 暗い円の色（暗い紺。アルファで濃さを決める）（仮）
    Vector4 ringColor_ = { 0.4f, 0.8f, 1.0f, 0.8f };    // 輪の色（水色。加算なのでアルファは濃さ）（仮）
    float height_ = 0.02f;                              // 円と輪を描く高さ（地面のすぐ上）（仮）

    // 定数
    static constexpr float kMinRadius = 0.001f; // 半径が0以下でも行列が潰れないようにする最小値
    inline static const char* kDebugName = "PlayerShadow";
    inline static const char* kPassName = "WBOITAccumulatePass";

    // 参照（所有しない）
    GameEngine::Model* plateModel_ = nullptr;

    // 描画（画像が違うため、円と輪で別々に持つ）
    GameEngine::WorldTransforms discTransforms_;
    GameEngine::WorldTransforms ringTransforms_;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
