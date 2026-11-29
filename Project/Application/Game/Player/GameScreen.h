#pragma once
#include <optional>
#include "Vector2.h"

/// <summary>
/// ゲーム画面（1280x720）の座標と、ウィンドウ上のマウスの位置の対応。
/// </summary>
namespace GameScreen {

    // ゲーム画面の大きさ（GameCameraの生成と同じ）
    inline constexpr float kWidth = 1280.0f;
    inline constexpr float kHeight = 720.0f;

    /// <summary>
    /// ウィンドウのクライアント座標を、ゲーム画面の座標（左上が原点）へ直す。
    /// エディタがある構成（USE_IMGUI）では「GameScene」ウィンドウ内のゲーム画像を基準にする。それ以外はそのまま返す。
    /// ゲーム画面の更新中（エディタがウィンドウを並べた後）に呼ぶ。
    /// </summary>
    /// <param name="windowPosition">ウィンドウのクライアント座標</param>
    /// <returns>ゲーム画面の座標。画面の外の位置は範囲外の値になる。ゲーム画面が表示されていなければ値なし</returns>
    std::optional<Vector2> FromWindowPosition(const Vector2& windowPosition);

    /// <summary>
    /// ゲーム画面の座標が、画面の中にあるかを返す。
    /// </summary>
    /// <param name="screenPosition">ゲーム画面の座標</param>
    bool Contains(const Vector2& screenPosition);
}
