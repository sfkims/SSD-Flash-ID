#include "gui/pages/FlashPage.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"

#include <algorithm>

void CFlashPage::Draw(const SDriveState& state) {
    if (!state.flash && !state.report.error.empty()) {
        DrawMessage(Tr("This drive cannot be read", "Этот диск прочитать нельзя"), state.report.error);
        return;
    }

    if (!pPlatform->IsElevated()) {
        DrawMessage(Tr("Administrator rights are needed", "Нужны права администратора"), Tr("Without them Windows does not allow reading the Flash ID. The other tabs work anyway.", "Без них Windows не дает прочитать Flash ID. Остальные вкладки работают и так."));
        return;
    }

    if (!state.flash) {
        DrawMessage(Tr("The Flash ID has not been read yet", "Flash ID еще не прочитан"), Tr("Press the green button. Files on the drive are not touched.", "Нажмите зеленую кнопку. Файлы на диске не затрагиваются."));
        return;
    }

    if (!state.flash->result) {
        DrawMessage(Tr("The Flash ID was not read", "Не удалось прочитать Flash ID"), state.flash->result.Error());
        return;
    }
    DrawBanks(*state.flash);
}

void CFlashPage::DrawMessage(const char* pTitle, const std::string& text) {
    CWidgets::Title(pTitle, 27.0f);
    CWidgets::Wrapped(text, CTheme::kMuted);
}

bool CFlashPage::IsUniform(const SFlashReport& flash) {
    const std::vector<SFlashBank>& banks = flash.flash.banks;
    return std::all_of(banks.begin(), banks.end(), [&banks](const SFlashBank& bank) {
        return bank.id == banks.front().id;
    });
}

void CFlashPage::DrawBanks(const SFlashReport& flash) {
    const bool uniform = IsUniform(flash);
    CWidgets::Title(uniform ? pNandDb->Decode(flash.flash.banks.front().id).Description() : Tr("Different chips in the banks", "В банках разные микросхемы"), 27.0f);

    if (!ImGui::BeginTable("banks", 4, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX)) {
        return;
    }

    ImGui::TableSetupColumn("bank", ImGuiTableColumnFlags_WidthStretch, 0.12f);
    ImGui::TableSetupColumn("id", ImGuiTableColumnFlags_WidthStretch, uniform ? 0.44f : 0.36f);
    ImGui::TableSetupColumn("density", ImGuiTableColumnFlags_WidthStretch, uniform ? 0.24f : 0.14f);
    ImGui::TableSetupColumn("last", ImGuiTableColumnFlags_WidthStretch, uniform ? 0.20f : 0.38f);

    const auto cell = [](const std::string& text, const ImVec4& color) {
        ImGui::TableNextColumn();
        CWidgets::Text(text.empty() ? "-" : text, color);
    };

    ImGui::TableNextRow();
    cell(Tr("Bank", "Банк"), CTheme::kMuted);
    cell("Flash ID", CTheme::kMuted);
    cell(Tr("Density", "Плотность"), CTheme::kMuted);
    cell(uniform ? Tr("Dies", "Кристаллов") : Tr("Chip", "Микросхема"), CTheme::kMuted);

    for (const SFlashBank& bank : flash.flash.banks) {
        const SFlashInfo info = pNandDb->Decode(bank.id);
        ImGui::TableNextRow();
        cell(bank.position.empty() ? std::to_string(bank.number) : bank.position, CTheme::kText);
        ImGui::TableNextColumn();
        CWidgets::Mono(CText::Format("%02X %02X %02X %02X %02X %02X %02X %02X", bank.id[0], bank.id[1], bank.id[2], bank.id[3], bank.id[4], bank.id[5], bank.id[6], bank.id[7]), CTheme::kAccent);
        cell(info.Density(), CTheme::kText);
        if (uniform) {
            cell(info.dies > 0 ? std::to_string(info.dies) : "", CTheme::kText);
        }
        else {
            cell(info.Description(), CTheme::kText);
        }
    }
    ImGui::EndTable();
}
