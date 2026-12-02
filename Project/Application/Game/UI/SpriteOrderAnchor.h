#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "Sprite.h"

/// <summary>
/// 2Dの「絵→文字」の描画順を毎フレーム同じにするための、見えない絵。
/// エンジンの2Dの描画キューは、そのフレームで最初に届いた種類（絵か文字か）から描くことがある。
/// ほかのどの部品よりも先に作り、透明な絵を最初に送ることで、絵を先・文字を後に固定する。
/// </summary>
class SpriteOrderAnchor : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 透明な小さい絵を作る。
    /// </summary>
    /// <param name="textureHandle">貼る画像のハンドル（白い画像。透明なので見た目には出ない）</param>
    explicit SpriteOrderAnchor(uint32_t textureHandle);
    ~SpriteOrderAnchor() override = default;

    /// <summary>
    /// 透明な絵を、毎フレーム描画キューへ登録する。
    /// </summary>
    void Draw() override;

private:
    std::unique_ptr<GameEngine::Sprite> sprite_;  // アルファ0の絵。描画で捨てられ、UIのパスに何も残らない
};
