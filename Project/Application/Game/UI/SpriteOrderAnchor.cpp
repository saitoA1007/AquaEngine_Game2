#include "pch.h"
#include "SpriteOrderAnchor.h"
using namespace GameEngine;

SpriteOrderAnchor::SpriteOrderAnchor(uint32_t textureHandle) {
    // アルファ0の1x1の絵を左上に置く。Spriteのピクセルシェーダーはアルファが0の点を捨てるので、何も描かれない
    sprite_ = std::make_unique<Sprite>(Vector2{ 0.0f, 0.0f }, Vector2{ 1.0f, 1.0f }, Vector2{ 0.0f, 0.0f }, Vector4{ 1.0f, 1.0f, 1.0f, 0.0f });
    sprite_->textureHandle_ = textureHandle;

    // 位置・色・画像は変えないので、ここで一度だけ定数バッファへ反映する
    sprite_->Update();
}

void SpriteOrderAnchor::Draw() {
    // 2Dの描画キューの、絵の入れ物を文字より先に作らせる。毎フレーム空になるので、毎フレーム送る
    renderQueue_->SubmitSprite(sprite_.get());
}
