#include "pch.h"
#include "ScreenUtility.h"
#include "Matrix4x4.h"

Vector2 ScreenUtility::WorldToScreen(const GameEngine::Camera& camera, const Vector3& worldPosition) {
    // ビュー・射影の行列で正規化デバイス座標（-1〜1、上が正）へ直し、画面の座標（px、下が正）へ広げる
    Vector3 ndc = Matrix4x4::Transform(worldPosition, camera.GetVPMatrix());
    return { (ndc.x * 0.5f + 0.5f) * kScreenWidth, (1.0f - (ndc.y * 0.5f + 0.5f)) * kScreenHeight };
}

bool ScreenUtility::IsOutsideScreen(const GameEngine::Camera& camera, const Vector3& worldPosition, float margin) {
    Vector2 screen = WorldToScreen(camera, worldPosition);

    // 余白の分だけ画面の外側へ広げた範囲の外なら、画面の外とする
    if (screen.x < -margin || screen.x > kScreenWidth + margin) {
        return true;
    }
    if (screen.y < -margin || screen.y > kScreenHeight + margin) {
        return true;
    }
    return false;
}
