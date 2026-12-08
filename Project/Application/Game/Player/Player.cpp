#include "pch.h"
#include "Player.h"
#include "FPSCounter.h"
#include "Matrix4x4.h"
#include "Application/Game/Player/PlayerShotManager.h"
#include "Application/Game/Player/GameScreen.h"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace GameEngine;

Player::Player(const PlayerViewAssets& viewAssets, InputCommand* inputCommand, const Field* field, const PlayerStats* stats, const Camera* camera)
    : inputCommand_(inputCommand), field_(field), stats_(stats), camera_(camera), playerView_(viewAssets),
    aimMarkerView_(viewAssets.aimPlate, viewAssets.aimTextureHandle),
    shadowView_(viewAssets.shadowPlate, viewAssets.shadowDiscTextureHandle, viewAssets.shadowRingTextureHandle) {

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

    // アイテムの上限と効き目
    const std::string kItemGroup = "Item";
    debugParam_->Register("maxShotCount", maxShotCount_, 0, kItemGroup);
    debugParam_->Register("cooldownStep", cooldownStep_, 1, kItemGroup);
    debugParam_->Register("minCooldownTime", minCooldownTime_, 2, kItemGroup);

    // 照準
    const std::string kAimGroup = "Aim";
    debugParam_->Register("padAimDistance", padAimDistance_, 0, kAimGroup);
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

void Player::AddShotCountItem() {
    if (IsShotCountMaxed()) {
        return;
    }
    ++shotCountItems_;
}

void Player::AddCooldownItem() {
    if (IsCooldownMinimized()) {
        return;
    }
    ++cooldownItems_;
}

void Player::SetItemCounts(int32_t shotCountItems, int32_t cooldownItems) {
    shotCountItems_ = (std::max)(shotCountItems, 0);
    cooldownItems_ = (std::max)(cooldownItems, 0);
}

bool Player::IsShotCountMaxed() const {
    return GetEffectiveShotCount() >= GetShotCountLimit();
}

bool Player::IsCooldownMinimized() const {
    return GetEffectiveCooldownTime() <= minCooldownTime_ + kCooldownTolerance;
}

int32_t Player::GetShotCountLimit() const {
    return std::clamp(maxShotCount_, 1, kMaxShotCount);
}

int32_t Player::GetEffectiveShotCount() const {
    return std::clamp(shotCount_ + shotCountItems_, 1, GetShotCountLimit());
}

float Player::GetEffectiveCooldownTime() const {
    return (std::max)(shotCooldownTime_ - cooldownStep_ * static_cast<float>(cooldownItems_), minCooldownTime_);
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
    aimMarkerView_.ApplyDebugParameters();
    shadowView_.ApplyDebugParameters();

    // 無敵時間を進める
    invincibleTimer_ = (std::max)(invincibleTimer_ - FpsCounter::GetGameDeltaTime(), 0.0f);

    // 加減速なしで、入力方向へ即座に移動する。撃っている間も移動は止めない。入力が無効の間は動かない
    Vector3 direction = isInputEnabled_ ? GetMoveDirection() : Vector3{ 0.0f, 0.0f, 0.0f };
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
    // 核と枠は狙いの向きへ向ける
    playerView_.Update(deltaTime, 0.0f, false, aimDirection_);
}

void Player::UpdateAim() {
    Vector2 mouse = inputCommand_->GetMousePosition();
    bool isMouseMoved = mouse.x != previousMousePosition_.x || mouse.y != previousMousePosition_.y;
    previousMousePosition_ = mouse;

    // 撃てるかの判定にも使うため、狙いの入力に関係なく調べる
    UpdateMouseTarget(mouse);

    // 右スティックを倒している間は、スティックの向き。スティックの上は画面の上（+Z）
    Vector2 stick = inputCommand_->GetRightStick();
    float stickLength = stick.Length();
    if (stickLength > kStickThreshold) {
        aimDirection_ = { stick.x / stickLength, stick.y / stickLength };
        aimDevice_ = AimDevice::kStick;
        return;
    }

    // マウスが動いたら、狙いの入力をマウスへ切り替える
    if (isMouseMoved) {
        aimDevice_ = AimDevice::kMouse;
    }

    // 自機が動いてもカーソルの地点へ飛ぶように、毎フレーム向き直す
    if (aimDevice_ == AimDevice::kMouse && mouseAimPoint_) {
        AimAtPoint(*mouseAimPoint_);
    }
}

void Player::UpdateMouseTarget(const Vector2& mousePosition) {
    mouseAimPoint_ = std::nullopt;
    isMouseOnGameScreen_ = false;

    // ゲーム画面が表示されていなければ、マウスでは狙わず撃たない
    std::optional<Vector2> screenPosition = GameScreen::FromWindowPosition(mousePosition);
    if (!screenPosition) {
        return;
    }
    mouseAimPoint_ = FindAimPoint(*screenPosition);
    isMouseOnGameScreen_ = GameScreen::Contains(*screenPosition);
}

std::optional<Vector3> Player::FindAimPoint(const Vector2& screenPosition) const {
    // 画面の座標（左上が原点、下が+）を、画面の中央が原点で-1〜1の座標（上が+）へ直す
    float x = screenPosition.x / GameScreen::kWidth * 2.0f - 1.0f;
    float y = 1.0f - screenPosition.y / GameScreen::kHeight * 2.0f;

    // カメラの変換（ワールド→画面）を逆にたどり、画面のその点の、手前（z=0）と奥（z=1）のワールド座標を求める。
    // この2点を結ぶ線が、マウスが指している光線になる
    Matrix4x4 inverse = Matrix4x4::Inverse(camera_->GetVPMatrix());
    Vector3 nearPoint = Matrix4x4::Transform({ x, y, 0.0f }, inverse);
    Vector3 farPoint = Matrix4x4::Transform({ x, y, 1.0f }, inverse);

    // 光線を「手前の点 + (奥 - 手前) × t」と表し、高さが弾の高さになるtを求める
    float heightDifference = farPoint.y - nearPoint.y;
    if (std::abs(heightDifference) < 0.0001f) {
        return std::nullopt;
    }
    float t = (PlayerShotManager::kShotHeight - nearPoint.y) / heightDifference;
    if (t < 0.0f) {
        return std::nullopt;
    }

    return Vector3{
        nearPoint.x + (farPoint.x - nearPoint.x) * t,
        PlayerShotManager::kShotHeight,
        nearPoint.z + (farPoint.z - nearPoint.z) * t };
}

void Player::AimAtPoint(const Vector3& point) {
    // 自機からその地点への向きを、XZ平面の長さ1の向きにする。自機の真上を指しているときは変えない
    float dx = point.x - position_.x;
    float dz = point.z - position_.z;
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

    bool isMousePushing = inputCommand_->IsCommandActive(kShootMouseCommand);
    bool isPadPushing = inputCommand_->IsCommandActive(kShootPadCommand);

    // 入力を戻した直後は、一度離すまで受け付けない（画面の外で押している場合も、離したことにしない）
    if (waitReleaseBeforeShot_) {
        waitReleaseBeforeShot_ = isMousePushing || isPadPushing;
        return;
    }

    // マウスはゲーム画面の中にあるときだけ撃つ。パッドはいつでも撃てる
    bool isPushing = isPadPushing || (isMousePushing && isMouseOnGameScreen_);

    // 押した瞬間に1発目。押し続ける間はクールタイムごと。連打してもクールタイムより速くは撃てない
    if (!isPushing || cooldownTimer_ > 0.0f) {
        return;
    }
    FireShots();
    cooldownTimer_ = GetEffectiveCooldownTime();
}

void Player::FireShots() {
    if (!shotCallback_) {
        return;
    }

    int32_t count = GetEffectiveShotCount();
    float spread = shotSpreadAngleDeg_ * std::numbers::pi_v<float> / 180.0f;
    float centerAngle = std::atan2(aimDirection_.y, aimDirection_.x);
    for (int32_t i = 0; i < count; ++i) {
        // 狙いの向きが扇形の中心になるよう、真ん中からの番号の差だけ角度をずらす
        float angle = centerAngle + (static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f) * spread;
        shotCallback_(position_, { std::cos(angle), std::sin(angle) });
    }

    // 弾の数によらず、1回撃ったことを知らせる
    if (fireCallback_) {
        fireCallback_();
    }
}

bool Player::TakeDamage(int32_t damage) {
    // 無敵時間中、またはダメージがないときは何もしない
    if (IsInvincible() || damage <= 0) {
        return false;
    }

    hp_ = (std::max)(hp_ - damage, 0);
    invincibleTimer_ = invincibleTime_;

    // 実際にHPが減った瞬間だけ、自機を白く光らせる
    playerView_.PlayFlash();
    return true;
}

bool Player::Heal(int32_t amount) {
    // 最大HPのとき、または回復量がないときは何もしない
    if (amount <= 0 || hp_ >= initialHp_) {
        return false;
    }

    hp_ = (std::min)(hp_ + amount, initialHp_);
    return true;
}

void Player::ApplyPushback(const Vector3& offset) {
    // 押し戻したあともフィールド内に収める
    position_.x += offset.x;
    position_.z += offset.z;
    position_ = field_->ClampToField(position_, radius_);
    position_.y = radius_;
}

void Player::DrawAimMarker() {
    if (!isInputEnabled_) {
        return;
    }

    if (aimDevice_ == AimDevice::kMouse) {
        if (mouseAimPoint_) {
            aimMarkerView_.Draw(renderQueue_, *mouseAimPoint_);
        }
        return;
    }

    // パッドは地点を持たないため、自機から狙いの向きへ一定距離の地点に置く。押し戻し後の位置を使う
    Vector3 point = {
        position_.x + aimDirection_.x * padAimDistance_,
        PlayerShotManager::kShotHeight,
        position_.z + aimDirection_.y * padAimDistance_ };
    aimMarkerView_.Draw(renderQueue_, point);
}

void Player::DrawShadow() {
    // 当たり判定の位置を見失わないよう、点滅やゲームの終わりに関係なく、判定の半径で描く
    shadowView_.Draw(renderQueue_, position_, radius_);
}

void Player::Draw() {
    // ゲームオーバーで核が砕けたら、自機と一緒に丸影と照準も消す（U3の「終わりでも消さない」の例外）
    if (isShattered_) {
        return;
    }

    // 丸影と照準は自機の点滅に合わせて消さない
    DrawShadow();
    DrawAimMarker();

    // 無敵時間中は、点滅の間隔ごとに自機の描画を飛ばす（経過時間の奇数番目の間隔だけ描かない）。
    // 被弾の閃光の間は白が見えるよう消さず、点滅は閃光の後から始める
    if (IsInvincible() && !playerView_.IsFlashing()) {
        float elapsed = invincibleTime_ - invincibleTimer_;
        int32_t blinkIndex = static_cast<int32_t>(elapsed / (std::max)(blinkInterval_, 0.01f));
        if (blinkIndex % 2 == 1) {
            return;
        }
    }
    // 核と枠は描く直前の位置で行列を作るため、Updateの後の押し戻しも反映される
    playerView_.Draw(renderQueue_, position_);
}
