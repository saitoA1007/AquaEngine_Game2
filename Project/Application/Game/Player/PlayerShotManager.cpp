#include "pch.h"
#include "PlayerShotManager.h"
#include "FPSCounter.h"
#include "Application/Game/Camera/ScreenUtility.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

PlayerShotManager::PlayerShotManager(Model* icicleModel, uint32_t whiteTextureHandle, Model* glowPlateModel, uint32_t glowTextureHandle, EnemyManager* enemyManager, const Camera* camera)
    : model_(icicleModel), glowPlateModel_(glowPlateModel), enemyManager_(enemyManager), camera_(camera) {
    if (model_ == nullptr || glowPlateModel_ == nullptr || enemyManager_ == nullptr || camera_ == nullptr) {
        throw std::runtime_error("PlayerShotManager: model, enemy manager or camera is null");
    }

    // 弾は上限まで事前に確保し、撃つたびに確保しない
    shots_.resize(kMaxShots);
    splits_.reserve(kMaxShots);

    // 光を使わない白い材質。テクスチャは全て同じなので、ここで1度だけ入れておく
    material_.Initialize({ 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, 1.0f, false);
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    transforms_.Initialize(kMaxShots, identity);
    for (WorldTransforms::TransformData& data : transforms_.transformDatas_) {
        data.textureHandle = whiteTextureHandle;
    }

    // 光の板は1発に1枚。丸い絵も全て同じなので、ここで1度だけ入れておく
    glowTransforms_.Initialize(kMaxShots, identity);
    for (WorldTransforms::TransformData& data : glowTransforms_.transformDatas_) {
        data.textureHandle = glowTextureHandle;
    }

    RegisterDebugParameters();
}

void PlayerShotManager::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kFlightGroup = "Flight";
    const std::string kHitGroup = "Hit";
    const std::string kViewGroup = "View";
    const std::string kScreenGroup = "Screen";
    const std::string kDeflectGroup = "Deflect";
    const std::string kSplitGroup = "Split";

    debugParam_ = std::make_unique<DebugParameter>(kDebugName);

    // 飛び方と分裂
    debugParam_->Register("shotSpeed", shotSpeed_, 0, kFlightGroup);
    debugParam_->Register("shotRange", shotRange_, 1, kFlightGroup);
    debugParam_->Register("splitSpeed", splitSpeed_, 2, kFlightGroup);
    debugParam_->Register("splitRange", splitRange_, 3, kFlightGroup);
    debugParam_->Register("splitAngleDeg", splitAngleDeg_, 4, kFlightGroup);
    debugParam_->Register("maxSplitCount", maxSplitCount_, 5, kFlightGroup);
    debugParam_->Register("isSplitDoubling", isSplitDoubling_, 6, kFlightGroup);
    debugParam_->Register("maxFanAngleDeg", maxFanAngleDeg_, 7, kFlightGroup);

    // 当たり
    debugParam_->Register("hitRadius", hitRadius_, 0, kHitGroup);

    // 中ボスに弾かれたときの跳ね返り（保存済みのJSONにキーがなければ、ここの初期値が使われる）
    debugParam_->Register("deflectTime", deflectTime_, 0, kDeflectGroup);
    debugParam_->Register("deflectDistance", deflectDistance_, 1, kDeflectGroup);
    debugParam_->Register("deflectSpinSpeed", deflectSpinSpeed_, 2, kDeflectGroup);

    // 見た目
    debugParam_->Register("scale", scale_, 0, kViewGroup);
    debugParam_->Register("color", color_, 1, kViewGroup);
    debugParam_->Register("glowSize", glowSize_, 2, kViewGroup);
    debugParam_->Register("glowColor", glowColor_, 3, kViewGroup);

    // 分裂弾の見た目（保存済みのJSONにキーがなければ、ここの初期値が使われる）
    debugParam_->Register("splitColor", splitColor_, 0, kSplitGroup);
    debugParam_->Register("splitGlowColor", splitGlowColor_, 1, kSplitGroup);
    debugParam_->Register("splitGlowSize", splitGlowSize_, 2, kSplitGroup);
    debugParam_->Register("splitGlowBackOffset", splitGlowBackOffset_, 3, kSplitGroup);
    debugParam_->Register("birthScale", birthScale_, 4, kSplitGroup);
    debugParam_->Register("birthTime", birthTime_, 5, kSplitGroup);

    // 画面の外で消す位置
    debugParam_->Register("screenMargin", screenMargin_, 0, kScreenGroup);
    debugParam_->Register("splitOffscreenMargin", splitOffscreenMargin_, 1, kScreenGroup);

    debugParam_->Apply();
}

void PlayerShotManager::Update() {
    debugParam_->ApplyIfDirty();
}

PlayerShotManager::Shot* PlayerShotManager::AcquireShot() {
    size_t count = shots_.size();
    for (size_t i = 0; i < count; ++i) {
        size_t index = (searchStart_ + i) % count;
        if (!shots_[index].isActive) {
            searchStart_ = index + 1;
            return &shots_[index];
        }
    }
    return nullptr;
}

void PlayerShotManager::Launch(const Vector3& position, const Vector2& direction, float speed, float range, uint32_t chainId, uint32_t generation) {
    // 満杯なら出さない
    Shot* shot = AcquireShot();
    if (shot == nullptr) {
        return;
    }

    shot->position = { position.x, 0.0f, position.z };
    shot->direction = direction;
    shot->speed = speed;
    shot->remainingRange = range;
    shot->chainId = chainId;
    shot->generation = generation;
    shot->isDeflected = false;
    shot->deflectElapsed = 0.0f;
    shot->age = 0.0f;
    shot->isOffscreen = false;
    shot->isActive = true;
}

void PlayerShotManager::Fire(const Vector3& position, const Vector2& direction) {
    // 向きが決まらない弾は撃たない（0除算を避ける）
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length < 0.0001f) {
        return;
    }

    // 自機の弾1発ごとに、新しい連鎖のIDを使う（0は「数えない」なので1から）
    Launch(position, { direction.x / length, direction.y / length }, shotSpeed_, shotRange_, ++shotCounter_, 0);
}

void PlayerShotManager::UpdateShots(float fieldRadius) {
    float deltaTime = FpsCounter::GetGameDeltaTime();
    splits_.clear();

    for (Shot& shot : shots_) {
        if (!shot.isActive) {
            continue;
        }

        // 出た瞬間に光る見た目のため、出てからの時間を進める
        shot.age += deltaTime;

        // 跳ね返っている弾は当たりを調べず、時間が過ぎたら消すだけにする
        if (shot.isDeflected) {
            MoveDeflectedShot(shot, deltaTime);
            continue;
        }

        MoveShot(shot, deltaTime, fieldRadius);
        if (shot.isActive) {
            HitEnemy(shot);
        }
    }

    // 分裂弾は全部の弾を進めた後に出す（出したフレームに進む弾と進まない弾が混ざらないようにする）
    SpawnSplits();
}

void PlayerShotManager::MoveShot(Shot& shot, float deltaTime, float fieldRadius) const {
    float step = shot.speed * deltaTime;
    shot.position.x += shot.direction.x * step;
    shot.position.z += shot.direction.y * step;

    // 射程を使い切ったら消える
    shot.remainingRange -= step;
    if (shot.remainingRange <= 0.0f) {
        shot.isActive = false;
        return;
    }

    // フィールドの外へ出たら消える
    float x = shot.position.x;
    float z = shot.position.z;
    if (x * x + z * z > fieldRadius * fieldRadius) {
        shot.isActive = false;
        return;
    }

    // 画面の外へ出たら、分裂弾は残す距離の内側だけ画面の外として残し、それ以外は消す（見えない敵に当たらないよう、当たりの判定の前に決める）。弾の高さの位置で調べる。
    // GameScene::Updateではカメラの追従が弾の後なので、ここで読むのは前のフレームの行列になり、追従の1フレーム分だけずれる
    Vector3 viewPosition = { shot.position.x, kShotHeight, shot.position.z };
    shot.isOffscreen = false;
    if (!ScreenUtility::IsOutsideScreen(*camera_, viewPosition, screenMargin_)) {
        return;
    }

    // 自機の弾と、残す距離が画面の外の余白以下のときは、画面の外で消す
    if (!IsSplitShot(shot) || splitOffscreenMargin_ <= screenMargin_) {
        shot.isActive = false;
        return;
    }
    if (ScreenUtility::IsOutsideScreen(*camera_, viewPosition, splitOffscreenMargin_)) {
        shot.isActive = false;
        return;
    }
    shot.isOffscreen = true;
}

void PlayerShotManager::MoveDeflectedShot(Shot& shot, float deltaTime) const {
    shot.deflectElapsed += deltaTime;

    // 跳ね返りの時間が過ぎたら消える
    if (shot.deflectElapsed >= deflectTime_) {
        shot.isActive = false;
        return;
    }

    // 跳ね返りの時間で跳ね返りの距離を飛ぶ速さで進む
    float speed = deflectDistance_ / deflectTime_;
    shot.position.x += shot.direction.x * speed * deltaTime;
    shot.position.z += shot.direction.y * speed * deltaTime;
}

void PlayerShotManager::Deflect(Shot& shot) {
    // 当たった向きと反対へ向け、跳ね返りの状態にする（時間が0以下なら跳ね返らずに消す）
    if (deflectTime_ <= 0.0f) {
        shot.isActive = false;
        return;
    }
    shot.direction = { -shot.direction.x, -shot.direction.y };
    shot.isDeflected = true;
    shot.deflectElapsed = 0.0f;
}

float PlayerShotManager::CalculateDeflectProgress(const Shot& shot) const {
    if (!shot.isDeflected || deflectTime_ <= 0.0f) {
        return 0.0f;
    }
    return std::clamp(shot.deflectElapsed / deflectTime_, 0.0f, 1.0f);
}

float PlayerShotManager::CalculateBirthScale(const Shot& shot) const {
    // 自機の弾は大きくしない。時間が0以下なら光らせない（0除算を避ける）
    if (!IsSplitShot(shot) || birthTime_ <= 0.0f) {
        return 1.0f;
    }

    // 出た瞬間のbirthScaleから、birthTime秒で1へ直線で戻す
    float progress = std::clamp(shot.age / birthTime_, 0.0f, 1.0f);
    return birthScale_ + (1.0f - birthScale_) * progress;
}

void PlayerShotManager::HitEnemy(Shot& shot) {
    // 画面の外の弾は、凍っていない中ボス・大ボスだけを調べる（雑魚と凍ったボスはすり抜ける）。画面の中は全部の敵を調べる
    // XZ平面の円どうしで、弾と重なる敵を集める
    if (shot.isOffscreen) {
        enemyManager_->CollectOffscreenBossTargets(shot.position, hitRadius_, targets_);
    } else {
        enemyManager_->CollectTargets(shot.position, hitRadius_, targets_);
    }

    // 1発が当たるのは1体だけ。重なった中で、いちばん近い敵を選ぶ
    const EnemyTarget* nearest = SelectNearestTarget(shot);
    if (nearest == nullptr) {
        return;
    }

    ApplyHit(shot, *nearest);
}

const EnemyTarget* PlayerShotManager::SelectNearestTarget(const Shot& shot) const {
    const EnemyTarget* nearest = nullptr;
    float nearestDistance = (std::numeric_limits<float>::max)();
    for (const EnemyTarget& target : targets_) {
        Vector3 position;
        if (!enemyManager_->GetTargetPosition(target, position)) {
            continue;
        }

        float dx = position.x - shot.position.x;
        float dz = position.z - shot.position.z;
        float distance = dx * dx + dz * dz;
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = &target;
        }
    }
    return nearest;
}

void PlayerShotManager::ApplyHit(Shot& shot, const EnemyTarget& target) {
    Vector3 enemyPosition;
    // 弾の位置も渡す（中ボスに弾かれたとき、当たった所に六角形の盾を出すのに使う）
    ShotHitResult result = enemyManager_->ApplyShotHit(target, shot.chainId, shot.generation, shot.position, enemyPosition);
    if (result == ShotHitResult::kNone) {
        return;
    }

    // 中ボスに弾かれた弾は消さずに跳ね返らせる。分裂も命中の通知（振動）もしない
    if (result == ShotHitResult::kDeflected) {
        Deflect(shot);
        return;
    }

    // 当たった弾は消える
    shot.isActive = false;
    if (result == ShotHitResult::kShattered) {
        splits_.push_back({ enemyPosition, shot.direction, shot.chainId, shot.generation });
    }

    if (hitCallback_) {
        hitCallback_();
    }
}

Vector2 PlayerShotManager::Rotate(const Vector2& direction, float angle) {
    float cosine = std::cos(angle);
    float sine = std::sin(angle);
    return { direction.x * cosine - direction.y * sine, direction.x * sine + direction.y * cosine };
}

void PlayerShotManager::SpawnSplits() {
    for (const Split& split : splits_) {
        SpawnSplit(split);
    }
}

void PlayerShotManager::SpawnSplit(const Split& split) {
    // 割れた敵1体ごとに分裂を知らせる（閃光と振動）。弾の枠が足りず出せる数が0でも知らせる
    if (splitCallback_) {
        splitCallback_(split.position);
    }

    int32_t count = CalculateSplitCount(split.generation);
    float step = CalculateSplitStep(count);

    // 扇の中央が当たった弾の向きになるように、番号を中央からのずれに直して回す
    float center = static_cast<float>(count - 1) * 0.5f;
    for (int32_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) - center) * step;
        Launch(split.position, Rotate(split.direction, angle), splitSpeed_, splitRange_, split.chainId, split.generation + 1);
    }
}

int32_t PlayerShotManager::CalculateSplitCount(uint32_t generation) const {
    // 弾の枠より多くは出せないので、上限は枠の数までに収める
    int32_t maxCount = std::clamp(maxSplitCount_, 1, static_cast<int32_t>(kMaxShots));

    if (isSplitDoubling_) {
        return CalculateDoublingCount(generation, maxCount);
    }
    return CalculateIncrementCount(generation, maxCount);
}

int32_t PlayerShotManager::CalculateDoublingCount(uint32_t generation, int32_t maxCount) {
    // 段数+1回だけ倍にする。上限に届いたら打ち切り、段数が大きくてもあふれないようにする
    int32_t count = 1;
    for (uint32_t i = 0; i <= generation && count < maxCount; ++i) {
        count *= 2;
    }
    return (std::min)(count, maxCount);
}

int32_t PlayerShotManager::CalculateIncrementCount(uint32_t generation, int32_t maxCount) {
    // 自機の弾（0段目）で2発、段が1つ進むごとに1発増やす。段数を先に上限で抑え、足してもあふれないようにする
    int32_t limitedGeneration = static_cast<int32_t>((std::min)(generation, static_cast<uint32_t>(maxCount)));
    return (std::min)(limitedGeneration + 2, maxCount);
}

float PlayerShotManager::CalculateSplitStep(int32_t count) const {
    float radiansPerDegree = std::numbers::pi_v<float> / 180.0f;
    float step = 2.0f * splitAngleDeg_ * radiansPerDegree;

    // 扇の全体（両端の弾どうし）が上限を超えるときだけ、隣との角度を縮める。1発なら角度は使わない
    if (maxFanAngleDeg_ > 0.0f && count > 1) {
        float maxStep = maxFanAngleDeg_ * radiansPerDegree / static_cast<float>(count - 1);
        step = (std::min)(step, maxStep);
    }

    // 扇が一周以上になると弾が重なるので、円周上に均等に並べる
    float fullCircle = 2.0f * std::numbers::pi_v<float>;
    if (step * static_cast<float>(count) >= fullCircle) {
        return fullCircle / static_cast<float>(count);
    }
    return step;
}

uint32_t PlayerShotManager::BuildIcicleInstances() {
    uint32_t count = 0;
    for (const Shot& shot : shots_) {
        if (!shot.isActive) {
            continue;
        }

        // 跳ね返っている弾は、回りながら縮んで消える。分裂弾は出た瞬間だけ大きくする
        float deflectProgress = CalculateDeflectProgress(shot);
        float shotScale = scale_ * (1.0f - deflectProgress) * CalculateBirthScale(shot);
        Vector3 scale = { shotScale, shotScale, shotScale };
        float spin = deflectSpinSpeed_ * shot.deflectElapsed; // 跳ね返っていない弾は経過が0なので回らない

        // つららの先端（+Z）が進む向きへ向くように、Y軸まわりにだけ回す。+ZはY軸まわりの回転θで(sinθ, cosθ)へ向く
        float yaw = std::atan2(shot.direction.x, shot.direction.y) + spin;
        Vector3 position = { shot.position.x, kShotHeight, shot.position.z };

        WorldTransforms::TransformData& data = transforms_.transformDatas_[count];
        data.worldMatrix = Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(yaw) * Matrix4x4::MakeTranslateMatrix(position);
        // 分裂弾は白くして、自機の弾と見分けられるようにする
        data.color = IsSplitShot(shot) ? splitColor_ : color_;
        ++count;
    }
    return count;
}

uint32_t PlayerShotManager::BuildGlowInstances() {
    // つららの下面よりさらに少し下に敷き、同じ高さで重なってちらつかないようにする
    float height = kShotHeight - (kIcicleHalfHeight * scale_ + kGlowGap);

    uint32_t count = 0;
    for (const Shot& shot : shots_) {
        if (!shot.isActive) {
            continue;
        }

        // 分裂弾は白い長い筋にし、進む向きの逆へずらして弾の後ろに残す。自機の弾は今のまま弾の真下に置く
        bool isSplit = IsSplitShot(shot);
        const Vector2& size = isSplit ? splitGlowSize_ : glowSize_;
        float backOffset = isSplit ? splitGlowBackOffset_ : 0.0f;

        // 板のモデルは半径1のXZ平面なので、幅（X）と長さ（Z）の半分を掛ける。跳ね返っている弾はつららと同じく縮め、分裂弾は出た瞬間だけ大きくする
        float shrink = (1.0f - CalculateDeflectProgress(shot)) * CalculateBirthScale(shot);
        Vector3 scale = { size.x * 0.5f * shrink, 1.0f, size.y * 0.5f * shrink };

        // 長さの軸（+Z）を、つららと同じく進む向きへ回す（跳ね返っている弾も回さず、進む向きにそろえる）
        float yaw = std::atan2(shot.direction.x, shot.direction.y);
        Vector3 position = { shot.position.x - shot.direction.x * backOffset, height, shot.position.z - shot.direction.y * backOffset };

        WorldTransforms::TransformData& data = glowTransforms_.transformDatas_[count];
        data.worldMatrix = Matrix4x4::MakeScaleMatrix(scale) * Matrix4x4::MakeRotateYMatrix(yaw) * Matrix4x4::MakeTranslateMatrix(position);
        data.color = isSplit ? splitGlowColor_ : glowColor_;
        ++count;
    }
    return count;
}

void PlayerShotManager::Draw() {
    uint32_t icicleCount = BuildIcicleInstances();

    // 飛んでいる弾がなければ登録しない
    if (icicleCount == 0) {
        return;
    }
    renderQueue_->SubmitInstancing(model_, icicleCount, transforms_, 1.0f, BlendMode::kBlendModeNormal, &material_.GetMaterialBuffer());

    // 光の板は敵の弾のにじみと同じく、加算のパスで描く
    uint32_t glowCount = BuildGlowInstances();
    renderQueue_->SubmitInstancing(glowPlateModel_, glowCount, glowTransforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
}
