#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "IGameObject.h"
#include "DebugParameter.h"
#include "ModelManager.h"
#include "RefBuffer.h"
#include "Material.h"
#include "IceMaterial.h"
#include "WorldTransform.h"
#include "WorldTransforms.h"
#include "Matrix4x4.h"
#include "Vector2.h"
#include "Vector4.h"
#include "Camera.h"
#include "EffectsManager.h"
#include "Application/Game/Enemy/Enemy.h"
#include "Application/Game/Enemy/EnemyDefinition.h"
#include "Application/Game/Enemy/EnemyGrid.h"
#include "Application/Game/Enemy/EnemyBulletPool.h"
#include "Application/Game/Enemy/BossBarrierView.h"
#include "Application/Game/Enemy/EnemyIO.h"
#include "Application/Game/Effect/ShatterEffectManager.h"
#ifdef USE_IMGUI
#include "Application/Game/Enemy/EnemyListEditor.h"
#endif

/// <summary>
/// スポーンのルール。フェーズごとにGameSceneが渡す。EnemyManagerはフェーズを知らない。
/// </summary>
struct EnemySpawnRule {
    float interval = 1.0f;                 // スポーンの間隔（秒）
    int32_t perInterval = 0;               // 1回のスポーンで出そうとする数
    int32_t maxEnemies = 0;                // 同時に存在できる敵の最大数（全種類の合計）
    std::map<std::string, float> weights;  // 敵のIDごとの出現の重み（書いていない種類は0）
};

/// <summary>
/// 全敵の更新・描画・凍結・スポーンを担当する唯一の敵用IGameObject。
/// Playerを知らず、EnemyInputを受け取ってEnemyOutputを返す。
/// 敵の更新はUpdateEnemiesで行い、IGameObject::Updateでは行わない（GameSceneからの手動呼び出しとの重複を避ける）。
/// </summary>
class EnemyManager : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 敵一覧を読み込み、種類ごとの個体と見た目を事前に確保する。
    /// 一覧が不正、またはモデルが見つからないときは例外を投げる。
    /// </summary>
    /// <param name="modelManager">モデル取得用。コンストラクタの間だけ使い、保持しない。</param>
    /// <param name="fieldRadius">グリッドの範囲を決めるフィールド半径</param>
    /// <param name="bulletTextureHandle">敵の弾と敵の光の板と中ボスの弾の光の板に使う丸い絵のテクスチャのハンドル</param>
    /// <param name="whiteTextureHandle">中ボスの弾のモデルとレーザーの帯・芯と弾かれたときの盾に使う白いテクスチャのハンドル</param>
    /// <param name="beamFlowTextureHandle">中ボスのビームの外側の円柱に流す模様のテクスチャのハンドル（bossBeamFlow.png）</param>
    /// <param name="glowPlateModel">敵の光の板に使うXZ平面のモデル。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="shatterEffect">砕けた位置を伝える先。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="camera">今は使わない（中ボスの弾が画面の外で消えなくなったため。呼び出し側の変更を避けて引数だけ残してある）。</param>
    /// <param name="effectsManager">中ボスの攻撃のエフェクトの作成元。エンジンが所有し、このオブジェクトより長く生存する。</param>
    EnemyManager(GameEngine::ModelManager* modelManager, float fieldRadius, uint32_t bulletTextureHandle, uint32_t whiteTextureHandle, uint32_t beamFlowTextureHandle, GameEngine::Model* glowPlateModel, ShatterEffectManager* shatterEffect,
        const GameEngine::Camera* camera, GameEngine::EffectsManager* effectsManager);
    ~EnemyManager() override = default;

    /// <summary>
    /// 調整値の反映と、氷の殻の色の更新だけを行う。敵の更新はUpdateEnemiesで行う。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 使用中の敵と、凍結中の氷の殻と、凍っていない敵の光の板を描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 敵一覧の編集画面を表示する。USE_IMGUIのときだけ動く。
    /// </summary>
    void DebugUpdate() override;

    /// <summary>
    /// 全敵を1フレーム分更新する。スポーン、凍結の進行と行動、凍った敵との重なりの解消、プレイヤーとの接触、敵の弾の移動と被弾を処理する。
    /// 更新順に頼らないよう、プレイヤーの更新後にGameSceneが呼ぶ。
    /// </summary>
    /// <param name="input">プレイヤーの情報。保持しない。</param>
    /// <returns>プレイヤーが受けるダメージと押し戻し量</returns>
    EnemyOutput UpdateEnemies(const EnemyInput& input);

    /// <summary>
    /// 敵を撃破したときに呼ぶ関数を設定する。凍結の時間切れによる解放（倒れない）では呼ばれない。
    /// </summary>
    /// <param name="callback">撃破の情報を受け取る関数。呼び出し先がこのオブジェクトより長く生存する必要がある。</param>
    void SetDefeatCallback(const std::function<void(const EnemyDefeatInfo&)>& callback) { defeatCallback_ = callback; }

    /// <summary>
    /// スポーンのルールを設定する。重みは敵のIDで受け取り、ここで種類の番号に変換する。
    /// 出ている敵は消さない。タイマーは引き継ぐ。
    /// </summary>
    /// <param name="rule">新しいルール。保持しない。</param>
    void SetSpawnRule(const EnemySpawnRule& rule);

    /// <summary>
    /// 敵一覧を読み取り専用で取得する。フェーズ表の検証と編集画面が敵のIDを使う。
    /// </summary>
    const std::vector<EnemyDefinition>& GetDefinitions() const { return definitions_; }

    /// <summary>
    /// 使用中の敵の総数を取得する。フェーズ表の編集画面の目安に使う。
    /// </summary>
    int32_t GetActiveEnemyCount() const { return CountActiveEnemies(); }

    /// <summary>
    /// 円の範囲と重なる使用中の敵を集める。前フレームのグリッドを使い、位置は現在のものを判定する。
    /// </summary>
    /// <param name="center">円の中心（XZを使う）</param>
    /// <param name="radius">円の半径</param>
    /// <param name="out">結果。呼び出しのたびに空にしてから入れる</param>
    void CollectTargets(const Vector3& center, float radius, std::vector<EnemyTarget>& out);

    /// <summary>
    /// 円の範囲と重なる、凍っていない中ボス・大ボス（種類がBoss…）だけを集める。画面の外の分裂弾の当たりに使う。
    /// 雑魚と凍っているボスは入れない。グリッドは使わず、ボスの行だけを調べる。
    /// </summary>
    /// <param name="center">円の中心（XZを使う）</param>
    /// <param name="radius">円の半径</param>
    /// <param name="out">結果。呼び出しのたびに空にしてから入れる</param>
    void CollectOffscreenBossTargets(const Vector3& center, float radius, std::vector<EnemyTarget>& out);

    /// <summary>
    /// 標的が今も同じ敵として生きているかを確かめ、その現在位置を返す。
    /// </summary>
    /// <param name="target">確かめる標的</param>
    /// <param name="position">生きているときの現在位置</param>
    /// <returns>生きていればtrue。倒された、または別の敵として再利用されていればfalse</returns>
    bool GetTargetPosition(const EnemyTarget& target, Vector3& position) const;

    /// <summary>
    /// 自機の弾が当たった処理。凍っている敵は割って撃破する（破片を飛ばし、撃破を通知する）。
    /// 凍っていない敵は、中ボス以外は1発で凍らせる。中ボス（種類がBoss…）は、自機の弾（段数0）なら弾いて、当たった所に六角形の盾を一瞬光らせ、
    /// 分裂弾（段数1以上）なら凍りを1つ進めて白く光らせ、iceThresholdに届いたら凍らせる。敵一覧のbreakCountは参照しない（割れるのは1発）。
    /// </summary>
    /// <param name="target">当たった標的</param>
    /// <param name="chainId">発射元の自機の弾のID。撃破の通知に添える</param>
    /// <param name="generation">当たった弾の段数（自機の弾は0、分裂弾は1以上）</param>
    /// <param name="shotPosition">当たった弾の位置（中ボスに弾かれたとき、盾を出す向きに使う）</param>
    /// <param name="position">当たった敵の中心。標的が無効なら変えない</param>
    /// <returns>当てた結果</returns>
    ShotHitResult ApplyShotHit(const EnemyTarget& target, uint32_t chainId, uint32_t generation, const Vector3& shotPosition, Vector3& position);

    /// <summary>
    /// 中ボスを1体出す。出現位置は雑魚と同じ決め方。出ている中ボスの数は数えない（呼ぶ側が1体ずつ出す）。
    /// </summary>
    /// <param name="id">敵一覧の中ボスの行のID（種類がBoss…）</param>
    /// <param name="playerPosition">自機の位置（XZを使う）</param>
    /// <param name="fieldRadius">フィールドの半径（中心は原点）</param>
    /// <returns>出せたらtrue。IDがない、中ボスの種類でない、プールに空きがないときはfalse</returns>
    bool SpawnBoss(const std::string& id, const Vector3& playerPosition, float fieldRadius);

    /// <summary>
    /// 出ている中ボスを全て消す（デバッグのフェーズの飛び先用）。撃破の通知も破片も出さない。
    /// </summary>
    void RemoveBosses();

    /// <summary>
    /// 出ている中ボス（種類がBoss…。凍っている間も含む）の位置と見た目の大きさを返す。中ボスの目印に使う。
    /// </summary>
    /// <param name="outPosition">出ているときの中ボスの位置（足元。高さは0）</param>
    /// <param name="outVisualScale">出ているときの中ボスの見た目の大きさ（球の半径。体の高さはこの2倍）</param>
    /// <returns>中ボスが出ていればtrue。出ていなければ引数を変えずにfalse</returns>
    bool TryGetBossPosition(Vector3& outPosition, float& outVisualScale) const;

    /// <summary>
    /// 敵一覧のIDが大ボス（種類がBossFinal）の行かを返す。大ボスの登場の演出を始めるかの判定に使う（C9）。
    /// </summary>
    /// <param name="id">敵一覧の行のID</param>
    bool IsFinalBossId(const std::string& id) const;

    /// <summary>
    /// 出ている大ボス（倒して残している間も含む）の位置と見た目の大きさと、凍ったときの殻の半径を返す（C9の演出の位置に使う）。
    /// </summary>
    /// <param name="outPosition">大ボスの位置（足元。高さは0）</param>
    /// <param name="outVisualScale">見た目の大きさ（球の半径。体の中心の高さと同じ）</param>
    /// <param name="outShellRadius">凍ったときの氷の殻の半径</param>
    /// <returns>大ボスが出ていればtrue。出ていなければ引数を変えずにfalse</returns>
    bool TryGetFinalBoss(Vector3& outPosition, float& outVisualScale, float& outShellRadius) const;

    /// <summary>
    /// 大ボスの登場の演出で、床の下から昇る見た目を設定する（描画だけ。当たりと位置は変えない）。演出の外では(0, 1)にする。
    /// </summary>
    /// <param name="height">見た目の床からの高さのずれ（ワールド単位。負なら床の下）</param>
    /// <param name="scale">見た目の大きさの倍率（足元を中心に拡縮する。0で見えない）</param>
    void SetFinalBossRise(float height, float scale) {
        finalBossRiseHeight_ = height;
        finalBossRiseScale_ = scale;
    }

    /// <summary>
    /// 倒して残している大ボスがいるかを返す（撃破の演出の間）。
    /// </summary>
    bool HasHeldFinalBoss() const { return heldFinalBoss_ != nullptr; }

    /// <summary>
    /// 残している大ボスを白く光らせる（撃破の演出のひび）。中ボスに分裂弾が当たったときと同じ白く光る処理を使う。
    /// </summary>
    /// <param name="time">白く光る時間（秒。ゲームの時間で減る）</param>
    void FlashHeldFinalBoss(float time);

    /// <summary>
    /// 残している大ボスを砕いて使い終える（撃破の演出の終わり）。普段の割れる半径にradiusScaleを掛けた大きな破片を飛ばす。撃破の通知は出さない（とどめのときに出し済み）。
    /// </summary>
    /// <param name="radiusScale">破片の半径の倍率（普段の割れる半径に対する倍率）</param>
    void ShatterHeldFinalBoss(float radiusScale);

    /// <summary>
    /// 残している大ボス以外の使用中の敵を、全て割って使い終える（大ボスが砕けると同時に、残った雑魚が凍って割れる）。
    /// 破片は飛ばすが、撃破の通知（連鎖数・アイテム・フェーズ）は出さない。敵の弾と中ボスの弾も全て消す（レーザーは撃つ敵がいなくなると消える）。
    /// </summary>
    void ShatterAllEnemies();

    /// <summary>
    /// 雑魚の出現を止める（大ボスが砕けた後）。シーンを作り直すまで止めたまま。
    /// </summary>
    void StopSpawning() { isSpawnStopped_ = true; }

    /// <summary>
    /// デバッグのクリア（F8）用。出ている大ボスを、凍った大ボスにとどめを入れたのと同じように倒して残す（凍っていなければ凍らせてから）。
    /// 撃破の通知も、とどめと同じく1回出す。
    /// </summary>
    /// <returns>大ボスが出ていて倒せたらtrue。出ていない、またはもう倒して残しているときはfalse</returns>
    bool DefeatFinalBossForDebug();

private:
    /// <summary>
    /// 凍った大ボスにとどめが入ったときの処理。消さずに凍った姿のまま残し、撃破を1回だけ通知する（C9）。
    /// 残している間は更新も当たりもしない（凍りの時間が進まず、解けない）。
    /// </summary>
    /// <param name="enemy">倒した大ボス（凍っていること）</param>
    /// <param name="chainId">撃破の通知に添える連鎖のID</param>
    void HoldFinalBoss(Enemy* enemy, uint32_t chainId);

    /// <summary>
    /// 大ボスの登場の演出の、昇る見た目の行列を本体や光の板の行列へ掛ける（足元を中心に拡縮し、高さをずらす）。
    /// 大ボス以外と、演出の外（高さ0、大きさ1）はそのまま返す。
    /// </summary>
    /// <param name="enemy">描く敵</param>
    /// <param name="matrix">元の行列</param>
    Matrix4x4 ApplyFinalBossRise(const Enemy& enemy, const Matrix4x4& matrix) const;

private:
    /// <summary>
    /// 凍っていない中ボスに弾が当たった処理。自機の弾は弾いて当たった所に六角形の盾を一瞬光らせ、分裂弾は凍りを進めて白く光らせ、閾値に届いたら凍らせる。
    /// </summary>
    /// <param name="enemy">当たった中ボス（凍っていないこと）</param>
    /// <param name="generation">当たった弾の段数</param>
    /// <param name="shotPosition">当たった弾の位置（盾を出す向きに使う）</param>
    /// <returns>当てた結果（弾かれた、凍りが進んだ、凍らせた）</returns>
    ShotHitResult ApplyBossIceHit(Enemy* enemy, uint32_t generation, const Vector3& shotPosition);

    /// <summary>
    /// 中ボスが凍るまでに当てる分裂弾の数を求める（敵一覧のiceThresholdを切り上げ、1未満は1）。
    /// </summary>
    static int32_t GetIceThresholdCount(const EnemyDefinition& definition);

    /// <summary>
    /// 敵の行の番号（pools_とdefinitions_の並び）を求める。
    /// </summary>
    size_t GetPoolIndex(const Enemy& enemy) const;

    /// <summary>
    /// 分裂弾が当たった直後の白い光の残り時間をゲーム時間で減らし、中ボスの種類のマテリアルの色へ反映する。
    /// 中ボスはプール1体なので、種類のマテリアルの色を変えてよい。
    /// </summary>
    /// <param name="deltaTime">ゲーム時間の経過（秒）</param>
    void UpdateHitFlash(float deltaTime);

    /// <summary>
    /// 凍る前で凍りの進み具合が0より大きい中ボスの、足元からせり上がる殻の高さの倍率を求める（凍ったときの殻の高さに対する倍率）。
    /// 1発目でshellRiseStart_、閾値に届いたとき（凍ったとき）に1になる。間の伸び方はshellRisePower_で決める。
    /// </summary>
    /// <param name="enemy">中ボス</param>
    float CalculateShellRise(const Enemy& enemy) const;

    /// <summary>
    /// 凍る前の中ボスの、足元からせり上がる殻の行列を作る。凍ったときの殻と底をそろえ、縦に縮めた形にする。
    /// </summary>
    /// <param name="enemy">中ボス</param>
    Matrix4x4 MakeRisingShellMatrix(const Enemy& enemy) const;

private:
    /// <summary>
    /// 凍った敵を割って撃破する。破片を飛ばし、撃破を通知する。
    /// </summary>
    /// <param name="enemy">割る敵（凍っていること）</param>
    /// <param name="chainId">撃破の通知に添える連鎖のID</param>
    void ShatterEnemy(Enemy* enemy, uint32_t chainId);

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 敵一覧の行ごとの本体の動き（回る・転がる・揺れる）の調整値を、行の名前のサブグループで登録する。
    /// 初期値は行の名前で決め、決めていない行は0（動かない）。
    /// </summary>
    void RegisterMotionParameters();

    /// <summary>
    /// 敵一覧の各行に対して、個体の事前確保と見た目の準備を行う。
    /// </summary>
    void CreatePools(GameEngine::ModelManager* modelManager);

    /// <summary>
    /// 氷の殻の見た目（氷マテリアルと参照バッファ）を準備する。
    /// </summary>
    void CreateShell(GameEngine::ModelManager* modelManager);

    /// <summary>
    /// 敵の光の板のインスタンス領域を、全プールの合計数だけ確保する。
    /// </summary>
    /// <param name="textureHandle">板に貼る丸い絵のテクスチャ</param>
    void CreateGlow(uint32_t textureHandle);

    /// <summary>
    /// 凍っていない使用中の敵ごとに、光の板の行列と色を並べる。
    /// </summary>
    /// <returns>並べた板の数</returns>
    uint32_t BuildGlowInstances();

    /// <summary>
    /// 一定間隔で、プレイヤーの周囲の円周上に敵を出す。
    /// </summary>
    void SpawnEnemies(const EnemyInput& input, float deltaTime);

    /// <summary>
    /// 重みで種類を抽選して1体出す。重みが0の種類とプールに空きがない種類は外し、候補がなければ出さない。
    /// </summary>
    /// <returns>出せたらtrue</returns>
    bool SpawnOne(const EnemyInput& input);

    /// <summary>
    /// プレイヤーからspawnDistanceRange_の範囲の距離だけ離れた、フィールド内の出現位置を決める。
    /// 向きと距離を選び直しても収まらなければ、フィールド内でプレイヤーからいちばん遠い点にする。
    /// </summary>
    /// <param name="playerPosition">プレイヤーの位置（XZを使う）</param>
    /// <param name="limit">敵の中心を置ける、原点からの最大距離</param>
    /// <returns>出現位置（高さは0）</returns>
    Vector3 DecideSpawnPosition(const Vector3& playerPosition, float limit) const;

    /// <summary>
    /// 使用中の敵の総数を数える。
    /// </summary>
    int32_t CountActiveEnemies() const;

    /// <summary>
    /// 使用中の敵を集める。
    /// </summary>
    void CollectActiveEnemies();

    /// <summary>
    /// 各個体の凍結の時間と行動を更新する。
    /// </summary>
    /// <param name="attackSignal">このフレームの攻撃の予告と撃ち始めが書き込まれる</param>
    void UpdateEnemyBehaviors(const EnemyInput& input, float deltaTime, BossAttackSignal& attackSignal);

    /// <summary>
    /// 動いている敵と凍った敵の重なりを解消し、壁を回り込ませる。
    /// </summary>
    void ResolveWalls(const EnemyInput& input, float deltaTime);

    /// <summary>
    /// 敵をフィールドの円内へ収める。
    /// </summary>
    void ClampEnemiesToField(float fieldRadius);

    /// <summary>
    /// 凍った敵によるプレイヤーの押し戻しと、動く敵との接触ダメージを求める。
    /// </summary>
    void ResolvePlayerContact(const EnemyInput& input, EnemyOutput& output);

    /// <summary>
    /// 凍っていない使用中の敵の、本体の回る・転がる・揺れる角度をゲーム時間で進める。
    /// 出現し直した個体は、枠の番号でずらした角度から始め直す。
    /// </summary>
    /// <param name="deltaTime">ゲーム時間の経過（秒）</param>
    void UpdateMotions(float deltaTime);

    /// <summary>
    /// 本体の行列を作る。拡縮（縦の揺れを含む）→ 前後の軸の転がり → Y回転（移動の向き + 回る角度）→ 位置の順に掛ける。
    /// 縦の揺れでは底（モデルのy=-1）を地面に固定する。
    /// </summary>
    /// <param name="enemy">描く敵</param>
    /// <param name="poolIndex">敵一覧の行の番号（調整値を引く）</param>
    /// <param name="slot">プールの中の枠の番号（動きの状態を引く）</param>
    /// <returns>本体のワールド行列</returns>
    Matrix4x4 MakeBodyMatrix(const Enemy& enemy, size_t poolIndex, size_t slot) const;

private:
    // 種類ごとの見た目。同じ種類の個体は1つのマテリアルを共有する
    struct EnemyVisual {
        GameEngine::Model* model = nullptr;
        std::vector<GameEngine::RefBuffer> refBuffers;
        std::vector<GameEngine::Material> materials;
    };

    // 個体ごとの本体の動きの状態（角度はラジアン）
    struct EnemyMotionState {
        uint32_t serial = 0;    // この状態を始めた出現の連番。個体の連番と違えば出現し直したので始め直す
        float spinAngle = 0.0f; // Y軸まわりの回る角度
        float rollAngle = 0.0f; // 前後の軸（モデルのZ）まわりの転がる角度
        float bobPhase = 0.0f;  // 縦の揺れの位相
    };

    // 種類ごとの事前確保した個体
    struct EnemyPool {
        std::vector<std::unique_ptr<Enemy>> enemies;
        std::vector<EnemyMotionState> motions; // enemiesと同じ並びの、本体の動きの状態
        std::unique_ptr<EnemyVisual> visual;
        size_t searchStart = 0; // 空きを探し始める位置
    };

    // 敵一覧の行ごとの本体の動きの調整値
    struct EnemyMotionParam {
        float spinSpeed = 0.0f; // Y軸まわりに回る速さ（ラジアン/秒）
        float rollSpeed = 0.0f; // 前後の軸（モデルのZ）まわりに転がる速さ（ラジアン/秒）
        float bobAmount = 0.0f; // 縦の揺れの量（高さの倍率の振れ幅。0.06で1±0.06倍）
        float bobSpeed = 0.0f;  // 縦の揺れの速さ（ラジアン/秒）
    };

    /// <summary>
    /// プールから空いている個体を取り出す。空きがなければnullptr。
    /// </summary>
    Enemy* AcquireEnemy(EnemyPool& pool);

private:
    // 調整値
    Vector2 spawnDistanceRange_ = { 8.0f, 15.0f }; // プレイヤーからのスポーン距離の最小と最大
    float frozenDuration_ = 10.0f;   // 凍ってから解放までの時間（秒）
    float meltTime_ = 0.6f;          // 解放の直前に、殻が縮んで溶ける時間（秒）。0で溶ける表現なし
    float shellScale_ = 1.4f;       // 氷の殻の大きさ（見た目の大きさに対する倍率）
    Vector4 shellColor_ = { 0.6f, 0.85f, 1.0f, 1.0f }; // 氷の殻の色
    bool enableEnemyWall_ = false;       // 動く敵が凍った敵を押し出されて避けるか（密度が高いため既定では無効。後で重なりの対応を決める）
    bool enableWallPushPlayer_ = false;  // 凍った敵がプレイヤーを押し戻すか（同上）
    float slideStrength_ = 1.0f;     // 壁に真正面からぶつかったときの横滑りの強さ（移動速度に対する倍率）
    Vector4 glowColor_ = { 1.0f, 0.3f, 0.08f, 0.5f }; // 敵の光の板の色（全敵共通。加算で重ねる）
    float glowScale_ = 2.5f;         // 光の板の半径（見た目の大きさに対する倍率）
    float glowHeight_ = 0.3f;        // 光の板の高さ（敵の位置からのずらし。仮。体の中心0.4より少し下）
    std::vector<EnemyMotionParam> motionParams_; // 敵一覧の行ごとの本体の動き（definitions_と同じ並び。登録後は大きさを変えない）
    float shellRiseStart_ = 0.3f;    // 中ボスの凍りの進み具合が1発目のときの殻の高さ（凍ったときの殻の高さに対する倍率。底は地面に付けたまま）
    float shellRisePower_ = 1.0f;    // 殻の高さの伸び方（進み具合の割合の何乗か。1で等しく伸び、1より大きいと後半に大きく伸びる）
    float shellRiseWidth_ = 1.0f;    // せり上がる殻の横の大きさ（凍ったときの殻の横の大きさに対する倍率）
    float hitFlashTime_ = 0.08f;     // 中ボスに分裂弾が当たったときに白く光る時間（秒）

    // 定数
    static constexpr float kGridCellSize = 2.0f;     // グリッドのセルの一辺
    static constexpr float kGridMargin = 5.0f;       // グリッドの範囲をフィールド半径より広げる量
    static constexpr float kGridLag = 0.25f;         // グリッドが1フレーム古いことを補う検索の余白
    static constexpr int32_t kResolveIterations = 2; // 壁の重なりを解消する繰り返し回数
    static constexpr int32_t kMaxSpawnAttempts = 16; // 出現の向きと距離を選び直す上限回数
    inline static const char* kShellModelName = "sphere.obj"; // 氷の殻に使うモデル名
    inline static const char* kBulletModelName = "planeXZ.obj"; // 敵の弾の板に使うXZ平面のモデル名
    inline static const char* kBossBulletModelName = "bossBullet.gltf"; // 中ボスの弾（火の玉+尾）のモデル名
    inline static const char* kBarrierModelName = "bossBarrierHex.gltf"; // 中ボスに弾かれたときの六角形の盾の板のモデル名
    inline static const char* kBeamModelName = "bossBeamCylinder.gltf"; // 中ボスのレーザーの円柱のモデル名
    inline static const Vector4 kHitFlashColor = { 1.0f, 1.0f, 1.0f, 1.0f }; // 中ボスに分裂弾が当たったときの本体の色（白）
    inline static const char* kAddPassName = "WBOITAccumulatePass"; // 光の板を加算で描くパス
    static constexpr float kGoldenAngle = 2.39996323f; // 枠の番号ごとに動きの角度をずらす量（黄金角。ラジアン）

    // 状態
    std::vector<EnemyDefinition> definitions_;
    std::vector<EnemyPool> pools_;
    std::vector<Enemy*> active_;     // 使用中の個体（毎フレーム集め直す）
    std::vector<Enemy*> neighbors_;  // 範囲検索の結果（使い回す）
    float spawnTimer_ = 0.0f;
    float spawnInterval_ = 1.0f;         // 現在のルールのスポーン間隔（秒）
    int32_t spawnPerInterval_ = 0;       // 現在のルールの1回の数（ルールが来るまで出さない）
    int32_t maxEnemies_ = 0;             // 現在のルールの同時存在数の上限
    std::vector<float> spawnWeights_;    // 現在のルールの重み（pools_と同じ並び）
    std::vector<float> spawnCandidates_; // 抽選中の重み（使い回す）
    float maxEnemyRadius_ = 0.0f;    // 全種類の当たり半径の最大値
    EnemyGrid grid_;
    ShatterEffectManager* shatterEffect_ = nullptr; // 破砕の破片（所有しない）
    std::function<void(const EnemyDefeatInfo&)> defeatCallback_; // 撃破の通知先（GameSceneが設定する）
    uint32_t spawnCounter_ = 0;      // 出現させた敵の数（出現ごとの連番の採番に使う）
    std::unique_ptr<EnemyBulletPool> bulletPool_; // 敵の弾（敵へはEnemyContextのポインタで渡す）
    std::unique_ptr<BossBulletPool> bossBulletPool_; // 中ボスの弾（中ボスへはEnemyContextのポインタで渡す）
    std::unique_ptr<BossLaserPool> bossLaserPool_;   // 中ボスのレーザーと予告（中ボスへはEnemyContextのポインタで渡す）
    std::unique_ptr<BossBarrierView> barrierView_;  // 自機の弾が中ボスに弾かれた所の六角形の盾
    std::vector<float> hitFlashTimers_; // 行ごとの白く光る残り時間（秒。pools_と同じ並び。中ボスの行だけが使う）
    Enemy* heldFinalBoss_ = nullptr;     // 倒して凍った姿のまま残している大ボス（pools_が所有する。砕いたらnullptr。C9）
    float finalBossRiseHeight_ = 0.0f;   // 大ボスの昇る見た目の、床からの高さのずれ（登場の演出の間だけ0でない）
    float finalBossRiseScale_ = 1.0f;    // 大ボスの昇る見た目の大きさの倍率（登場の演出の間だけ1でない）
    bool isSpawnStopped_ = false;        // 雑魚の出現を止めたか（大ボスが砕けた後）

    // 描画
    GameEngine::WorldTransform drawTransform_; // 全個体で使い回す（行列は登録時に取り込まれる）
    GameEngine::Model* shellModel_ = nullptr;
    GameEngine::IceMaterial iceMaterial_;
    std::vector<GameEngine::RefBuffer> shellRefBuffers_;
    GameEngine::Model* glowPlateModel_ = nullptr;  // 光の板（シーンが所有する）
    GameEngine::WorldTransforms glowTransforms_;   // 光の板のインスタンス（全プールの合計数を確保）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;

#ifdef USE_IMGUI
    // 敵一覧の編集画面
    std::unique_ptr<EnemyListEditor> listEditor_;
#endif
};
