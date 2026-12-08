#include "pch.h"
#include "ItemManager.h"
#include "FPSCounter.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
using namespace GameEngine;

ItemManager::ItemManager(Player* player, const Camera* camera, FontManager* fontManager, Model* gemModel)
    : player_(player), view_(camera, fontManager, gemModel) {
    if (player_ == nullptr) {
        throw std::runtime_error("ItemManager: player is null");
    }

    RegisterDebugParameters();
}

void ItemManager::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("ItemManager");

    // 落ち方と寿命
    const std::string kDropGroup = "Drop";
    debugParam_->Register("dropChance", dropChance_, 0, kDropGroup);
    debugParam_->Register("maxItemsOnField", maxItemsOnField_, 1, kDropGroup);
    debugParam_->Register("lifeTime", lifeTime_, 2, kDropGroup);
    debugParam_->Register("blinkTime", blinkTime_, 3, kDropGroup);
    debugParam_->Register("blinkInterval", blinkInterval_, 4, kDropGroup);

    // 取り方
    const std::string kPickupGroup = "Pickup";
    debugParam_->Register("pickupRadius", pickupRadius_, 0, kPickupGroup);
    debugParam_->Register("attractRadius", attractRadius_, 1, kPickupGroup);
    debugParam_->Register("attractSpeed", attractSpeed_, 2, kPickupGroup);

    debugParam_->Apply();
}

void ItemManager::TryDrop(const Vector3& position) {
    // 撃破のたびに確率で判定する
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    if (chance(random_) >= dropChance_) {
        return;
    }

    // 置ける枠がなければ落とさない
    Item* item = FindFreeItem();
    if (item == nullptr) {
        return;
    }

    ItemType type = ItemType::kShotCount;
    if (!ChooseType(type)) {
        return;
    }

    item->isActive = true;
    item->type = type;
    item->position = { position.x, position.z };
    item->age = 0.0f;
}

bool ItemManager::ChooseType(ItemType& type) {
    // 上限に達していない種類だけを候補にする
    std::array<ItemType, 2> candidates = {};
    size_t count = 0;
    if (!player_->IsShotCountMaxed()) {
        candidates[count++] = ItemType::kShotCount;
    }
    if (!player_->IsCooldownMinimized()) {
        candidates[count++] = ItemType::kCooldown;
    }
    if (count == 0) {
        return false;
    }

    std::uniform_int_distribution<size_t> distribution(0, count - 1);
    type = candidates[distribution(random_)];
    return true;
}

ItemManager::Item* ItemManager::FindFreeItem() {
    int32_t activeCount = 0;
    Item* freeItem = nullptr;
    for (Item& item : items_) {
        if (item.isActive) {
            ++activeCount;
        } else if (freeItem == nullptr) {
            freeItem = &item;
        }
    }

    // 置いてある数が上限なら、枠が空いていても使わない
    return (activeCount < maxItemsOnField_) ? freeItem : nullptr;
}

void ItemManager::Update() {
    debugParam_->ApplyIfDirty();

    float deltaTime = FpsCounter::GetGameDeltaTime();
    view_.Update(deltaTime);

    // ゲームが止まっている間は、寿命も取る判定も進めない
    if (deltaTime <= 0.0f) {
        return;
    }

    for (Item& item : items_) {
        if (item.isActive) {
            UpdateItem(item, deltaTime);
        }
    }
}

void ItemManager::UpdateItem(Item& item, float deltaTime) {
    item.age += deltaTime;
    if (item.age >= lifeTime_) {
        item.isActive = false;
        return;
    }

    AttractToPlayer(item, deltaTime);

    // 自機に触れたら取る
    if (GetOffsetToPlayer(item).Length() > player_->GetRadius() + pickupRadius_) {
        return;
    }
    ApplyToPlayer(item.type);
    item.isActive = false;
    if (pickupCallback_) {
        pickupCallback_();
    }
}

void ItemManager::AttractToPlayer(Item& item, float deltaTime) {
    Vector2 offset = GetOffsetToPlayer(item);
    float distance = offset.Length();
    if (distance > attractRadius_ || distance <= 0.0f) {
        return;
    }

    // 行き過ぎないよう、進む距離は自機までの距離を上限にする
    float step = (std::min)(attractSpeed_ * deltaTime, distance);
    item.position.x += offset.x / distance * step;
    item.position.y += offset.y / distance * step;
}

Vector2 ItemManager::GetOffsetToPlayer(const Item& item) const {
    const Vector3& playerPosition = player_->GetPosition();
    return { playerPosition.x - item.position.x, playerPosition.z - item.position.y };
}

void ItemManager::ApplyToPlayer(ItemType type) {
    if (type == ItemType::kShotCount) {
        player_->AddShotCountItem();
        return;
    }
    player_->AddCooldownItem();
}

bool ItemManager::IsVisibleItem(const Item& item) const {
    // 点滅を始めるまでは常に描く
    float blinkElapsed = item.age - (lifeTime_ - blinkTime_);
    if (blinkElapsed < 0.0f) {
        return true;
    }

    // 点滅の間は、最初の間隔を消して、間隔ごとに切り替える
    int32_t blinkIndex = static_cast<int32_t>(blinkElapsed / (std::max)(blinkInterval_, 0.01f));
    return blinkIndex % 2 == 1;
}

void ItemManager::Draw() {
    for (size_t i = 0; i < items_.size(); ++i) {
        const Item& item = items_[i];
        if (!item.isActive || !IsVisibleItem(item)) {
            continue;
        }
        view_.Draw(renderQueue_, i, item.type, item.position);
    }
}
