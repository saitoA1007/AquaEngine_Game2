#pragma once
#include <cstdint>
#include <memory>
#include "IGameObject.h"
#include "Camera.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

/// <summary>
/// 中ボスの目印。自機のつらら核の形を、先を下へ向けた太い2Dの絵（水色の面と白い縁）にして、中ボスの頭の上に出す。
/// 絵の後ろには、水色の半透明のぼやけた光の輪を敷き、ゆっくり脈打たせる（大きさと濃さが周期的に変わる）。
/// 中ボスが画面の外にいるときは、同じ絵を画面の端に置き、先を中ボスの方へ向ける。端では右下の操作のパネルと左上のHPを避ける。
/// 中ボスが出たときに少し弾んで出て、頭の上ではゆっくり上下する。
/// Player・EnemyManagerを知らず、GameSceneから毎フレーム中ボスの有無と位置を受け取る。カメラは読むだけ。
/// 動きはゲームの時間で進める。
/// </summary>
class BossMarkerView : public GameEngine::IGameObject {
public:
    /// <summary>
    /// 光の輪・面・縁のスプライトを作り、調整値を登録する。カメラがなければ例外を投げる。
    /// </summary>
    /// <param name="camera">中ボスの画面の位置を求めるカメラ。シーンが所有し、このオブジェクトより長く生存する。</param>
    /// <param name="faceTextureHandle">面の画像（BossMarkerFace.png。白一色で形はアルファ）のハンドル</param>
    /// <param name="rimTextureHandle">縁の画像（BossMarkerRim.png。白一色で形はアルファ）のハンドル</param>
    /// <param name="glowTextureHandle">光の輪の画像（circle.png。縁がぼけた白い円。敵の光の板と同じ）のハンドル</param>
    BossMarkerView(const GameEngine::Camera* camera, uint32_t faceTextureHandle, uint32_t rimTextureHandle, uint32_t glowTextureHandle);
    ~BossMarkerView() override = default;

    /// <summary>
    /// 出たときの弾みと、上下の揺れと、光の輪の脈の時間を進める。中ボスがいなければ何もしない。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 中ボスがいて、表示する設定のときだけ、目印を置いて、光の輪・面・縁の順に描画キューへ登録する。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 中ボスの有無と位置を渡す。毎フレーム、GameSceneが呼ぶ。いなかった中ボスが出たときに、弾んで出る演出を始める。
    /// </summary>
    /// <param name="hasTarget">中ボスが出ているか</param>
    /// <param name="position">中ボスの位置（足元。hasTargetがfalseなら使わない）</param>
    /// <param name="visualScale">中ボスの見た目の大きさ（球の半径。体の高さはこの2倍。hasTargetがfalseなら使わない）</param>
    void SetTarget(bool hasTarget, const Vector3& position, float visualScale);

    /// <summary>
    /// 描くかどうかを設定する。ゲームの終わりにGameSceneが隠す。falseの間も状態は進む。
    /// </summary>
    /// <param name="isVisible">描くか</param>
    void SetVisible(bool isVisible) { isVisible_ = isVisible; }

private:
    // 画面の上の四角（px。左上と右下）
    struct ScreenRect {
        Vector2 min = { 0.0f, 0.0f };
        Vector2 max = { 0.0f, 0.0f };
    };

    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 頭の上の目印の調整値（高さ、揺れ、出るときの弾み、色）を登録する。
    /// </summary>
    void RegisterOverheadParameters();

    /// <summary>
    /// 画面の端の矢印の調整値（端からの距離、避ける四角）を登録する。
    /// </summary>
    void RegisterEdgeParameters();

    /// <summary>
    /// 光の輪の調整値（大きさ、脈の幅と速さ、色）を登録する。頭の上と画面の端の両方に使う。
    /// </summary>
    void RegisterGlowParameters();

    /// <summary>
    /// 目印の位置・向き・大きさを決めて、スプライトへ反映する。画面の中なら頭の上、外なら画面の端に置く。
    /// </summary>
    void PlaceMarker();

    /// <summary>
    /// 出たときの弾みの大きさの倍率を求める。0から始まり、1を越えてから1へ戻る（ease out back）。
    /// </summary>
    float CalcPopScale() const;

    /// <summary>
    /// 画面の中心から向きdirectionへ進んだ線が、画面の縁からedgeMargin内側の四角と交わる点を求める。
    /// </summary>
    /// <param name="direction">画面の中心から中ボスへの向き（px。長さは問わない。0でないこと）</param>
    Vector2 CalcEdgePoint(const Vector2& direction) const;

    /// <summary>
    /// 端の点が避ける四角の中に入っていたら、点が乗っている画面の縁に沿って、その四角の外の縁へ寄せる。
    /// </summary>
    /// <param name="point">画面の縁からedgeMargin内側の四角の上の点</param>
    /// <param name="rect">避ける四角（矢印の大きさの半分だけ広げたもの）</param>
    Vector2 PushOutOfRect(const Vector2& point, const ScreenRect& rect) const;

    /// <summary>
    /// 避ける四角を、矢印の大きさの半分だけ広げて返す。
    /// </summary>
    /// <param name="rect">調整値の四角</param>
    ScreenRect ExpandByIcon(const ScreenRect& rect) const;

    /// <summary>
    /// 光の輪・面・縁のスプライトへ、位置・大きさ・向き・色を反映する。光の輪は脈の分だけ大きさと濃さを変え、回さない。
    /// </summary>
    /// <param name="center">絵の中心（画面の座標）</param>
    /// <param name="size">絵の一辺（px）</param>
    /// <param name="angle">絵の向き（ラジアン。0で先が下）</param>
    void PlaceSprites(const Vector2& center, float size, float angle);

private:
    // 調整値（頭の上）
    float markerHeight_ = 0.8f;                        // 中ボスの体の上端から、目印の中心までの高さ（ワールド単位）（仮）
    float iconSize_ = 84.0f;                           // 頭の上の目印の一辺（px）（仮。C4d-2で56から約1.5倍）
    float bobAmount_ = 6.0f;                           // 上下の揺れの幅（px）（仮）
    float bobSpeed_ = 3.0f;                            // 上下の揺れの速さ（ラジアン/秒）（仮）
    float popTime_ = 0.35f;                            // 出たときに弾んで出る時間（秒）（仮）
    float popOvershoot_ = 3.0f;                        // 弾む大きさ（ease out backの強さ。3で最大およそ1.25倍）（仮）
    Vector4 faceColor_ = { 0.4f, 0.8f, 1.0f, 1.0f };   // 面の色（水色。自機の核と同じ）
    Vector4 rimColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };    // 縁の色（白。C4d-2で暗い紺から変えた）

    // 調整値（画面の端）
    float outsideMargin_ = -20.0f;                     // 目印の中心が画面の外かを調べる余白（px。負で画面の内側。中心が縁に近づいたら端へ移す）（仮）
    float edgeMargin_ = 40.0f;                         // 画面の縁から、端の矢印の中心までの距離（px）（仮）
    float edgeIconSize_ = 84.0f;                       // 端の矢印の一辺（px）（仮。C4d-2で56から約1.5倍）
    Vector2 hpAvoidMax_ = { 224.0f, 114.0f };          // 避ける左上の四角（HP）の右下の角（左上は画面の角）（仮。今のHPの表示に合わせた値）
    Vector2 panelAvoidMin_ = { 1028.0f, 502.0f };      // 避ける右下の四角（操作のパネル）の左上の角（右下は画面の角）（仮。今のパネルに合わせた値）

    // 調整値（光の輪）
    float glowSizeRatio_ = 1.5f;                       // 光の輪の直径（目印の一辺に対する割合）（仮）
    float glowPulseScale_ = 0.15f;                     // 脈で大きさが変わる幅（光の輪の直径に対する割合。±この分）（仮）
    float glowPulseAlpha_ = 0.15f;                     // 脈で濃さが変わる幅（アルファ。±この分）（仮）
    float glowPulseSpeed_ = 3.5f;                      // 脈の速さ（ラジアン/秒）（仮）
    Vector4 glowColor_ = { 0.4f, 0.8f, 1.0f, 0.45f };  // 光の輪の色（水色の半透明。2Dの絵は加算できないので通常の半透明）（仮）

    // 定数
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;
    static constexpr float kEdgeEpsilon = 0.5f;        // 点が画面の縁の上にあるとみなす距離（px）
    inline static const char* kDebugName = "BossMarkerView";

    // 状態
    bool hasTarget_ = false;                           // 中ボスが出ているか
    Vector3 targetPosition_ = { 0.0f, 0.0f, 0.0f };    // 中ボスの位置（足元）
    float targetVisualScale_ = 0.0f;                   // 中ボスの見た目の大きさ
    float popTimer_ = 0.0f;                            // 出てからの時間（秒）
    float bobPhase_ = 0.0f;                            // 上下の揺れの位相（ラジアン）
    float glowPhase_ = 0.0f;                           // 光の輪の脈の位相（ラジアン）
    bool isVisible_ = true;                            // 描くか

    // 参照（所有しない）
    const GameEngine::Camera* camera_ = nullptr;

    // 描画
    std::unique_ptr<GameEngine::Sprite> glow_;         // 光の輪（面の下に描く）
    std::unique_ptr<GameEngine::Sprite> face_;         // 面
    std::unique_ptr<GameEngine::Sprite> rim_;          // 縁（面の上に描く）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
