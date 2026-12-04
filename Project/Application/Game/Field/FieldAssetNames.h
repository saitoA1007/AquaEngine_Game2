#pragma once
#include <array>
#include "Application/Game/Field/Field.h"
#include "Application/Game/Field/FieldScenery.h"

/// <summary>
/// フィールドの素材の名前（拡張子つき。モデルと画像はファイル名で取得する）。
/// ゲームとタイトルが同じフィールドを背景に使うため、GameSceneとTitleSceneの両方から読む。
/// </summary>
namespace FieldAssetNames {
    // フィールドの床の円盤（半径1。Fieldが半径を掛ける。Resources/Models/FieldCrystal）
    inline constexpr const char* kFieldDiscModelName = "fieldDisc.gltf";

    // 雪の画像（外の雪原）と、ひび割れの氷の画像（床）。Resources/Textures/Field
    inline constexpr const char* kSnowAlbedoName = "fieldSnowAlbedo.png";
    inline constexpr const char* kSnowNormalName = "fieldSnowNormal.png";
    inline constexpr const char* kIceCrackAlbedoName = "fieldIceAlbedo.png";
    inline constexpr const char* kIceCrackNormalName = "fieldIceNormal.png";

    // 境目の氷の塊のモデル名（Resources/Models/FieldCrystal）
    inline constexpr std::array<const char*, Field::kRockKinds> kRockModelNames = { "iceRockA.gltf", "iceRockB.gltf", "iceRockC.gltf" };

    // 氷の結晶のモデル名（Resources/Models/FieldCrystal）
    inline constexpr std::array<const char*, FieldScenery::kCrystalKinds> kCrystalModelNames = { "iceCrystalA.gltf", "iceCrystalB.gltf", "iceCrystalC.gltf", "iceCrystalD.gltf" };

    // 背景の空の画像
    inline constexpr const char* kSkyboxTextureName = "iceNightSky.dds";
}
