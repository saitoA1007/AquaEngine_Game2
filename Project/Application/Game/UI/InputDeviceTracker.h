#pragma once
#include <memory>
#include "InputCommand.h"
#include "DebugParameter.h"
#include "Vector2.h"

// 最後に触った入力の種類
enum class InputDevice {
    kKeyboardMouse,  // キーボードとマウス
    kPad,            // パッド
};

/// <summary>
/// 最後に触った入力（キーボード・マウスかパッドか）を毎フレーム判定して覚える。
/// 最後の入力はstaticのメンバで持ち、シーンをまたいでも残す（タイトルをパッドで始めたらゲームもパッドの表示から）。
/// 起動時はキーボード・マウス。狙いの入力（Playerの狙いの切り替え）とは別に判定する。
/// </summary>
class InputDeviceTracker {
public:
    /// <summary>
    /// 判定用の入力コマンドを登録する。InputCommandは全シーンで共有され、同じ名前は上書きされるため、
    /// TitleSceneとGameSceneの両方のInputRegisterCommandから呼ぶ。
    /// </summary>
    /// <param name="inputCommand">登録先。シーンが所有する。</param>
    static void RegisterCommands(GameEngine::InputCommand* inputCommand);

    /// <summary>
    /// 最後に触った入力の種類。
    /// </summary>
    static InputDevice GetLastDevice() { return lastDevice_; }

public:
    /// <summary>
    /// 調整値を登録し、今のマウスの位置を覚える（シーンに入った瞬間をマウスの動きと数えないため）。
    /// </summary>
    /// <param name="inputCommand">入力の取得用。シーンが所有し、このオブジェクトより長く生存する。</param>
    explicit InputDeviceTracker(GameEngine::InputCommand* inputCommand);
    ~InputDeviceTracker() = default;

    /// <summary>
    /// そのフレームに触った入力を調べ、最後の入力を更新する。シーンのUpdateで毎フレーム呼ぶ。
    /// キーボード・マウスは触ったその場で切り替える。パッドはパッドの入力がpadHoldTime続いたときだけ切り替える。
    /// キーボード・マウスとパッドを同じフレームに触ったときは、今の入力のまま変えない。
    /// USE_IMGUIのときは、判定の中身をImGuiのウィンドウ「InputDeviceTracker」に出す。
    /// </summary>
    void Update();

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// そのフレームにキーボードかマウスを触ったか。キー・左ボタンの押下と、マウスの位置の変化を見る。
    /// </summary>
    bool IsKeyboardMouseTouched();

    /// <summary>
    /// そのフレームにパッドを触ったか。ボタン・トリガーの押下と、左右のスティックの倒れを見る。
    /// </summary>
    bool IsPadTouched();

    /// <summary>
    /// パッドの入力が続いている時間を数え、padHoldTimeに届いたかを返す。
    /// パッドの入力が途切れたか、キーボード・マウスを触ったら数え直す。
    /// </summary>
    /// <param name="isPadTouched">このフレームにパッドを触ったか。</param>
    /// <param name="isKeyboardMouseTouched">このフレームにキーボードかマウスを触ったか。</param>
    /// <returns>パッドの入力がpadHoldTime以上続いていればtrue。</returns>
    bool UpdatePadHold(bool isPadTouched, bool isKeyboardMouseTouched);

    /// <summary>
    /// 判定の中身をImGuiのウィンドウに出す（ちらつきの原因を確かめるため）。USE_IMGUIのときだけ動く。
    /// </summary>
    /// <param name="isPadTouched">このフレームにパッドを触ったか。</param>
    /// <param name="isKeyboardMouseTouched">このフレームにキーボードかマウスを触ったか。</param>
    void DrawDebugWindow(bool isPadTouched, bool isKeyboardMouseTouched);

private:
    // 調整値
    float stickThreshold_ = 0.5f;  // パッドを触ったとみなすスティックの倒し量（0〜1。仮）
    float padHoldTime_ = 0.2f;     // パッドへ切り替えるまでに、パッドの入力が続く必要がある時間（秒。仮）

    // 定数
    inline static const char* kKeyboardMouseCommand = "DeviceKeyboardMouse";  // キーボード・マウスの判定用のコマンド名
    inline static const char* kPadCommand = "DevicePad";                      // パッドの判定用のコマンド名

    // 状態
    inline static InputDevice lastDevice_ = InputDevice::kKeyboardMouse;  // 最後に触った入力（シーンをまたいで残す）
    Vector2 previousMousePosition_ = { 0.0f, 0.0f };                     // 前のフレームのマウスの位置（ウィンドウ座標）
    float padHoldTimer_ = 0.0f;                                          // パッドの入力が続いている時間（秒。止まらない時間で数える）

    // 参照（所有しない）
    GameEngine::InputCommand* inputCommand_ = nullptr;

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
