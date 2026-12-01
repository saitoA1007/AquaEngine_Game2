#include "pch.h"
#include "PhaseTableEditor.h"
#ifdef USE_IMGUI
#include "ImguiManager.h"
#include <exception>

namespace {
    // 画面の大きさと入力欄の幅（px）
    constexpr float kWindowWidth = 960.0f;     // 初めて開くときの画面の幅
    constexpr float kWindowHeight = 420.0f;    // 初めて開くときの画面の高さ
    constexpr float kTypeWidth = 80.0f;        // typeの入力欄の幅
    constexpr float kBossWidth = 90.0f;        // bossIdの入力欄の幅
    constexpr float kValueWidth = 70.0f;       // 数値の入力欄の幅

    // 現在のフェーズの行の背景色
    const ImVec4 kCurrentRowColor = ImVec4(0.20f, 0.45f, 0.75f, 0.65f);

    // 重み以外の列の数（番号、type、bossId、spawnInterval、spawnPerInterval、maxEnemies、毎秒の数、Jump）
    constexpr int32_t kFixedColumnCount = 8;
}

PhaseTableEditor::PhaseTableEditor(const std::string& filePath, const std::vector<EnemyDefinition>& definitions)
    : filePath_(filePath), definitions_(definitions) {
    Reload();
}

void PhaseTableEditor::Apply() {
    std::string error;
    if (!PhaseTableIO::Validate(editing_, definitions_, error)) {
        message_ = "not applied: " + error;
        return;
    }
    NotifyApply();
    message_ = "applied (not saved)";
}

void PhaseTableEditor::Save() {
    std::string error;
    if (!PhaseTableIO::Validate(editing_, definitions_, error)) {
        message_ = "not saved: " + error;
        return;
    }
    PhaseTableIO::Save(filePath_, editing_);
    NotifyApply();
    message_ = "saved (applied to the current phase)";
}

void PhaseTableEditor::Reload() {
    try {
        editing_ = PhaseTableIO::Load(filePath_, definitions_);
    } catch (const std::exception& e) {
        message_ = std::string("load failed: ") + e.what();
        return;
    }
    // コンストラクタから呼ぶときは通知先がまだないため、何も反映しない
    NotifyApply();
    message_ = "loaded";
}

void PhaseTableEditor::NotifyApply() const {
    if (applyCallback_) {
        applyCallback_(editing_);
    }
}

void PhaseTableEditor::Draw(int32_t phase, int32_t activeEnemyCount, const std::string& bossStatus) {
    ImGui::SetNextWindowSize(ImVec2(kWindowWidth, kWindowHeight), ImGuiCond_FirstUseEver);
    ImGui::Begin("PhaseTable");

    DrawSummary(phase, activeEnemyCount, bossStatus);
    ImGui::Separator();
    DrawButtons();
    ImGui::Separator();

    // 表が読み込めていないときは編集できない
    if (!editing_.phases.empty()) {
        DrawTable(phase);
    }

    ImGui::End();
}

void PhaseTableEditor::DrawSummary(int32_t phase, int32_t activeEnemyCount, const std::string& bossStatus) const {
    ImGui::Text("phase: %d", phase);
    ImGui::TextUnformatted(bossStatus.c_str());
    ImGui::Text("active enemies: %d", activeEnemyCount);
}

void PhaseTableEditor::DrawButtons() {
    if (ImGui::Button("Apply")) {
        Apply();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save")) {
        Save();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload")) {
        Reload();
    }
    ImGui::TextUnformatted(message_.c_str());
}

void PhaseTableEditor::DrawTable(int32_t currentPhase) {
    ImGui::TextUnformatted("enemy id columns are weights (0 = does not spawn). bosses only appear by bossId");

    // 重みの列は中ボス以外の行だけ
    int32_t weightColumnCount = 0;
    for (const EnemyDefinition& def : definitions_) {
        if (!EnemyDefinitionIO::IsBossKind(def.kind)) {
            ++weightColumnCount;
        }
    }
    int32_t columnCount = kFixedColumnCount + weightColumnCount;
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit
        | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY;
    if (!ImGui::BeginTable("phases", columnCount, flags)) {
        return;
    }

    SetUpColumns();
    for (int32_t phase = 1; phase <= static_cast<int32_t>(editing_.phases.size()); ++phase) {
        DrawRow(phase, phase == currentPhase);
    }

    ImGui::EndTable();
}

void PhaseTableEditor::SetUpColumns() const {
    // スクロールしても、見出しの行と番号の列は残す
    ImGui::TableSetupScrollFreeze(1, 1);

    ImGui::TableSetupColumn("#");
    ImGui::TableSetupColumn("type");
    ImGui::TableSetupColumn("bossId");
    ImGui::TableSetupColumn("spawnInterval");
    ImGui::TableSetupColumn("spawnPerInterval");
    ImGui::TableSetupColumn("maxEnemies");
    for (const EnemyDefinition& def : definitions_) {
        if (EnemyDefinitionIO::IsBossKind(def.kind)) {
            continue;
        }
        ImGui::TableSetupColumn(def.id.c_str());
    }
    ImGui::TableSetupColumn("per sec");
    ImGui::TableSetupColumn("jump");
    ImGui::TableHeadersRow();
}

void PhaseTableEditor::DrawRow(int32_t phase, bool isCurrent) {
    PhaseRow& row = editing_.phases[static_cast<size_t>(phase - 1)];

    ImGui::TableNextRow();
    if (isCurrent) {
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, ImGui::GetColorU32(kCurrentRowColor));
    }
    // 行ごとに同じ名前の入力欄があるため、行の番号でIDを分ける
    ImGui::PushID(phase);

    ImGui::TableNextColumn();
    ImGui::Text("%d", phase);

    ImGui::TableNextColumn();
    DrawTypeCombo(row.type);

    ImGui::TableNextColumn();
    DrawBossCombo(row.bossId);

    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(kValueWidth);
    ImGui::DragFloat("##spawnInterval", &row.spawnInterval, 0.01f, 0.05f, 60.0f);

    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(kValueWidth);
    ImGui::DragInt("##spawnPerInterval", &row.spawnPerInterval, 1.0f, 0, 1000);

    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(kValueWidth);
    ImGui::DragInt("##maxEnemies", &row.maxEnemies, 1.0f, 0, 10000);

    // 重みは敵一覧の中ボス以外の全種類を並べる。書いていない種類は0として表示する（中ボスは重みを持てない）
    for (const EnemyDefinition& def : definitions_) {
        if (EnemyDefinitionIO::IsBossKind(def.kind)) {
            continue;
        }
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(kValueWidth);
        ImGui::PushID(def.id.c_str());
        ImGui::DragFloat("##weight", &row.weights[def.id], 0.05f, 0.0f, 1000.0f);
        ImGui::PopID();
    }

    // 毎秒の数（間隔が0以下は計算しない）
    ImGui::TableNextColumn();
    if (row.spawnInterval > 0.0f) {
        ImGui::Text("%.2f", static_cast<float>(row.spawnPerInterval) / row.spawnInterval);
    } else {
        ImGui::TextUnformatted("-");
    }

    // 指定したフェーズへ飛ぶ（デバッグ用）。編集中の写しではなく、反映済みの表の行へ移る
    ImGui::TableNextColumn();
    if (ImGui::Button("Jump") && jumpCallback_) {
        jumpCallback_(phase);
    }

    ImGui::PopID();
}

void PhaseTableEditor::DrawTypeCombo(PhaseType& type) const {
    ImGui::SetNextItemWidth(kTypeWidth);
    if (!ImGui::BeginCombo("##type", PhaseTableIO::ToString(type))) {
        return;
    }
    const PhaseType kTypes[] = { PhaseType::kNormal, PhaseType::kBonus, PhaseType::kBoss };
    for (PhaseType candidate : kTypes) {
        if (ImGui::Selectable(PhaseTableIO::ToString(candidate), candidate == type)) {
            type = candidate;
        }
    }
    ImGui::EndCombo();
}

void PhaseTableEditor::DrawBossCombo(std::string& bossId) const {
    ImGui::SetNextItemWidth(kBossWidth);
    if (!ImGui::BeginCombo("##bossId", bossId.c_str())) {
        return;
    }
    for (const EnemyDefinition& def : definitions_) {
        if (!EnemyDefinitionIO::IsBossKind(def.kind)) {
            continue;
        }
        if (ImGui::Selectable(def.id.c_str(), def.id == bossId)) {
            bossId = def.id;
        }
    }
    ImGui::EndCombo();
}
#endif
