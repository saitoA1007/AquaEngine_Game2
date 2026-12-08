#pragma once
#include <functional>
#include <memory>
#include <optional>
#include "IGameObject.h"
#include "InputCommand.h"
#include "DebugParameter.h"
#include "Camera.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Application/Game/Player/PlayerStats.h"
#include "Application/Game/Field/Field.h"
#include "Application/Game/Player/PlayerView.h"
#include "Application/Game/Player/AimMarkerView.h"
#include "Application/Game/Player/PlayerShadowView.h"

/// <summary>
/// プレイヤー。移動、フィールド内への制限、狙いの向きの決定、照準の表示、弾の発射の指示を行う。
/// 弾はコールバックで1発ずつ通知するだけで、弾と敵の中身は知らない。
/// </summary>
class Player : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 見た目・入力・フィールド・強化値・カメラを参照する。
    /// </summary>
    /// <param name="viewAssets">自機の見た目（核と枠）と照準マークに使うモデルと画像。モデルは管理クラスが所有する。</param>
    /// <param name="inputCommand">入力機能。シーンが所有する。</param>
    /// <param name="field">移動制限に使うフィールド。GameObjectManagerが所有し、シーン終了まで有効。</param>
    /// <param name="stats">移動速度などの強化値。GameSceneが所有する。</param>
    /// <param name="camera">マウスの位置から狙いの向きを求めるカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    Player(const PlayerViewAssets& viewAssets, GameEngine::InputCommand* inputCommand, const Field* field, const PlayerStats* stats, const GameEngine::Camera* camera);
    ~Player() override = default;

    void Initialize() override;

    /// <summary>
    /// 入力から移動方向を作り、位置を更新してフィールド内へ収める。
    /// </summary>
    void Update() override;

    void Draw() override;

    /// <summary>
    /// 現在位置を取得する。
    /// </summary>
    const Vector3& GetPosition() const { return position_; }

    /// <summary>
    /// 自機の半径を取得する。
    /// </summary>
    float GetRadius() const { return radius_; }

    /// <summary>
    /// 「弾+1」を1個取ったことを伝える。弾数が上限なら何もしない。
    /// </summary>
    void AddShotCountItem();

    /// <summary>
    /// 「CT-」を1個取ったことを伝える。クールタイムが下限なら何もしない。
    /// </summary>
    void AddCooldownItem();

    /// <summary>
    /// 取ったアイテムの数を入れ直す（大ボス戦から始め直すときに、着いた時の数へ戻す）。保存する基準の値は変えない。
    /// </summary>
    /// <param name="shotCountItems">取った「弾+1」の数</param>
    /// <param name="cooldownItems">取った「CT-」の数</param>
    void SetItemCounts(int32_t shotCountItems, int32_t cooldownItems);

    /// <summary>
    /// 取った「弾+1」の数を返す。
    /// </summary>
    int32_t GetShotCountItems() const { return shotCountItems_; }

    /// <summary>
    /// 取った「CT-」の数を返す。
    /// </summary>
    int32_t GetCooldownItems() const { return cooldownItems_; }

    /// <summary>
    /// 1回に撃つ弾の数が上限に達しているかを返す。
    /// </summary>
    bool IsShotCountMaxed() const;

    /// <summary>
    /// 撃つクールタイムが下限に達しているかを返す。
    /// </summary>
    bool IsCooldownMinimized() const;

    /// <summary>
    /// 入力の有効・無効を切り替える。falseの間は弾を撃たず、移動もしない（開始のワンクッションとゲームの終わり）。
    /// 戻した後は、撃つ入力を一度離すまで撃ち始めない。
    /// </summary>
    /// <param name="isEnabled">入力を受け付けるか</param>
    void SetInputEnabled(bool isEnabled);

    /// <summary>
    /// 開始のワンクッションで、核と枠を大きさ0から弾ませて現す（PlayerView::PlayAppear）。
    /// </summary>
    void PlayAppear() { playerView_.PlayAppear(); }

    /// <summary>
    /// ゲームオーバーで核が砕けたことにする。以後、核・枠・丸影・照準を描かない（シーンを作り直すまで戻さない）。
    /// </summary>
    void Shatter() { isShattered_ = true; }

    /// <summary>
    /// 弾を1発撃つたびに呼ぶ関数を設定する。引数は撃ち出す位置と進む向き（xがワールドのX、yがワールドのZ。長さ1）。
    /// </summary>
    /// <param name="callback">呼び出し先がプレイヤーより長く生存する必要がある。</param>
    void SetShotCallback(const std::function<void(const Vector3&, const Vector2&)>& callback) { shotCallback_ = callback; }

    /// <summary>
    /// 1回撃つごとに1回呼ぶ関数を設定する（扇の弾の数によらない。撃つ音に使う）。
    /// </summary>
    /// <param name="callback">呼び出し先がプレイヤーより長く生存する必要がある。</param>
    void SetFireCallback(const std::function<void()>& callback) { fireCallback_ = callback; }

    /// <summary>
    /// 現在のHPを取得する。
    /// </summary>
    int32_t GetHp() const { return hp_; }

    /// <summary>
    /// 無敵時間中かを返す。
    /// </summary>
    bool IsInvincible() const { return invincibleTimer_ > 0.0f; }

    /// <summary>
    /// ダメージを受ける。無敵時間中は何もしない。受けたら無敵時間を始め、自機を一瞬白く光らせる。
    /// </summary>
    /// <param name="damage">減らすHP</param>
    /// <returns>実際にHPが減ったらtrue。無敵時間中やダメージ0ならfalse</returns>
    bool TakeDamage(int32_t damage);

    /// <summary>
    /// HPを回復する。最大HPを超えない。無敵時間と見た目は変えない。
    /// </summary>
    /// <param name="amount">増やすHP</param>
    /// <returns>実際にHPが増えたらtrue。最大HPのときや回復量0ならfalse</returns>
    bool Heal(int32_t amount);

    /// <summary>
    /// 初期HP（最大HP）を取得する。
    /// </summary>
    int32_t GetMaxHp() const { return initialHp_; }

    /// <summary>
    /// 外から押し戻される。フィールド内に収め、見た目の位置も更新する。
    /// </summary>
    /// <param name="offset">押し戻す量（XZを使う）</param>
    void ApplyPushback(const Vector3& offset);

private:
    // 狙いを最後に決めた入力
    enum class AimDevice {
        kStick, // パッドの右スティック（開始直後もこちら。初期の向きを保つ）
        kMouse, // マウス
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 実際に1回に撃つ弾の数。基準の数に取ったアイテムの数を足し、上限で抑える。
    /// </summary>
    int32_t GetEffectiveShotCount() const;

    /// <summary>
    /// 実際のクールタイム（秒）。基準の時間からアイテムの分を引き、下限で抑える。
    /// </summary>
    float GetEffectiveCooldownTime() const;

    /// <summary>
    /// 弾数の上限。調整値を、1以上kMaxShotCount以下に抑えて返す。
    /// </summary>
    int32_t GetShotCountLimit() const;

    /// <summary>
    /// 移動入力を長さ1以内のXZ方向として返す。画面上がワールド+Z。
    /// </summary>
    Vector3 GetMoveDirection() const;

    /// <summary>
    /// 最後に動かした方（右スティックかマウス）で狙いの向きを決める。
    /// マウスのときは、マウスが止まっていても、指している地点へ毎フレーム向き直す。
    /// </summary>
    void UpdateAim();

    /// <summary>
    /// マウスの位置から、指している地点と、ゲーム画面の中にあるかを調べ直す。
    /// </summary>
    /// <param name="mousePosition">マウスの位置（ウィンドウのクライアント座標）</param>
    void UpdateMouseTarget(const Vector2& mousePosition);

    /// <summary>
    /// ゲーム画面の座標が指している、弾の高さの平面上の地点を求める。
    /// </summary>
    /// <param name="screenPosition">ゲーム画面の座標</param>
    /// <returns>光線が平面と交わらなければ値なし</returns>
    std::optional<Vector3> FindAimPoint(const Vector2& screenPosition) const;

    /// <summary>
    /// 自機から指定の地点へ、狙いの向きを向ける。自機の真上の地点なら変えない。
    /// </summary>
    /// <param name="point">狙う地点</param>
    void AimAtPoint(const Vector3& point);

    /// <summary>
    /// クールタイムを進め、撃つ入力を押している間はクールタイムごとに撃つ。
    /// </summary>
    void UpdateShooting(float deltaTime);

    /// <summary>
    /// 1回分の弾を撃つ。2発以上なら、狙いの向きを中心にした扇形に広げる。
    /// </summary>
    void FireShots();

    /// <summary>
    /// 照準マークを描く。マウスなら指している地点、パッドなら自機から狙いの向きへ一定距離の地点。
    /// 入力が無効の間は描かない。
    /// </summary>
    void DrawAimMarker();

    /// <summary>
    /// 当たり判定と同じ大きさの丸影を、自機の真下の地面に描く。点滅中やゲームの終わりでも消さない
    /// （ゲームオーバーで核が砕けたときだけは、Drawが自機と一緒に消す）。
    /// </summary>
    void DrawShadow();

    /// <summary>
    /// 自機の見た目の状態を進める。
    /// </summary>
    void UpdatePlayerView(float deltaTime);

private:
    // 調整値
    float radius_ = 0.5f; // 自機の半径（境界の余白。見た目の大きさはPlayerViewの調整値）
    float shotCooldownTime_ = 0.3f;   // 撃ってから次に撃てるまでの時間（秒）
    int32_t shotCount_ = 1;           // 1回に撃つ弾の数
    float shotSpreadAngleDeg_ = 10.0f; // 2発以上撃つときの、隣の弾との角度（度）
    int32_t initialHp_ = 3;        // 初期HP
    float invincibleTime_ = 1.0f;  // 被弾後の無敵時間（秒）（仮）
    float blinkInterval_ = 0.1f;   // 無敵時間中の点滅の間隔（秒）。この間隔ごとに描画する・しないを切り替える
    float padAimDistance_ = 6.0f;  // パッドのときの照準マークの、自機からの距離

    // 調整値（アイテム）
    int32_t maxShotCount_ = 8;      // アイテムで増える弾数の上限
    float cooldownStep_ = 0.02f;    // 「CT-」1個で減るクールタイム（秒）
    float minCooldownTime_ = 0.05f; // アイテムで減るクールタイムの下限（秒）

    // 定数
    static constexpr float kStickThreshold = 0.2f; // スティックを入力として扱う最小の倒し量（入力コマンドの閾値に合わせる）
    static constexpr int32_t kMaxShotCount = 32;   // 1回に撃てる弾の数の上限
    static constexpr float kCooldownTolerance = 0.0001f; // クールタイムが下限に達したとみなす誤差（秒）
    inline static const char* kShootMouseCommand = "ShootMouse"; // 撃つ入力コマンドの名前（GameSceneが登録する）
    inline static const char* kShootPadCommand = "ShootPad";

    // 状態
    Vector3 position_ = { 0.0f, 0.5f, 0.0f }; // XZは平面上の位置、Yは球が地面に接する高さ
    int32_t hp_ = 0;                          // 現在のHP
    float invincibleTimer_ = 0.0f;            // 無敵時間の残り（秒）
    bool isInputEnabled_ = true;              // 撃つ入力を受け付けるか
    bool waitReleaseBeforeShot_ = false;      // 入力を戻した後、撃つ入力を離すまで撃たないか
    bool isShattered_ = false;                // ゲームオーバーで核が砕けたか（自機の見た目・丸影・照準を描かない）
    float cooldownTimer_ = 0.0f;              // 次に撃てるまでの残り（秒）
    int32_t shotCountItems_ = 0;              // 取った「弾+1」の数（保存する基準の値は変えない）
    int32_t cooldownItems_ = 0;               // 取った「CT-」の数
    Vector2 aimDirection_ = { 0.0f, 1.0f };   // 狙いの向き（xがワールドのX、yがワールドのZ。長さ1。初期は画面の上）
    Vector2 previousMousePosition_ = { 0.0f, 0.0f }; // 前のフレームのマウスの位置（動いたかの判定に使う）
    AimDevice aimDevice_ = AimDevice::kStick; // 狙いを最後に決めた入力
    std::optional<Vector3> mouseAimPoint_;    // マウスが指している地点（ゲーム画面が表示されていなければ値なし）
    bool isMouseOnGameScreen_ = false;        // マウスがゲーム画面の中にあるか

    // 参照（所有しない）
    GameEngine::InputCommand* inputCommand_ = nullptr;
    const Field* field_ = nullptr;
    const PlayerStats* stats_ = nullptr;
    const GameEngine::Camera* camera_ = nullptr;
    std::function<void(const Vector3&, const Vector2&)> shotCallback_; // 発射の通知先（GameSceneが設定する）
    std::function<void()> fireCallback_; // 1回撃ったことの通知先（GameSceneが設定する）

    // 描画
    PlayerView playerView_;   // 自機の見た目（浮いた核と回る枠）。差し替え可能
    AimMarkerView aimMarkerView_; // 照準マークの見た目
    PlayerShadowView shadowView_; // 当たり判定を示す丸影の見た目

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
