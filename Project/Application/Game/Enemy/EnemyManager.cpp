#include "pch.h"
#include "EnemyManager.h"
#include "Application/Game/Enemy/ChaseEnemy.h"
#include "Application/Game/Enemy/ShooterEnemy.h"
#include "Application/Game/Enemy/RadialBossEnemy.h"
#include "Application/Game/Enemy/LaserBossEnemy.h"
#include "Application/Game/Enemy/FinalBossEnemy.h"
#include "FPSCounter.h"
#include "RandomGenerator.h"
#include "MyMath.h"
#include "TLAS.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
using namespace GameEngine;

namespace {
    /// <summary>
    /// 種類名から個体を作る。実装されていない種類は例外にする。
    /// </summary>
    std::unique_ptr<Enemy> CreateEnemyByKind(const std::string& kind) {
        if (kind == "Chase") {
            return std::make_unique<ChaseEnemy>();
        }
        if (kind == "Shooter") {
            return std::make_unique<ShooterEnemy>();
        }
        if (kind == "BossRadial") {
            return std::make_unique<RadialBossEnemy>();
        }
        if (kind == "BossLaser") {
            return std::make_unique<LaserBossEnemy>();
        }
        if (kind == "BossFinal") {
            return std::make_unique<FinalBossEnemy>();
        }
        throw std::runtime_error("unknown enemy kind: " + kind);
    }

    /// <summary>
    /// 位置がフィールドの中心（原点）から半径limitの円の内側にあるかを調べる。XZを使う。
    /// </summary>
    bool IsInsideField(const Vector3& position, float limit) {
        return position.x * position.x + position.z * position.z <= limit * limit;
    }

    /// <summary>
    /// 半径limitの円の中で、プレイヤーからいちばん遠い点（原点から見てプレイヤーと反対向きの縁）を返す。
    /// </summary>
    Vector3 FarthestPointFromPlayer(const Vector3& playerPosition, float limit) {
        constexpr float kMinDirectionLength = 0.0001f; // これより原点に近いと向きが決められない
        float distance = std::sqrt(playerPosition.x * playerPosition.x + playerPosition.z * playerPosition.z);

        // プレイヤーがほぼ原点にいるときは、どの向きでも同じ遠さなのでX軸の向きにする
        if (distance < kMinDirectionLength) {
            return { limit, 0.0f, 0.0f };
        }
        return { -playerPosition.x / distance * limit, 0.0f, -playerPosition.z / distance * limit };
    }
}

EnemyManager::EnemyManager(ModelManager* modelManager, float fieldRadius, uint32_t bulletTextureHandle, uint32_t whiteTextureHandle, uint32_t beamFlowTextureHandle, Model* glowPlateModel, ShatterEffectManager* shatterEffect,
    const Camera* /*camera*/, EffectsManager* effectsManager)
    : shatterEffect_(shatterEffect), glowPlateModel_(glowPlateModel) {
    // 光の板がなければ描けないので例外にする
    if (glowPlateModel_ == nullptr) {
        throw std::runtime_error("EnemyManager: glow plate model is missing");
    }

    // 敵一覧を読み込む（不正なら例外）
    definitions_ = EnemyDefinitionIO::Load(EnemyDefinitionIO::kEnemyListPath);

    for (const EnemyDefinition& def : definitions_) {
        maxEnemyRadius_ = (std::max)(maxEnemyRadius_, def.radius);
    }

    RegisterDebugParameters();

    grid_.Initialize(fieldRadius + kGridMargin, kGridCellSize);
    CreatePools(modelManager);
    CreateShell(modelManager);
    CreateGlow(bulletTextureHandle);

    // 自機の弾が中ボスに弾かれたときの六角形の盾。モデルが見つからなければ例外にする
    Model* barrierModel = modelManager->GetNameByModel(kBarrierModelName);
    if (barrierModel == nullptr) {
        throw std::runtime_error(std::string("boss barrier model not found: ") + kBarrierModelName);
    }
    barrierView_ = std::make_unique<BossBarrierView>(barrierModel, whiteTextureHandle);

    // 重みは全種類0から始める。SetSpawnRuleでルールが渡されるまで出現しない
    spawnWeights_.assign(pools_.size(), 0.0f);
    spawnCandidates_.reserve(pools_.size());

    // 敵の弾。XZ平面の板が見つからなければ例外にする
    Model* bulletPlateModel = modelManager->GetNameByModel(kBulletModelName);
    if (bulletPlateModel == nullptr) {
        throw std::runtime_error(std::string("bullet model not found: ") + kBulletModelName);
    }
    bulletPool_ = std::make_unique<EnemyBulletPool>(bulletPlateModel, bulletTextureHandle);

    // 中ボスの弾（火の玉+尾のモデルと、敵の弾と同じ板と丸い絵の光）。モデルが見つからなければ例外にする。画面の外かはゲームのカメラで調べる
    Model* bossBulletModel = modelManager->GetNameByModel(kBossBulletModelName);
    if (bossBulletModel == nullptr) {
        throw std::runtime_error(std::string("boss bullet model not found: ") + kBossBulletModelName);
    }
    bossBulletPool_ = std::make_unique<BossBulletPool>(bossBulletModel, whiteTextureHandle, bulletPlateModel, bulletTextureHandle, effectsManager);

    // 中ボスのレーザーと予告。予告は敵の弾と同じ板に、四角い帯にするため白いテクスチャを貼る。
    // 発射は円柱を重ねた立体（芯は白いテクスチャ、外側は流れる模様）。円柱のモデルが見つからなければ例外にする
    Model* beamModel = modelManager->GetNameByModel(kBeamModelName);
    if (beamModel == nullptr) {
        throw std::runtime_error(std::string("boss beam model not found: ") + kBeamModelName);
    }
    bossLaserPool_ = std::make_unique<BossLaserPool>(bulletPlateModel, beamModel, whiteTextureHandle, beamFlowTextureHandle, effectsManager);

    // 白く光る残り時間は、全ての行で0から始める
    hitFlashTimers_.assign(pools_.size(), 0.0f);

    drawTransform_.Initialize({ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} });
    iceMaterial_.GetMaterialData()->color = shellColor_;

#ifdef USE_IMGUI
    listEditor_ = std::make_unique<EnemyListEditor>(EnemyDefinitionIO::kEnemyListPath);
#endif
}

void EnemyManager::RegisterDebugParameters() {
    // サブグループ名。ここを書き換えれば登録の全てに反映される
    const std::string kSpawnGroup = "Spawn";
    const std::string kIceGroup = "Ice";
    const std::string kWallGroup = "Wall";
    const std::string kGlowGroup = "Glow";
    const std::string kBossGroup = "Boss";

    debugParam_ = std::make_unique<DebugParameter>("Enemy");

    // スポーン
    // 間隔と1回の数はフェーズ表で決める。ここにあるのは全体共通の値だけ
    debugParam_->Register("spawnDistanceRange", spawnDistanceRange_, 2, kSpawnGroup);

    // 氷
    debugParam_->Register("frozenDuration", frozenDuration_, 2, kIceGroup);
    debugParam_->Register("shellScale", shellScale_, 3, kIceGroup);
    debugParam_->Register("shellColor", shellColor_, 4, kIceGroup);
    debugParam_->Register("meltTime", meltTime_, 5, kIceGroup);

    // 壁
    debugParam_->Register("enableEnemyWall", enableEnemyWall_, 0, kWallGroup);
    debugParam_->Register("enableWallPushPlayer", enableWallPushPlayer_, 1, kWallGroup);
    debugParam_->Register("slideStrength", slideStrength_, 2, kWallGroup);

    // 光の板（保存済みのJSONにキーがなければ、ここの初期値が使われる）
    debugParam_->Register("glowColor", glowColor_, 0, kGlowGroup);
    debugParam_->Register("glowScale", glowScale_, 1, kGlowGroup);
    debugParam_->Register("glowHeight", glowHeight_, 2, kGlowGroup);

    // 中ボスの凍りの見せ方（保存済みのJSONにキーがなければ、ここの初期値が使われる。弾かれたときの盾の値はBossBarrierViewが持つ）
    debugParam_->Register("shellRiseStart", shellRiseStart_, 0, kBossGroup);
    debugParam_->Register("shellRisePower", shellRisePower_, 1, kBossGroup);
    debugParam_->Register("shellRiseWidth", shellRiseWidth_, 2, kBossGroup);
    debugParam_->Register("hitFlashTime", hitFlashTime_, 3, kBossGroup);

    // 本体の動き（行ごと）
    RegisterMotionParameters();

    debugParam_->Apply();
}

void EnemyManager::RegisterMotionParameters() {
    // サブグループ名は「Motion_」＋敵一覧の行の名前
    const std::string kMotionGroupPrefix = "Motion_";

    // コードの初期値を持つ行の名前。迫る敵は回って縦に揺れ、速い敵は前後の軸で転がる
    const std::string kChaseId = "chase";
    const std::string kFastId = "fast";
    constexpr float kChaseSpinSpeed = 0.9f; // 迫る敵のY軸まわりの回る速さ（ラジアン/秒）
    constexpr float kChaseBobAmount = 0.06f; // 迫る敵の縦の揺れの量
    constexpr float kChaseBobSpeed = 7.0f;  // 迫る敵の縦の揺れの速さ（ラジアン/秒）
    constexpr float kFastRollSpeed = 2.5f;  // 速い敵の前後の軸まわりの転がる速さ（ラジアン/秒）
    constexpr float kBossSpinSpeed = 0.5f;  // 中ボスと大ボスのY軸まわりの回る速さ（ラジアン/秒。ゆっくり）

    // 登録した参照が無効にならないよう、ここで大きさを決めて以後は変えない
    motionParams_.assign(definitions_.size(), EnemyMotionParam{});
    for (size_t i = 0; i < definitions_.size(); ++i) {
        const std::string& id = definitions_[i].id;
        EnemyMotionParam& param = motionParams_[i];
        if (id == kChaseId) {
            param.spinSpeed = kChaseSpinSpeed;
            param.bobAmount = kChaseBobAmount;
            param.bobSpeed = kChaseBobSpeed;
        } else if (id == kFastId) {
            param.rollSpeed = kFastRollSpeed;
        } else if (EnemyDefinitionIO::IsBossKind(definitions_[i].kind)) {
            // 中ボスの行は名前ではなく種類で決める（行が多く、名前はユーザーが足し引きするため）
            param.spinSpeed = kBossSpinSpeed;
        }

        // 保存済みのJSONにキーがなければ、ここの初期値が使われる
        const std::string group = kMotionGroupPrefix + id;
        debugParam_->Register("spinSpeed", param.spinSpeed, 0, group);
        debugParam_->Register("rollSpeed", param.rollSpeed, 1, group);
        debugParam_->Register("bobAmount", param.bobAmount, 2, group);
        debugParam_->Register("bobSpeed", param.bobSpeed, 3, group);
    }
}

void EnemyManager::CreatePools(ModelManager* modelManager) {
    pools_.reserve(definitions_.size());

    for (const EnemyDefinition& def : definitions_) {
        EnemyPool pool;

        // 種類ごとの見た目。モデルが見つからなければ例外にする
        pool.visual = std::make_unique<EnemyVisual>();
        pool.visual->model = modelManager->GetNameByModel(def.modelName);
        if (pool.visual->model == nullptr) {
            throw std::runtime_error("enemy model not found: " + def.modelName);
        }

        // モデルのマテリアルを元に、種類ごとの色を持つマテリアルと参照バッファを作る
        const std::vector<std::unique_ptr<Mesh>>& meshes = pool.visual->model->GetMeshes();
        pool.visual->materials.resize(meshes.size());
        pool.visual->refBuffers.resize(meshes.size());
        for (size_t i = 0; i < meshes.size(); ++i) {
            Material* source = pool.visual->model->GetMaterial(meshes[i]->GetMaterialName());
            Material::MaterialData* sourceData = source->GetMaterialData();

            pool.visual->materials[i].Initialize(def.color, { 1.0f, 1.0f, 1.0f }, sourceData->shininess, true);
            Material::MaterialData* data = pool.visual->materials[i].GetMaterialData();
            data->textureHandle = sourceData->textureHandle;
            data->roughness = sourceData->roughness;
            data->metallic = sourceData->metallic;

            pool.visual->refBuffers[i].Create();
            pool.visual->refBuffers[i].SetBufferMaterial(
                static_cast<uint32_t>(BufferType::kDefalutMaterial), pool.visual->materials[i].GetMaterialSrvIndex());
        }

        // 個体を上限数だけ事前に確保する
        pool.enemies.reserve(static_cast<size_t>(def.poolSize));
        for (int32_t i = 0; i < def.poolSize; ++i) {
            pool.enemies.push_back(CreateEnemyByKind(def.kind));
        }
        pool.motions.resize(pool.enemies.size());

        pools_.push_back(std::move(pool));
    }

    // 使用中の個体を集める配列は、最大数を確保しておく
    size_t total = 0;
    for (const EnemyPool& pool : pools_) {
        total += pool.enemies.size();
    }
    active_.reserve(total);
}

void EnemyManager::CreateShell(ModelManager* modelManager) {
    shellModel_ = modelManager->GetNameByModel(kShellModelName);
    if (shellModel_ == nullptr) {
        throw std::runtime_error(std::string("shell model not found: ") + kShellModelName);
    }

    // 球を1メッシュのまま、氷マテリアルと氷用のヒットグループで描く
    shellRefBuffers_.resize(shellModel_->GetMeshes().size());
    for (RefBuffer& refBuffer : shellRefBuffers_) {
        refBuffer.Create();
        refBuffer.SetBufferMaterial(static_cast<uint32_t>(BufferType::kDefalutMaterial), iceMaterial_.GetMaterialSrvIndex());
        refBuffer.SetHitGroupIndex(1);
        refBuffer.SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
    }
}

void EnemyManager::CreateGlow(uint32_t textureHandle) {
    // 全敵が同時に出ても足りるよう、全プールの合計数だけ確保する
    size_t total = 0;
    for (const EnemyPool& pool : pools_) {
        total += pool.enemies.size();
    }

    // テクスチャは全て同じ丸い絵なので、ここで1度だけ入れておく
    Transform identity = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    glowTransforms_.Initialize(static_cast<uint32_t>(total), identity);
    for (WorldTransforms::TransformData& data : glowTransforms_.transformDatas_) {
        data.textureHandle = textureHandle;
    }
}

void EnemyManager::Update() {
    // 調整値の反映だけを行う。敵の更新はUpdateEnemiesで行う
    if (debugParam_->ApplyIfDirty()) {
        iceMaterial_.GetMaterialData()->color = shellColor_;
    }
    bulletPool_->ApplyDebugParameters();
    bossBulletPool_->ApplyDebugParameters();
    bossLaserPool_->ApplyDebugParameters();
    barrierView_->ApplyDebugParameters();
}

void EnemyManager::DebugUpdate() {
#ifdef USE_IMGUI
    listEditor_->Draw();
#endif
}

Enemy* EnemyManager::AcquireEnemy(EnemyPool& pool) {
    size_t count = pool.enemies.size();
    for (size_t i = 0; i < count; ++i) {
        size_t index = (pool.searchStart + i) % count;
        if (!pool.enemies[index]->IsActive()) {
            pool.searchStart = index + 1;
            return pool.enemies[index].get();
        }
    }
    return nullptr;
}

EnemyOutput EnemyManager::UpdateEnemies(const EnemyInput& input) {
    float deltaTime = FpsCounter::GetGameDeltaTime();

    // 出現させてから使用中の個体を集め、その位置でグリッドを作る
    SpawnEnemies(input, deltaTime);
    CollectActiveEnemies();
    grid_.Rebuild(active_);

    // 中ボスのレーザーは毎フレーム出し直すので、行動の前に前のフレームの分を消す
    bossLaserPool_->BeginFrame(input.playerPosition, input.playerRadius);
    EnemyOutput output;
    UpdateEnemyBehaviors(input, deltaTime, output.attackSignal);
    // 中ボスがこのフレームに出したレーザーへエフェクトを付け直す（出さなくなったレーザーのエフェクトは止める）
    bossLaserPool_->UpdateEffects(deltaTime);
    // 凍結はこのフレームの行動の後の状態で見る（凍っている間は動きを進めない）
    UpdateMotions(deltaTime);
    UpdateHitFlash(deltaTime);
    barrierView_->Update(deltaTime);

    if (enableEnemyWall_) {
        ResolveWalls(input, deltaTime);
    }
    ClampEnemiesToField(input.fieldRadius);

    ResolvePlayerContact(input, output);

    // 弾は敵の行動（発射）の後に進め、自機との当たりを接触のダメージと合わせる
    bulletPool_->Update(deltaTime, input.fieldRadius);
    int32_t bulletDamage = bulletPool_->HitPlayer(input.playerPosition, input.playerRadius);
    output.damage = (std::max)(output.damage, bulletDamage);

    // 中ボスの弾とレーザーも同じく、受けるダメージの最大の値にまとめる
    bossBulletPool_->Update(deltaTime, input.fieldRadius);
    int32_t bossBulletDamage = bossBulletPool_->HitPlayer(input.playerPosition, input.playerRadius);
    output.damage = (std::max)(output.damage, bossBulletDamage);
    output.damage = (std::max)(output.damage, bossLaserPool_->GetDamage());
    return output;
}

void EnemyManager::SpawnEnemies(const EnemyInput& input, float deltaTime) {
    // 大ボスが砕けた後は出さない
    if (pools_.empty() || isSpawnStopped_) {
        return;
    }

    // 間隔が極端に短くならないようにする
    float interval = (std::max)(spawnInterval_, 0.05f);
    // 読み込み直後などで経過時間が極端に長くても、溜まった分を一度に出さない（1フレームに1回まで）
    spawnTimer_ = (std::min)(spawnTimer_ + deltaTime, interval);
    if (spawnTimer_ < interval) {
        return;
    }
    spawnTimer_ -= interval;

    // 使用中の総数が最大数に達していたら出さない。出すたびに数を増やして上限を守る
    int32_t activeCount = CountActiveEnemies();
    for (int32_t i = 0; i < spawnPerInterval_; ++i) {
        if (activeCount >= maxEnemies_) {
            break;
        }
        if (!SpawnOne(input)) {
            break;
        }
        ++activeCount;
    }
}

int32_t EnemyManager::CountActiveEnemies() const {
    int32_t count = 0;
    for (const EnemyPool& pool : pools_) {
        for (const std::unique_ptr<Enemy>& enemy : pool.enemies) {
            if (enemy->IsActive()) {
                ++count;
            }
        }
    }
    return count;
}

void EnemyManager::SetSpawnRule(const EnemySpawnRule& rule) {
    spawnInterval_ = rule.interval;
    spawnPerInterval_ = rule.perInterval;
    maxEnemies_ = rule.maxEnemies;

    // 敵のIDを種類の番号へ変換する。ルールに書いていない種類は重み0
    for (size_t i = 0; i < definitions_.size(); ++i) {
        // 中ボスはランダムな出現の抽選から外す（SpawnBossでだけ出す）
        if (EnemyDefinitionIO::IsBossKind(definitions_[i].kind)) {
            spawnWeights_[i] = 0.0f;
            continue;
        }
        std::map<std::string, float>::const_iterator it = rule.weights.find(definitions_[i].id);
        spawnWeights_[i] = (it != rule.weights.end()) ? (std::max)(it->second, 0.0f) : 0.0f;
    }
}

bool EnemyManager::SpawnOne(const EnemyInput& input) {
    // 抽選の候補は、重みが正の種類だけ。空きのない種類は抽選の途中で外す
    spawnCandidates_ = spawnWeights_;
    while (true) {
        float totalWeight = 0.0f;
        for (float weight : spawnCandidates_) {
            totalWeight += weight;
        }
        if (totalWeight <= 0.0f) {
            return false;
        }

        // 重みに比例して種類を選ぶ
        float pick = RandomGenerator::Get<float>(0.0f, totalWeight);
        size_t poolIndex = 0;
        for (size_t i = 0; i < spawnCandidates_.size(); ++i) {
            if (spawnCandidates_[i] <= 0.0f) {
                continue;
            }
            poolIndex = i;
            pick -= spawnCandidates_[i];
            if (pick <= 0.0f) {
                break;
            }
        }

        // プールに空きがなければ、その種類を外して選び直す
        Enemy* enemy = AcquireEnemy(pools_[poolIndex]);
        if (enemy == nullptr) {
            spawnCandidates_[poolIndex] = 0.0f;
            continue;
        }

        // 敵の体がはみ出さない範囲で、出現位置を決める
        float limit = (std::max)(input.fieldRadius - definitions_[poolIndex].radius, 0.0f);
        Vector3 position = DecideSpawnPosition(input.playerPosition, limit);

        enemy->Spawn(&definitions_[poolIndex], position, ++spawnCounter_);
        return true;
    }
}

Vector3 EnemyManager::DecideSpawnPosition(const Vector3& playerPosition, float limit) const {
    // 最小と最大が逆に調整されても乱数の範囲が壊れないように、並べ直す
    float minDistance = (std::min)(spawnDistanceRange_.x, spawnDistanceRange_.y);
    float maxDistance = (std::max)(spawnDistanceRange_.x, spawnDistanceRange_.y);

    // プレイヤーの周囲で向きと距離を選ぶ。外の位置を縁へ押し戻すと自機の近くになるので、選び直す
    for (int32_t attempt = 0; attempt < kMaxSpawnAttempts; ++attempt) {
        float angle = RandomGenerator::Get<float>(0.0f, 2.0f * std::numbers::pi_v<float>);
        float distance = RandomGenerator::Get<float>(minDistance, maxDistance);
        Vector3 position = {
            playerPosition.x + std::cos(angle) * distance,
            0.0f,
            playerPosition.z + std::sin(angle) * distance
        };
        if (IsInsideField(position, limit)) {
            return position;
        }
    }

    // 収まる向きが見つからなければ、できるだけ自機から離して出す
    return FarthestPointFromPlayer(playerPosition, limit);
}

void EnemyManager::CollectActiveEnemies() {
    active_.clear();
    for (EnemyPool& pool : pools_) {
        for (std::unique_ptr<Enemy>& enemy : pool.enemies) {
            // 倒して残している大ボスは、更新・グリッド・接触から外す（凍りの時間が進まず解けない。2回目の撃破もしない）
            if (enemy->IsActive() && enemy.get() != heldFinalBoss_) {
                active_.push_back(enemy.get());
            }
        }
    }
}

void EnemyManager::UpdateEnemyBehaviors(const EnemyInput& input, float deltaTime, BossAttackSignal& attackSignal) {
    EnemyContext context;
    context.deltaTime = deltaTime;
    context.playerPosition = input.playerPosition;
    context.fieldRadius = input.fieldRadius;
    context.bulletPool = bulletPool_.get();
    context.bossBulletPool = bossBulletPool_.get();
    context.bossLaserPool = bossLaserPool_.get();
    context.attackSignal = &attackSignal;

    for (Enemy* enemy : active_) {
        enemy->Update(context);
    }
}

void EnemyManager::UpdateMotions(float deltaTime) {
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        EnemyPool& pool = pools_[poolIndex];
        const EnemyMotionParam& param = motionParams_[poolIndex];
        for (size_t slot = 0; slot < pool.enemies.size(); ++slot) {
            const Enemy& enemy = *pool.enemies[slot];
            if (!enemy.IsActive()) {
                continue;
            }

            // 出現し直した個体は始め直す。同時に出た敵がそろって動かないよう、回る角度と揺れの位相を枠の番号でずらす（乱数は使わない）。
            // 回る角度のずらしは回る行（速さ0でない行）だけに効く。回らない行の向きには足さない（MakeBodyMatrix）
            // 転がりはずらさず0から始める（転がる速さを0にしたとき、傾かずに向きが読めるように）
            EnemyMotionState& state = pool.motions[slot];
            if (state.serial != enemy.GetSerial()) {
                float offset = std::remainder(kGoldenAngle * static_cast<float>(slot), kTwoPi);
                state.serial = enemy.GetSerial();
                state.spinAngle = offset;
                state.rollAngle = 0.0f;
                state.bobPhase = offset;
            }

            // 凍っている間は止める（殻の中で動かない）
            if (enemy.IsFrozen()) {
                continue;
            }

            // 角度が大きくなり続けて精度が落ちないよう、-π〜πへ巻く
            state.spinAngle = std::remainder(state.spinAngle + param.spinSpeed * deltaTime, kTwoPi);
            state.rollAngle = std::remainder(state.rollAngle + param.rollSpeed * deltaTime, kTwoPi);
            state.bobPhase = std::remainder(state.bobPhase + param.bobSpeed * deltaTime, kTwoPi);
        }
    }
}

void EnemyManager::ShatterEnemy(Enemy* enemy, uint32_t chainId) {
    // 大ボスは割らずに凍った姿のまま残す（撃破の演出の終わりに砕く。C9）
    if (EnemyDefinitionIO::IsFinalBossKind(enemy->GetDefinition()->kind)) {
        HoldFinalBoss(enemy, chainId);
        return;
    }

    // 氷の殻の破片を飛ばす
    float scale = enemy->GetVisualScale();
    Vector3 position = enemy->GetPosition();
    bool isBoss = EnemyDefinitionIO::IsBossKind(enemy->GetDefinition()->kind);
    enemy->Shatter();
    shatterEffect_->Spawn(position, scale * shellScale_);

    // 撃破を通知する。連鎖数と、中ボスならフェーズの進行に使われる
    if (!defeatCallback_) {
        return;
    }
    EnemyDefeatInfo defeat;
    defeat.position = position;
    defeat.isBoss = isBoss;
    defeat.chainId = chainId;
    defeatCallback_(defeat);
}

void EnemyManager::CollectTargets(const Vector3& center, float radius, std::vector<EnemyTarget>& out) {
    out.clear();

    // グリッドは候補を絞るためだけに使い、範囲との重なりは現在の位置で判定する
    grid_.Query(center, radius + maxEnemyRadius_ + kGridLag, neighbors_);
    for (Enemy* enemy : neighbors_) {
        if (!enemy->IsActive()) {
            continue;
        }

        float dx = enemy->GetPosition().x - center.x;
        float dz = enemy->GetPosition().z - center.z;
        float reach = radius + enemy->GetRadius();
        if (dx * dx + dz * dz > reach * reach) {
            continue;
        }

        out.push_back({ enemy, enemy->GetSerial() });
    }
}

void EnemyManager::CollectOffscreenBossTargets(const Vector3& center, float radius, std::vector<EnemyTarget>& out) {
    out.clear();

    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsBossKind(definitions_[poolIndex].kind)) {
            continue;
        }

        for (const std::unique_ptr<Enemy>& enemy : pools_[poolIndex].enemies) {
            // 使用中で、凍っていないボスだけが対象（凍ったボスを割るのは画面の中だけ。倒して残している大ボスも外す）
            if (!enemy->IsActive() || enemy->IsFrozen() || enemy.get() == heldFinalBoss_) {
                continue;
            }

            float dx = enemy->GetPosition().x - center.x;
            float dz = enemy->GetPosition().z - center.z;
            float reach = radius + enemy->GetRadius();
            if (dx * dx + dz * dz > reach * reach) {
                continue;
            }

            out.push_back({ enemy.get(), enemy->GetSerial() });
        }
    }
}

bool EnemyManager::GetTargetPosition(const EnemyTarget& target, Vector3& position) const {
    // 倒された、または再利用されて別の敵になっていれば無効。倒して残している大ボスも無効（2回目の撃破をしない）
    if (target.enemy == nullptr || !target.enemy->IsActive() || target.enemy->GetSerial() != target.serial || target.enemy == heldFinalBoss_) {
        return false;
    }

    position = target.enemy->GetPosition();
    return true;
}

ShotHitResult EnemyManager::ApplyShotHit(const EnemyTarget& target, uint32_t chainId, uint32_t generation, const Vector3& shotPosition, Vector3& position) {
    if (!GetTargetPosition(target, position)) {
        return ShotHitResult::kNone;
    }

    // 凍っている敵は、中ボスも含めて1発で割れる
    if (target.enemy->IsFrozen()) {
        ShatterEnemy(target.enemy, chainId);
        return ShotHitResult::kShattered;
    }

    // 凍っていない中ボスは、分裂弾でだけ凍りが進む
    if (EnemyDefinitionIO::IsBossKind(target.enemy->GetDefinition()->kind)) {
        return ApplyBossIceHit(target.enemy, generation, shotPosition);
    }

    // 中ボス以外は1発で凍る
    target.enemy->Freeze(frozenDuration_);
    return ShotHitResult::kFrozen;
}

ShotHitResult EnemyManager::ApplyBossIceHit(Enemy* enemy, uint32_t generation, const Vector3& shotPosition) {
    // 自機の弾（段数0）は弾かれる。当たった所に六角形の盾を光らせて、防がれた（効いていない）ことを伝える。本体は光らせない
    if (generation == 0) {
        barrierView_->Play(*enemy, shotPosition);
        return ShotHitResult::kDeflected;
    }

    // 分裂弾は凍りを1つ進め、本体を白く光らせる
    enemy->AddIceProgress();
    hitFlashTimers_[GetPoolIndex(*enemy)] = hitFlashTime_;

    // 閾値に届いたら凍らせる。凍った後はほかの敵と同じく1発で割れる
    if (enemy->GetIceProgress() >= GetIceThresholdCount(*enemy->GetDefinition())) {
        enemy->Freeze(frozenDuration_);
        return ShotHitResult::kFrozen;
    }
    return ShotHitResult::kIceProgressed;
}

int32_t EnemyManager::GetIceThresholdCount(const EnemyDefinition& definition) {
    return (std::max)(static_cast<int32_t>(std::ceil(definition.iceThreshold)), 1);
}

size_t EnemyManager::GetPoolIndex(const Enemy& enemy) const {
    // 個体はdefinitions_の要素を指すので、先頭からの距離が行の番号になる
    return static_cast<size_t>(enemy.GetDefinition() - definitions_.data());
}

void EnemyManager::UpdateHitFlash(float deltaTime) {
    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsBossKind(definitions_[poolIndex].kind)) {
            continue;
        }

        // 残り時間がある間は白、尽きたら行の色へ戻す
        float& timer = hitFlashTimers_[poolIndex];
        timer = (std::max)(timer - deltaTime, 0.0f);
        Vector4 color = (timer > 0.0f) ? kHitFlashColor : definitions_[poolIndex].color;
        for (Material& material : pools_[poolIndex].visual->materials) {
            material.GetMaterialData()->color = color;
        }
    }
}

float EnemyManager::CalculateShellRise(const Enemy& enemy) const {
    // 1発目で伸び始めの倍率、閾値（凍ったとき）で1になる。間は進み具合の割合を累乗して伸ばす
    int32_t threshold = GetIceThresholdCount(*enemy.GetDefinition());
    if (threshold <= 1) {
        return 1.0f;
    }
    float t = static_cast<float>(enemy.GetIceProgress() - 1) / static_cast<float>(threshold - 1);
    t = std::clamp(t, 0.0f, 1.0f);
    float curved = std::pow(t, (std::max)(shellRisePower_, 0.01f));
    return shellRiseStart_ + (1.0f - shellRiseStart_) * curved;
}

Matrix4x4 EnemyManager::MakeRisingShellMatrix(const Enemy& enemy) const {
    // 凍ったときの殻は、見た目の大きさの高さを中心にした半径（見た目の大きさ × shellScale_）の球
    float scale = enemy.GetVisualScale();
    float fullRadius = (std::max)(scale * shellScale_, 0.001f);

    // 底を凍ったときの殻の底にそろえたまま、縦の半径だけ縮める（足元からせり上がって見える）
    float bottom = scale - fullRadius;
    float verticalRadius = (std::max)(fullRadius * CalculateShellRise(enemy), 0.001f);
    float horizontalRadius = (std::max)(fullRadius * shellRiseWidth_, 0.001f);
    Vector3 position = { enemy.GetPosition().x, bottom + verticalRadius, enemy.GetPosition().z };
    return Math::MakeWorldMatrixFromEulerRotation(position, { 0.0f, 0.0f, 0.0f }, { horizontalRadius, verticalRadius, horizontalRadius });
}

bool EnemyManager::SpawnBoss(const std::string& id, const Vector3& playerPosition, float fieldRadius) {
    for (size_t poolIndex = 0; poolIndex < definitions_.size(); ++poolIndex) {
        const EnemyDefinition& def = definitions_[poolIndex];
        if (def.id != id) {
            continue;
        }

        // 中ボスの種類でない行は出さない（フェーズ表の検証で弾いている）
        if (!EnemyDefinitionIO::IsBossKind(def.kind)) {
            return false;
        }
        Enemy* enemy = AcquireEnemy(pools_[poolIndex]);
        if (enemy == nullptr) {
            return false;
        }

        // 雑魚と同じく、体がはみ出さない範囲で自機から離れた位置に出す
        float limit = (std::max)(fieldRadius - def.radius, 0.0f);
        Vector3 position = DecideSpawnPosition(playerPosition, limit);
        enemy->Spawn(&def, position, ++spawnCounter_);
        hitFlashTimers_[poolIndex] = 0.0f;
        return true;
    }
    return false;
}

void EnemyManager::RemoveBosses() {
    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsBossKind(definitions_[poolIndex].kind)) {
            continue;
        }

        // 撃破の通知も破片も出さずに、使い終える
        for (std::unique_ptr<Enemy>& enemy : pools_[poolIndex].enemies) {
            if (enemy->IsActive()) {
                enemy->Shatter();
            }
        }
        hitFlashTimers_[poolIndex] = 0.0f;
    }

    // 残している大ボスも消したので、指す先をなくす
    heldFinalBoss_ = nullptr;
}

bool EnemyManager::TryGetBossPosition(Vector3& outPosition, float& outVisualScale) const {
    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsBossKind(definitions_[poolIndex].kind)) {
            continue;
        }

        // 中ボスは1体ずつ出るので、最初に見つけた使用中の個体を返す
        for (const std::unique_ptr<Enemy>& enemy : pools_[poolIndex].enemies) {
            if (!enemy->IsActive()) {
                continue;
            }
            outPosition = enemy->GetPosition();
            outVisualScale = enemy->GetVisualScale();
            return true;
        }
    }
    return false;
}

bool EnemyManager::IsFinalBossId(const std::string& id) const {
    for (const EnemyDefinition& def : definitions_) {
        if (def.id == id) {
            return EnemyDefinitionIO::IsFinalBossKind(def.kind);
        }
    }
    return false;
}

bool EnemyManager::TryGetFinalBoss(Vector3& outPosition, float& outVisualScale, float& outShellRadius) const {
    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsFinalBossKind(definitions_[poolIndex].kind)) {
            continue;
        }

        // 大ボスは1体だけ出るので、最初に見つけた使用中の個体を返す
        for (const std::unique_ptr<Enemy>& enemy : pools_[poolIndex].enemies) {
            if (!enemy->IsActive()) {
                continue;
            }
            outPosition = enemy->GetPosition();
            outVisualScale = enemy->GetVisualScale();
            outShellRadius = enemy->GetVisualScale() * shellScale_;
            return true;
        }
    }
    return false;
}

void EnemyManager::HoldFinalBoss(Enemy* enemy, uint32_t chainId) {
    // 2回目は来ない（残している間は当たらない）が、念のため1回だけ受け付ける
    if (heldFinalBoss_ != nullptr) {
        return;
    }
    heldFinalBoss_ = enemy;

    // 撃破の通知は、とどめのこの1回だけ出す（フェーズの進行でクリアの状態になり、撃破の演出が始まる）
    if (!defeatCallback_) {
        return;
    }
    EnemyDefeatInfo defeat;
    defeat.position = enemy->GetPosition();
    defeat.isBoss = true;
    defeat.isFinalBoss = true;
    defeat.chainId = chainId;
    defeatCallback_(defeat);
}

void EnemyManager::FlashHeldFinalBoss(float time) {
    if (heldFinalBoss_ == nullptr) {
        return;
    }
    hitFlashTimers_[GetPoolIndex(*heldFinalBoss_)] = (std::max)(time, 0.0f);
}

void EnemyManager::ShatterHeldFinalBoss(float radiusScale) {
    if (heldFinalBoss_ == nullptr) {
        return;
    }

    // 普段の割れる半径より大きな破片を飛ばして使い終える。通知はとどめのときに出し済み
    float radius = heldFinalBoss_->GetVisualScale() * shellScale_ * radiusScale;
    shatterEffect_->Spawn(heldFinalBoss_->GetPosition(), radius);
    hitFlashTimers_[GetPoolIndex(*heldFinalBoss_)] = 0.0f;
    heldFinalBoss_->Shatter();
    heldFinalBoss_ = nullptr;
}

void EnemyManager::ShatterAllEnemies() {
    for (EnemyPool& pool : pools_) {
        for (std::unique_ptr<Enemy>& enemy : pool.enemies) {
            if (!enemy->IsActive() || enemy.get() == heldFinalBoss_) {
                continue;
            }

            // 凍っていない敵も凍って割れたように、破片だけを飛ばす（撃破の通知は出さない）
            shatterEffect_->Spawn(enemy->GetPosition(), enemy->GetVisualScale() * shellScale_);
            enemy->Shatter();
        }
    }

    // 飛んでいる弾を全て消す。レーザーは撃つ敵がいなくなるので、次のフレームから出ない
    bulletPool_->Clear();
    bossBulletPool_->Clear();
}

bool EnemyManager::DefeatFinalBossForDebug() {
    if (heldFinalBoss_ != nullptr) {
        return false;
    }

    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        if (!EnemyDefinitionIO::IsFinalBossKind(definitions_[poolIndex].kind)) {
            continue;
        }
        for (std::unique_ptr<Enemy>& enemy : pools_[poolIndex].enemies) {
            if (!enemy->IsActive()) {
                continue;
            }

            // 凍った姿で残すので、凍っていなければ凍らせてから、とどめと同じく残す
            if (!enemy->IsFrozen()) {
                enemy->Freeze(frozenDuration_);
            }
            HoldFinalBoss(enemy.get(), 0);
            return true;
        }
    }
    return false;
}

Matrix4x4 EnemyManager::ApplyFinalBossRise(const Enemy& enemy, const Matrix4x4& matrix) const {
    if (!EnemyDefinitionIO::IsFinalBossKind(enemy.GetDefinition()->kind)) {
        return matrix;
    }
    if (finalBossRiseHeight_ == 0.0f && finalBossRiseScale_ == 1.0f) {
        return matrix;
    }

    // 足元を原点へ移して拡縮し、足元へ戻してから高さをずらす。大きさ0でも行列が潰れないよう、ごく小さい値にする
    const Vector3& foot = enemy.GetPosition();
    float scale = (std::max)(finalBossRiseScale_, 0.0001f);
    Matrix4x4 toOrigin = Matrix4x4::MakeTranslateMatrix({ -foot.x, 0.0f, -foot.z });
    Matrix4x4 scaling = Matrix4x4::MakeScaleMatrix({ scale, scale, scale });
    Matrix4x4 back = Matrix4x4::MakeTranslateMatrix({ foot.x, finalBossRiseHeight_, foot.z });
    return matrix * toOrigin * scaling * back;
}

void EnemyManager::ResolveWalls(const EnemyInput& input, float deltaTime) {
    for (int32_t iteration = 0; iteration < kResolveIterations; ++iteration) {
        for (Enemy* enemy : active_) {
            if (enemy->IsFrozen()) {
                continue;
            }
            // 大ボスは凍った雑魚の壁をすり抜ける（突進も普段の移動も、押し出しと横滑りをしない）
            if (EnemyDefinitionIO::IsFinalBossKind(enemy->GetDefinition()->kind)) {
                continue;
            }

            grid_.Query(enemy->GetPosition(), enemy->GetRadius() + maxEnemyRadius_ + kGridLag, neighbors_);
            for (Enemy* wall : neighbors_) {
                if (wall == enemy || !wall->IsFrozen()) {
                    continue;
                }

                float dx = enemy->GetPosition().x - wall->GetPosition().x;
                float dz = enemy->GetPosition().z - wall->GetPosition().z;
                float distance = std::sqrt(dx * dx + dz * dz);
                float minDistance = enemy->GetRadius() + wall->GetRadius();
                if (distance >= minDistance) {
                    continue;
                }

                // 壁から離れる向き。ぴったり重なっているときは決まらないので、X軸の向きにする
                float normalX = 1.0f;
                float normalZ = 0.0f;
                if (distance > 0.0001f) {
                    normalX = dx / distance;
                    normalZ = dz / distance;
                }

                // 重なった分だけ押し出す
                float overlap = minDistance - distance;
                enemy->AddPosition({ normalX * overlap, 0.0f, normalZ * overlap });

                // 最初の繰り返しだけ、壁に正面からぶつかった分を横滑りに変える
                if (iteration != 0) {
                    continue;
                }
                const Vector3& moveDirection = enemy->GetMoveDirection();
                float blocked = -(moveDirection.x * normalX + moveDirection.z * normalZ);
                if (blocked <= 0.0f) {
                    continue;
                }

                // 壁の接線方向。回り込む向きは、初めてぶつかったときにプレイヤー側の向きで決め、以後は固定する
                float tangentX = -normalZ;
                float tangentZ = normalX;
                if (enemy->GetWallSense() == 0) {
                    float toPlayerX = input.playerPosition.x - enemy->GetPosition().x;
                    float toPlayerZ = input.playerPosition.z - enemy->GetPosition().z;
                    float side = tangentX * toPlayerX + tangentZ * toPlayerZ;
                    enemy->SetWallSense(side >= 0.0f ? 1 : -1);
                }
                float sense = static_cast<float>(enemy->GetWallSense());
                float slide = enemy->GetDefinition()->moveSpeed * deltaTime * blocked * slideStrength_;
                enemy->AddPosition({ tangentX * sense * slide, 0.0f, tangentZ * sense * slide });
            }
        }
    }
}

void EnemyManager::ClampEnemiesToField(float fieldRadius) {
    for (Enemy* enemy : active_) {
        if (enemy->IsFrozen()) {
            continue;
        }

        float limit = (std::max)(fieldRadius - enemy->GetRadius(), 0.0f);
        float x = enemy->GetPosition().x;
        float z = enemy->GetPosition().z;
        float distance = std::sqrt(x * x + z * z);
        if (distance > limit && distance > 0.0f) {
            enemy->SetPosition({ x * limit / distance, 0.0f, z * limit / distance });
        }
    }
}

void EnemyManager::ResolvePlayerContact(const EnemyInput& input, EnemyOutput& output) {
    Vector3 playerPosition = input.playerPosition;
    grid_.Query(playerPosition, input.playerRadius + maxEnemyRadius_ + kGridLag, neighbors_);

    // 凍った敵は壁なので、重なった分だけプレイヤーを押し戻す
    if (enableWallPushPlayer_) {
        for (Enemy* enemy : neighbors_) {
            if (!enemy->IsFrozen()) {
                continue;
            }

            float dx = playerPosition.x - enemy->GetPosition().x;
            float dz = playerPosition.z - enemy->GetPosition().z;
            float distance = std::sqrt(dx * dx + dz * dz);
            float minDistance = input.playerRadius + enemy->GetRadius();
            if (distance >= minDistance) {
                continue;
            }

            // ぴったり重なっているときは向きが決まらないので、X軸の向きにする
            float normalX = 1.0f;
            float normalZ = 0.0f;
            if (distance > 0.0001f) {
                normalX = dx / distance;
                normalZ = dz / distance;
            }
            float overlap = minDistance - distance;
            playerPosition.x += normalX * overlap;
            playerPosition.z += normalZ * overlap;
            output.pushback.x += normalX * overlap;
            output.pushback.z += normalZ * overlap;
        }
    }

    // 動く敵との接触はダメージだけ。凍った敵との接触では受けない
    for (Enemy* enemy : neighbors_) {
        if (enemy->IsFrozen()) {
            continue;
        }

        float dx = playerPosition.x - enemy->GetPosition().x;
        float dz = playerPosition.z - enemy->GetPosition().z;
        float minDistance = input.playerRadius + enemy->GetRadius();
        if (dx * dx + dz * dz < minDistance * minDistance) {
            output.damage = (std::max)(output.damage, enemy->GetDefinition()->contactDamage);
        }
    }
}

Matrix4x4 EnemyManager::MakeBodyMatrix(const Enemy& enemy, size_t poolIndex, size_t slot) const {
    const EnemyMotionParam& param = motionParams_[poolIndex];
    const EnemyMotionState& state = pools_[poolIndex].motions[slot];

    // 縦の揺れ。高さの倍率と同じだけ中心も上げ下げして、底（モデルのy=-1）を地面に固定する
    float scale = enemy.GetVisualScale();
    float height = scale * (1.0f + param.bobAmount * std::sin(state.bobPhase));
    Vector3 position = { enemy.GetPosition().x, height, enemy.GetPosition().z };

    // 回らない行（速さ0）は、出現時のずらしが向きに残らないよう回る角度を足さない（矢じりが移動の向きを指すように）
    float spinAngle = (param.spinSpeed != 0.0f) ? state.spinAngle : 0.0f;

    // 前後の軸（モデルのZ）で転がしてから、移動の向きと回る角度でY軸まわりに回す（向きは従来と同じ関数で作る）
    Matrix4x4 facing = Math::MakeWorldMatrixFromEulerRotation(position, { 0.0f, enemy.GetFacingYaw() + spinAngle, 0.0f }, { 1.0f, 1.0f, 1.0f });
    return Matrix4x4::MakeScaleMatrix({ scale, height, scale }) * Matrix4x4::MakeRotateZMatrix(state.rollAngle) * facing;
}

void EnemyManager::Draw() {
    for (size_t poolIndex = 0; poolIndex < pools_.size(); ++poolIndex) {
        EnemyPool& pool = pools_[poolIndex];
        for (size_t slot = 0; slot < pool.enemies.size(); ++slot) {
            const Enemy* enemy = pool.enemies[slot].get();
            if (!enemy->IsActive()) {
                continue;
            }

            // 本体は移動の向きへ向け、行ごとの動き（回る・転がる・揺れる）を足す。大ボスは登場の演出の間、床の下から昇る
            drawTransform_.SetWorldMatrix(ApplyFinalBossRise(*enemy, MakeBodyMatrix(*enemy, poolIndex, slot)));
            renderQueue_->SubmitRaytracingModel(pool.visual->model, drawTransform_, &pool.visual->refBuffers);

            // 殻は球なので回さず揺らさない。球が地面に接するよう、見た目の大きさに合わせて高さを決める
            float scale = enemy->GetVisualScale();
            Vector3 position = { enemy->GetPosition().x, scale, enemy->GetPosition().z };

            // 凍結中は氷の殻を重ねる
            if (enemy->IsFrozen()) {
                // 解放の直前は、殻を縮めて溶けるように見せる（残り時間が短いほど小さく、イーズアウト）
                // 倒して残している大ボスは溶かさない（残りの時間が短いときに倒しても、縮んだ殻にしない）
                float melt = 1.0f;
                float remaining = enemy->GetFrozenTimeRemaining();
                if (meltTime_ > 0.0f && remaining < meltTime_ && enemy != heldFinalBoss_) {
                    float t = (std::max)(remaining / meltTime_, 0.0f);
                    melt = t * (2.0f - t);
                }
                float shellSize = (std::max)(scale * shellScale_ * melt, 0.001f);
                drawTransform_.SetWorldMatrix(Math::MakeWorldMatrixFromEulerRotation(position, { 0.0f, 0.0f, 0.0f }, { shellSize, shellSize, shellSize }));
                renderQueue_->SubmitRaytracingModel(shellModel_, drawTransform_, &shellRefBuffers_);
                continue;
            }

            // 凍る前の中ボスは、凍りの進み具合に合わせて殻を足元からせり上げて、凍り具合を見せる（HPは出さない）
            if (enemy->GetIceProgress() > 0) {
                drawTransform_.SetWorldMatrix(MakeRisingShellMatrix(*enemy));
                renderQueue_->SubmitRaytracingModel(shellModel_, drawTransform_, &shellRefBuffers_);
            }
        }
    }

    // 凍っていない敵の光の板を、加算で1回のインスタンス描画にまとめて登録する
    uint32_t glowCount = BuildGlowInstances();
    if (glowCount > 0) {
        renderQueue_->SubmitInstancing(glowPlateModel_, glowCount, glowTransforms_, 0.0f, BlendMode::kBlendModeAdd, nullptr, kAddPassName);
    }

    // 自機の弾が弾かれた所の六角形の盾を、加算で短く光らせる
    barrierView_->Draw(renderQueue_);

    // 敵の弾、中ボスの弾、中ボスのレーザーと予告（それぞれのエフェクトを含む）
    bulletPool_->Draw(renderQueue_);
    bossBulletPool_->Draw(renderQueue_);
    bossLaserPool_->Draw(renderQueue_);
}

uint32_t EnemyManager::BuildGlowInstances() {
    uint32_t count = 0;
    for (EnemyPool& pool : pools_) {
        for (std::unique_ptr<Enemy>& enemy : pool.enemies) {
            // 凍った敵は光らせない
            if (!enemy->IsActive() || enemy->IsFrozen()) {
                continue;
            }

            // 板のモデルは半径1のXZ平面。見た目の大きさに倍率を掛けて広げ、体の少し下へ寝かせて置く
            float half = (std::max)(enemy->GetVisualScale() * glowScale_, 0.001f);
            Vector3 position = { enemy->GetPosition().x, glowHeight_, enemy->GetPosition().z };
            WorldTransforms::TransformData& data = glowTransforms_.transformDatas_[count];
            data.worldMatrix = ApplyFinalBossRise(*enemy, Math::MakeWorldMatrixFromEulerRotation(position, { 0.0f, 0.0f, 0.0f }, { half, 1.0f, half }));
            data.color = glowColor_;
            ++count;
        }
    }
    return count;
}

