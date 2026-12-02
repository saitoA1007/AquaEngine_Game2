#pragma once
#include "Camera.h"
#include "Vector2.h"
#include "Vector3.h"

/// <summary>
/// ワールドの位置と画面の座標（px）の変換と、画面の外かの判定。
/// 自機の弾（PlayerShotManager）と中ボスの弾（BossBulletPool）が同じ判定を使うために置く。
/// </summary>
namespace ScreenUtility {

    // 画面の大きさ（px。GameSceneがカメラを作るときの大きさと同じ）
    inline constexpr float kScreenWidth = 1280.0f;
    inline constexpr float kScreenHeight = 720.0f;

    /// <summary>
    /// ワールドの位置を画面の座標（px。左上が原点、右と下が正）へ直す。
    /// </summary>
    /// <param name="camera">描画に使うカメラ</param>
    /// <param name="worldPosition">ワールドの位置</param>
    /// <returns>画面の座標（px）</returns>
    Vector2 WorldToScreen(const GameEngine::Camera& camera, const Vector3& worldPosition);

    /// <summary>
    /// ワールドの位置が、画面の縁から余白の分だけ外側へ広げた範囲の外にあるかを調べる。
    /// </summary>
    /// <param name="camera">描画に使うカメラ</param>
    /// <param name="worldPosition">ワールドの位置</param>
    /// <param name="margin">画面の縁から広げる余白（px。正で画面の外側へ広げる）</param>
    /// <returns>範囲の外ならtrue</returns>
    bool IsOutsideScreen(const GameEngine::Camera& camera, const Vector3& worldPosition, float margin);
}
