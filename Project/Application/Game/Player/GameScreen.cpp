#include "pch.h"
#include "GameScreen.h"
#ifdef USE_IMGUI
#include "Externals/imgui/imgui.h"
#include "Externals/imgui/imgui_internal.h"
#endif

namespace {
#ifdef USE_IMGUI
    // ウィンドウ上でゲーム画像が表示されている矩形（クライアント座標）
    struct ImageRect {
        Vector2 position = { 0.0f, 0.0f }; // 左上
        Vector2 size = { 0.0f, 0.0f };     // 横と縦の大きさ
    };

    /// <summary>
    /// エディタ内のゲーム画像の矩形を求める。EngineSource/Editor/Windows/SceneWIndow.cppのDraw()の並べ方を写したもの。
    /// エンジン側でゲーム画面の位置と大きさを取得するAPIができたら置き換える。
    /// </summary>
    /// <returns>「GameScene」ウィンドウが閉じている・畳まれている・タブの裏にある、または大きさが0なら値なし</returns>
    std::optional<ImageRect> FindEditorImageRect() {
        // Beginで入ると閉じたウィンドウを作り直してしまうため、このフレームに描かれた状態を読むだけにする
        const ImGuiWindow* window = ImGui::FindWindowByName("GameScene");
        if (window == nullptr || !window->Active || window->SkipItems) {
            return std::nullopt;
        }

        // エンジンが画像を置く前の、内容領域の左上と大きさ
        Vector2 areaPosition = { window->DC.CursorStartPos.x, window->DC.CursorStartPos.y };
        Vector2 areaSize = { window->ContentRegionRect.Max.x - areaPosition.x, window->ContentRegionRect.Max.y - areaPosition.y };
        if (areaSize.x <= 0.0f || areaSize.y <= 0.0f) {
            return std::nullopt;
        }

        // 16:9を保つ。横長なら高さに、縦長なら幅に合わせる
        const float kTargetAspect = GameScreen::kWidth / GameScreen::kHeight;
        ImageRect rect;
        rect.size = areaSize;
        if (areaSize.x / areaSize.y > kTargetAspect) {
            rect.size.x = areaSize.y * kTargetAspect;
        } else {
            rect.size.y = areaSize.x / kTargetAspect;
        }

        // 左右は中央、上下は上詰め
        rect.position = { areaPosition.x + (areaSize.x - rect.size.x) * 0.5f, areaPosition.y };
        return rect;
    }
#endif
}

std::optional<Vector2> GameScreen::FromWindowPosition(const Vector2& windowPosition) {
#ifdef USE_IMGUI
    std::optional<ImageRect> rect = FindEditorImageRect();
    if (!rect) {
        return std::nullopt;
    }

    // 画像の左上からの割合を、ゲーム画面の大きさへ広げる
    return Vector2{
        (windowPosition.x - rect->position.x) / rect->size.x * kWidth,
        (windowPosition.y - rect->position.y) / rect->size.y * kHeight };
#else
    // エディタがない構成は、クライアント領域がそのままゲーム画面
    return windowPosition;
#endif
}

bool GameScreen::Contains(const Vector2& screenPosition) {
    return screenPosition.x >= 0.0f && screenPosition.x < kWidth && screenPosition.y >= 0.0f && screenPosition.y < kHeight;
}
