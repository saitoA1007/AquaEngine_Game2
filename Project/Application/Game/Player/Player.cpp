#include "pch.h"
#include "Player.h"
#include "FPSCounter.h"
#include "Matrix4x4.h"
#include "Application/Game/Player/PlayerShotManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace GameEngine;

Player::Player(const PlayerViewAssets& viewAssets, InputCommand* inputCommand, const Field* field, const PlayerStats* stats, const Camera* camera)
    : inputCommand_(inputCommand), field_(field), stats_(stats), camera_(camera), playerView_(viewAssets) {

    RegisterDebugParameters();

    // 開始した時点のマウスの位置は「動いた」とみなさない
    previousMousePosition_ = inputCommand_->GetMousePosition();
}

void Player::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("Player");
    debugParam_->Register("radius", radius_);
    debugParam_->Register("initialHp", initialHp_);
    debugParam_->Register("invincibleTime", invincibleTime_);
    debugParam_->Register("blinkInterval", blinkInterval_);

    // 撃ち方。サブグループ名はここで管理する
    const std::string kShotGroup = "Shot";
    debugParam_->Register("cooldownTime", shotCooldownTime_, 0, kShotGroup);
    debugParam_->Register("shotCount", shotCount_, 1, kShotGroup);
    debugParam_->Register("spreadAngleDeg", shotSpreadAngleDeg_, 2, kShotGroup);
    debugParam_->Apply();

    // 保存済みの初期HPを反映してから開始する
    hp_ = initialHp_;
}

void Player::SetInputEnabled(bool isEnabled) {
    if (isInputEnabled_ == isEnabled) {
        return;
    }
    isInputEnabled_ = isEnabled;

    // 戻すときは、撃つ入力を一度離すまで撃ち始めない（押したままで撃ち始めないようにする）
    if (isEnabled) {
        waitReleaseBeforeShot_ = true;
    }
}

void Player::Initialize() {
}

Vector3 Player::GetMoveDirection() const {
    float x = 0.0f;
    float z = 0.0f;

    // スティックは倒し量を保つため、閾値を超えたときだけ値をそのまま使う
    Vector2 stick = inputCommand_->GetLeftStick();
    if (stick.Length() > kStickThreshold) {
        x = stick.x;
        z = stick.y;
    } else {
        // キーボードとDPadは真偽値のコマンドから方向を作る
        if (inputCommand_->IsCommandActive("MoveRight")) { x += 1.0f; }
        if (inputCommand_->IsCommandActive("MoveLeft")) { x -= 1.0f; }
        if (inputCommand_->IsCommandActive("MoveUp")) { z += 1.0f; }
        if (inputCommand_->IsCommandActive("MoveDown")) { z -= 1.0f; }
    }

    // 斜め入力で速くならないよう、長さを1以内に制限する
    float length = std::sqrt(x * x + z * z);
    if (length > 1.0f) {
        x /= length;
        z /= length;
    }
    return { x, 0.0f, z };
}

void Player::Update() {
    debugParam_->ApplyIfDirty();

    // 無敵時間を進める
    invincibleTimer_ = (std::max)(invincibleTimer_ - FpsCounter::GetGameDeltaTime(), 0.0f);

    // 加減速なしで、入力方向へ即座に移動する。撃っている間も移動は止めない
    Vector3 direction = GetMoveDirection();
    position_ +=direction * (stats_->moveSpeed * FpsCounter::GetGameDeltaTime());

    // フィールドの外へ出ないよう押し戻す
    position_ = field_->ClampToField(position_, radius_);

    // 球が地面に接するよう、半径に合わせて高さを決める
    position_.y = radius_;

    // 移動後の位置から、狙いの向きを決めて撃つ
    UpdateAim();
    UpdateShooting(FpsCounter::GetGameDeltaTime());

    UpdatePlayerView(FpsCounter::GetGameDeltaTime());
}

void Player::UpdatePlayerView(float deltaTime) {
    // 見た目のチャージと連鎖の入力は、氷霧と氷塊をなくしたため使わない（0とfalseを渡す）
    playerView_.Update(deltaTime, 0.0f, false);
}

void Player::UpdateAim() {
    Vector2 mouse = inputCommand_->GetMousePosition();
    bool isMouseMoved = mouse.x != previousMousePosition_.x || mouse.y != previousMousePosition_.y;
    previousMousePosition_ = mouse;

    // 右スティックを倒している間は、スティックの向き。スティックの上は画面の上（+Z）
    Vector2 stick = inputCommand_->GetRightStick();
    float stickLength = stick.Length();
    if (stickLength > kStickThreshold) {
        aimDirection_ = { stick.x / stickLength, stick.y / stickLength };
        return;
    }

    // マウスは動いたときだけ向きを変える
    if (isMouseMoved) {
        AimAtScreenPosition(mouse);
    }
}

void Player::AimAtScreenPosition(const Vector2& mousePosition) {
    // マウスの位置（左上が原点、下が+）を、画面の中央が原点で-1〜1の座標（上が+）へ直す
    float x = mousePosition.x / kScreenWidth * 2.0f - 1.0f;
    float y = 1.0f - mousePosition.y / kScreenHeight * 2.0f;

    // カメラの変換（ワールド→画面）を逆にたどり、画面のその点の、手前（z=0）と奥（z=1）のワールド座標を求める。
    // この2点を結ぶ線が、マウスが指している光線になる
    Matrix4x4 inverse = Matrix4x4::Inverse(camera_->GetVPMatrix());
    Vector3 nearPoint = Matrix4x4::Transform({ x, y, 0.0f }, inverse);
    Vector3 farPoint = Matrix4x4::Transform({ x, y, 1.0f }, inverse);

    // 光線を「手前の点 + (奥 - 手前) × t」と表し、高さが弾の高さになるtを求める
    float heightDifference = farPoint.y - nearPoint.y;
    if (std::abs(heightDifference) < 0.0001f) {
        return;
    }
    float t = (PlayerShotManager::kShotHeight - nearPoint.y) / heightDifference;
    if (t < 0.0f) {
        return;
    }

    // 自機からその交点への向きを、XZ平面の長さ1の向きにする。自機の真上を指しているときは変えない
    float dx = nearPoint.x + (farPoint.x - nearPoint.x) * t - position_.x;
    float dz = nearPoint.z + (farPoint.z - nearPoint.z) * t - position_.z;
    float length = std::sqrt(dx * dx + dz * dz);
    if (length < 0.0001f) {
        return;
    }
    aimDirection_ = { dx / length, dz / length };
}

void Player::UpdateShooting(float deltaTime) {
    cooldownTimer_ = (std::max)(cooldownTimer_ - deltaTime, 0.0f);

    // ゲームが止まっている間（経過時間0）と、入力が無効の間は撃たない
    if (!isInputEnabled_ || deltaTime <= 0.0f) {
        return;
    }

    bool isPushing = inputCommand_->IsCommandActive(kShootCommand);

    // 入力を戻した直後は、一度離すまで受け付けない
    if (waitReleaseBeforeShot_) {
        waitReleaseBeforeShot_ = isPushing;
        return;
    }

    // 押した瞬間に1発目。押し続ける間はクールタイムごと。連打してもクールタイムより速くは撃てない
    if (!isPushing || cooldownTimer_ > 0.0f) {
        return;
    }
    FireShots();
    cooldownTimer_ = shotCooldownTime_;
}

void Player::FireShots() {
    if (!shotCallback_) {
        return;
    }

    int32_t count = std::clamp(shotCount_, 1, kMaxShotCount);
    float spread = shotSpreadAngleDeg_ * std::numbers::pi_v<float> / 180.0f;
    float centerAngle = std::atan2(aimDirection_.y, aimDirection_.x);
    for (int32_t i = 0; i < count; ++i) {
        // 狙いの向きが扇形の中心になるよう、真ん中からの番号の差だけ角度をずらす
        float angle = centerAngle + (static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f) * spread;
        shotCallback_(position_, { std::cos(angle), std::sin(angle) });
    }
}

bool Player::TakeDamage(int32_t damage) {
    // 無敵時間中、またはダメージがないときは何もしない
    if (IsInvincible() || damage <= 0) {
        return false;
    }

    hp_ = (std::max)(hp_ - damage, 0);
    invincibleTimer_ = invincibleTime_;
    return true;
}

void Player::ApplyPushback(const Vector3& offset) {
    // 押し戻したあともフィールド内に収める
    position_.x += offset.x;
    position_.z += offset.z;
    position_ = field_->ClampToField(position_, radius_);
    position_.y = radius_;
}

void Player::Draw() {
    // 無敵時間中は、点滅の間隔ごとに自機の描画を飛ばす（経過時間の奇数番目の間隔だけ描かない）
    if (IsInvincible()) {
        float elapsed = invincibleTime_ - invincibleTimer_;
        int32_t blinkIndex = static_cast<int32_t>(elapsed / (std::max)(blinkInterval_, 0.01f));
        if (blinkIndex % 2 == 1) {
            return;
        }
    }
    // 核と枠は描く直前の位置で行列を作るため、Updateの後の押し戻しも反映される
    playerView_.Draw(renderQueue_, position_);
}
