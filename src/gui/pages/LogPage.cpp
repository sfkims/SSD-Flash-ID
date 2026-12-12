#include "gui/pages/LogPage.h"

#include "gui/Theme.h"
#include "gui/Widgets.h"

void CLogPage::Draw(const SDriveState& state) {
    std::string text = Text(state);
    if (text.empty()) {
        CWidgets::Wrapped(Tr("No commands have been sent.", "Команды еще не отправлялись."), CTheme::kMuted);
        return;
    }

    ImGui::PushFont(pTheme->Mono(), CTheme::kMonoSize);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    ImGui::InputTextMultiline("##log", &text[0], text.size() + 1, ImVec2(-1.0f, -1.0f), ImGuiInputTextFlags_ReadOnly); // the text can be selected and copied
    ImGui::PopStyleVar();
    ImGui::PopFont();
}

std::string CLogPage::Text(const SDriveState& state) {
    std::string text;
    for (const std::string& line : state.report.tracer.Lines()) {
        text += line + "\n";
    }

    if (state.flash) {
        for (const std::string& line : state.flash->tracer.Lines()) {
            text += line + "\n";
        }

        for (const SDump& dump : state.flash->tracer.Dumps()) { // the raw vendor responses, for diagnosing a drive
            text += "\n--- " + dump.name + "\n" + dump.data.HexDump();
        }
    }
    return text;
}
