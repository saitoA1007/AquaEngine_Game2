#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include "DebugParameter.h"

/// <summary>
/// 効果音の種類。並びは名前と音量の配列の添字と同じ。
/// </summary>
enum class SoundEffect {
    kShot,       // 自機が撃った
    kShatter,    // 凍った雑魚が割れた・大ボスのひび
    kPlayerHit,  // 自機のHPが減った
    kItemGet,    // アイテムを取った
    kBossBreak,  // 中ボスが割れた・大ボスが砕けた
    kUiMove,     // 選んでいる項目が変わった
    kUiDecide,   // 決定・ポーズの開け閉め
    kWarning,    // 攻撃の予告の帯が出た
    kBossLaser,  // ボスがレーザーを撃ち始めた
    kCount,      // 種類の数
};

/// <summary>
/// 曲の種類。並びは名前と音量の配列の添字と同じ。
/// </summary>
enum class BgmTrack {
    kTitle, // タイトルの曲
    kGame,  // ゲームの曲
    kCount, // 種類の数
};

/// <summary>
/// ゲームの音（S1）。音のハンドル、音量の調整値、割れる音の間引き、曲を小さくする・消す処理を持つ。
/// TitleSceneとGameSceneが1つずつ所有する。鳴らすのはエンジンのAudioManagerで、鳴っている音はシーンをまたいで残るため、
/// 次のシーンはStartBgmで前の曲を止めてから流し始める。
/// 曲の大きさはグループ「BGM」の音量を変えて作る。時間は止まらない時間（FpsCounter::GetDeltaTime）で進める。
/// </summary>
class GameAudio {
public:
    /// <summary>
    /// 音のハンドルを取得し、調整値を登録し、音量グループを登録する。
    /// ファイルがない音はログを出し、以後は鳴らさない。
    /// </summary>
    GameAudio();

    /// <summary>
    /// 調整値を反映し、曲の大きさを目標へ近づけ、割れる音の間引きの時間を進める。シーンのUpdateで毎フレーム呼ぶ。
    /// </summary>
    void Update();

    /// <summary>
    /// 前の曲を止め、曲の大きさを普通に戻して、指定の曲を頭からループで流す。
    /// </summary>
    /// <param name="track">流す曲</param>
    void StartBgm(BgmTrack track);

    /// <summary>
    /// ポーズを開いたときに曲を小さくする。
    /// </summary>
    void LowerBgmForPause();

    /// <summary>
    /// ポーズを閉じたときに曲を普通の大きさへ戻す。
    /// </summary>
    void RestoreBgm();

    /// <summary>
    /// ゲームオーバーとクリアで、曲を少しずつ小さくする（流し続ける）。小さくし始めた後にもう一度呼んでも何もしない。
    /// </summary>
    void LowerBgmForEnding();

    /// <summary>
    /// 曲をtime秒で消す。今の大きさから消し始める。
    /// </summary>
    /// <param name="time">消えるまでの時間（秒。幕が閉じ切るまでの時間を渡す）</param>
    void FadeOutBgm(float time);

    /// <summary>
    /// 効果音を1回鳴らす。
    /// </summary>
    /// <param name="effect">鳴らす効果音</param>
    void PlaySe(SoundEffect effect);

    /// <summary>
    /// 雑魚が割れた音を鳴らす。前にこの関数で鳴らしてからshatterIntervalが過ぎるまでは鳴らさない。
    /// </summary>
    void PlayShatter();

private:
    // 曲の大きさの状態
    enum class BgmState {
        kNormal, // 普通
        kPaused, // ポーズ中（小さい）
        kEnding, // ゲームオーバーかクリア（小さい）
        kSilent, // シーンを出ていく（消える）
    };

private:
    /// <summary>
    /// 調整値をDebugParameterへ登録する。
    /// </summary>
    void RegisterDebugParameters();

    /// <summary>
    /// 効果音と曲のハンドルを取得する。
    /// </summary>
    void LoadSounds();

    /// <summary>
    /// 音のハンドルを取得する。エンジンは名前がないと0（別の音の正しいハンドル）を返すため、先にファイルがあるかを確かめる。
    /// </summary>
    /// <param name="folder">Resources/Soundsの下のフォルダ名</param>
    /// <param name="fileName">拡張子つきのファイル名</param>
    /// <returns>ファイルがなければ値なし</returns>
    static std::optional<uint32_t> FindSound(const char* folder, const char* fileName);

    /// <summary>
    /// 曲の大きさの状態を変え、今の大きさからtime秒で近づけ始める。
    /// </summary>
    void ChangeBgmState(BgmState state, float time);

    /// <summary>
    /// 今の状態で目標になる、曲の大きさの倍率を返す。
    /// </summary>
    float GetBgmTargetRatio() const;

    /// <summary>
    /// 曲の大きさの倍率を目標へ近づける。
    /// </summary>
    /// <param name="deltaTime">止まらない時間の経過（秒）</param>
    void UpdateBgmRatio(float deltaTime);

    /// <summary>
    /// グループの音量を、調整値と曲の大きさの倍率から設定する。
    /// </summary>
    void ApplyGroupVolumes() const;

private:
    // 定数
    static constexpr size_t kEffectCount = static_cast<size_t>(SoundEffect::kCount);
    static constexpr size_t kTrackCount = static_cast<size_t>(BgmTrack::kCount);

    // 取得名（拡張子つき）。調整値のキーにも使う。並びはSoundEffect・BgmTrackと同じ
    inline static constexpr std::array<const char*, kEffectCount> kEffectNames = {
        "Shot.wav", "Shatter.wav", "PlayerHit.wav", "ItemGet.wav", "BossBreak.wav",
        "UiMove.wav", "UiDecide.wav", "Warning.wav", "BossLaser.wav",
    };
    inline static constexpr std::array<const char*, kTrackCount> kTrackNames = { "BgmTitle.wav", "BgmGame.wav" };

    inline static const char* kSoundDirectory = "Resources/Sounds/"; // エンジンが起動時に読む音のフォルダ
    inline static const char* kEffectFolder = "SE";
    inline static const char* kTrackFolder = "BGM";
    inline static const char* kBgmGroup = "BGM"; // 音量グループの名前
    inline static const char* kSeGroup = "SE";
    inline static const char* kDebugName = "GameAudio";

    // 調整値（グループの音量。0〜1）
    float bgmGroupVolume_ = 0.5f; // 曲全体（効果音の邪魔をしない大きさ）（仮）
    float seGroupVolume_ = 0.8f;  // 効果音全体（仮）

    // 調整値（音ごとの音量。0〜1。並びはSoundEffect・BgmTrackと同じ）（仮）
    std::array<float, kEffectCount> effectVolumes_ = {
        0.4f, // Shot（何度も鳴るので小さめ）
        0.7f, // Shatter
        1.0f, // PlayerHit
        0.8f, // ItemGet
        1.0f, // BossBreak
        0.6f, // UiMove
        0.8f, // UiDecide
        0.8f, // Warning
        0.8f, // BossLaser
    };
    std::array<float, kTrackCount> trackVolumes_ = { 0.8f, 0.8f };

    // 調整値（曲の小ささと時間）
    float pauseBgmRatio_ = 0.35f;    // ポーズ中の曲の大きさ（普通に対する倍率）（仮）
    float endingBgmRatio_ = 0.35f;   // ゲームオーバー・クリアの曲の大きさ（普通に対する倍率）（仮）
    float pauseFadeTime_ = 0.15f;    // ポーズの開け閉めで曲の大きさが変わる時間（秒。ポーズ画面のフェードに合わせる）（仮）
    float endingFadeTime_ = 1.5f;    // ゲームオーバー・クリアで曲を小さくする時間（秒）（仮）

    // 調整値（割れる音の間引き）
    float shatterInterval_ = 0.06f;  // 雑魚が割れる音を鳴らしてから、次に鳴らせるまでの時間（秒）（仮）

    // 状態
    std::array<std::optional<uint32_t>, kEffectCount> effectHandles_; // ファイルがない音は値なし
    std::array<std::optional<uint32_t>, kTrackCount> trackHandles_;
    BgmState bgmState_ = BgmState::kNormal;
    float bgmRatio_ = 1.0f;          // 今の曲の大きさの倍率
    float fadeStartRatio_ = 1.0f;    // 近づけ始めたときの倍率
    float fadeDuration_ = 0.0f;      // 目標に着くまでの時間（秒）
    float fadeTimer_ = 0.0f;         // 近づけ始めてからの時間（秒）
    float shatterWaitTimer_ = 0.0f;  // 次に雑魚が割れる音を鳴らせるまでの残り（秒）

    // 調整値の機能
    std::unique_ptr<GameEngine::DebugParameter> debugParam_;
};
