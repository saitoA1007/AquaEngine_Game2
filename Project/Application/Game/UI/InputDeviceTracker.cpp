#include "pch.h"
#include "InputDeviceTracker.h"
#include "FPSCounter.h"
#ifdef USE_IMGUI
#include "ImguiManager.h"
#endif
using namespace GameEngine;

void InputDeviceTracker::RegisterCommands(InputCommand* inputCommand) {
    // キーボード・マウス: 移動（W・A・S・D）、決定（Space）、選択の上下（↑・↓）、撃つ（左ボタン）。押している間は触っているとみなす
    inputCommand->RegisterCommand(kKeyboardMouseCommand, {
        KeyBinding{ DIK_W }, KeyBinding{ DIK_A }, KeyBinding{ DIK_S }, KeyBinding{ DIK_D },
        KeyBinding{ DIK_SPACE }, KeyBinding{ DIK_UP }, KeyBinding{ DIK_DOWN },
        MouseBinding{ 0 } });

    // パッド: 決定（A）、十字キー、撃つ（右トリガー）。スティックはしきい値を調整できるよう、InputDeviceTrackerが直接読む
    inputCommand->RegisterCommand(kPadCommand, {
        PadButtonBinding{ XINPUT_GAMEPAD_A },
        PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN },
        PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT },
        PadTriggerBinding{ PadSide::kRight } });
}

InputDeviceTracker::InputDeviceTracker(InputCommand* inputCommand) : inputCommand_(inputCommand) {
    RegisterDebugParameters();

    // シーンに入った瞬間の位置を覚え、最初のフレームをマウスの動きと数えないようにする
    previousMousePosition_ = inputCommand_->GetMousePosition();
}

void InputDeviceTracker::RegisterDebugParameters() {
    debugParam_ = std::make_unique<DebugParameter>("InputDeviceTracker");
    debugParam_->Register("stickThreshold", stickThreshold_, 0);
    debugParam_->Register("padHoldTime", padHoldTime_, 1);
    debugParam_->Apply();
}

void InputDeviceTracker::Update() {
    debugParam_->ApplyIfDirty();

    // マウスの位置は毎フレーム覚え直すため、パッドの結果に関係なく両方を調べる
    bool isKeyboardMouseTouched = IsKeyboardMouseTouched();
    bool isPadTouched = IsPadTouched();

    // パッドの一瞬の反応で切り替わらないよう、パッドの入力が続いた時間を数える
    bool isPadHeld = UpdatePadHold(isPadTouched, isKeyboardMouseTouched);

    DrawDebugWindow(isPadTouched, isKeyboardMouseTouched);

    // 何も触っていないとき、両方を同じフレームに触ったときは、今の表示のまま変えない（行ったり来たりしないため）
    if (isKeyboardMouseTouched == isPadTouched) {
        return;
    }

    // キーボード・マウスは触ったその場で切り替える
    if (isKeyboardMouseTouched) {
        lastDevice_ = InputDevice::kKeyboardMouse;
        return;
    }

    // パッドは入力がpadHoldTime続いたときだけ切り替える
    if (isPadHeld) {
        lastDevice_ = InputDevice::kPad;
    }
}

bool InputDeviceTracker::UpdatePadHold(bool isPadTouched, bool isKeyboardMouseTouched) {
    // パッドの入力が途切れたか、キーボード・マウスを触ったら数え直す
    if (!isPadTouched || isKeyboardMouseTouched) {
        padHoldTimer_ = 0.0f;
        return false;
    }

    // タイトルやゲームオーバーで時間が止まっていても数えられるよう、止まらない時間で進める
    padHoldTimer_ += FpsCounter::GetDeltaTime();
    return padHoldTimer_ >= padHoldTime_;
}

void InputDeviceTracker::DrawDebugWindow(bool isPadTouched, bool isKeyboardMouseTouched) {
#ifdef USE_IMGUI
    // ImGuiのフォントは日本語の字形を持たないため、英語で出す
    const char* deviceName = lastDevice_ == InputDevice::kPad ? "Pad" : "KeyboardMouse";
    Vector2 leftStick = inputCommand_->GetLeftStick();
    Vector2 rightStick = inputCommand_->GetRightStick();

    ImGui::Begin("InputDeviceTracker");
    ImGui::Text("lastDevice: %s", deviceName);
    ImGui::Text("padHoldTimer: %.3f / %.3f", padHoldTimer_, padHoldTime_);
    ImGui::Text("leftStick: (%.3f, %.3f) length %.3f", leftStick.x, leftStick.y, leftStick.Length());
    ImGui::Text("rightStick: (%.3f, %.3f) length %.3f", rightStick.x, rightStick.y, rightStick.Length());
    ImGui::Text("stickThreshold: %.3f", stickThreshold_);
    ImGui::Text("DevicePad command: %s", inputCommand_->IsCommandActive(kPadCommand) ? "active" : "-");
    ImGui::Text("padTouched: %s", isPadTouched ? "yes" : "-");
    ImGui::Text("keyboardMouseTouched: %s", isKeyboardMouseTouched ? "yes" : "-");
    ImGui::End();
#else
    // 遊ぶ画面では何も出さない
    (void)isPadTouched;
    (void)isKeyboardMouseTouched;
#endif
}

bool InputDeviceTracker::IsKeyboardMouseTouched() {
    // マウスの位置が変わったら、マウスを触ったとみなす
    Vector2 mouse = inputCommand_->GetMousePosition();
    bool isMouseMoved = mouse.x != previousMousePosition_.x || mouse.y != previousMousePosition_.y;
    previousMousePosition_ = mouse;

    return isMouseMoved || inputCommand_->IsCommandActive(kKeyboardMouseCommand);
}

bool InputDeviceTracker::IsPadTouched() {
    if (inputCommand_->IsCommandActive(kPadCommand)) {
        return true;
    }

    // 左右どちらかのスティックをしきい値より倒していたら、パッドを触ったとみなす
    float leftLength = inputCommand_->GetLeftStick().Length();
    float rightLength = inputCommand_->GetRightStick().Length();
    return leftLength > stickThreshold_ || rightLength > stickThreshold_;
}
