#include "gui/Widgets.h"

#include "common/Lang.h"
#include "gui/Theme.h"

void CWidgets::Text(const std::string& text) {
    ImGui::TextUnformatted(text.c_str(), text.c_str() + text.size());
}

void CWidgets::Text(const std::string& text, const ImVec4& color) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    Text(text);
    ImGui::PopStyleColor();
}

void CWidgets::Wrapped(const std::string& text, const ImVec4& color) {
    ImGui::PushTextWrapPos(0.0f);
    Text(text, color);
    ImGui::PopTextWrapPos();
}

void CWidgets::Title(const std::string& text, float size) {
    ImGui::PushFont(pTheme->Bold(), size);
    Text(text);
    ImGui::PopFont();
}

void CWidgets::Small(const std::string& text, const ImVec4& color) {
    ImGui::PushFont(nullptr, CTheme::kSmallSize);
    Text(text, color);
    ImGui::PopFont();
}

void CWidgets::Mono(const std::string& text, const ImVec4& color) {
    const float baseline = ImGui::GetFontBaked()->Ascent;
    ImGui::PushFont(pTheme->Mono(), CTheme::kMonoSize);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + baseline - ImGui::GetFontBaked()->Ascent);
    Text(text, color);
    ImGui::PopFont();
}

void CWidgets::Gap(float height) {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    ImGui::Dummy(ImVec2(0.0f, pTheme->Px(height)));
    ImGui::PopStyleVar();
}

bool CWidgets::PrimaryButton(const char* pLabel) {
    ImGui::PushStyleColor(ImGuiCol_Button, CTheme::kAccent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, CTheme::kAccentHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, CTheme::kAccent);
    ImGui::PushStyleColor(ImGuiCol_Text, CTheme::kBack);
    ImGui::PushFont(pTheme->Bold(), 0.0f);
    const float width = ImGui::CalcTextSize(pLabel).x + pTheme->Px(40.0f);
    const bool pressed = ImGui::Button(pLabel, ImVec2(width, pTheme->Px(kButtonHeight)));
    ImGui::PopFont();
    ImGui::PopStyleColor(4);
    return pressed;
}

bool CWidgets::TextButton(const char* pLabel, const ImVec4& color) {
    const ImVec2 text = ImGui::CalcTextSize(pLabel, nullptr, true);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(text.x, pTheme->Px(kButtonHeight));
    const bool pressed = ImGui::InvisibleButton(pLabel, size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    const ImVec4 hoverColor = color.x == CTheme::kMuted.x ? CTheme::kText : CTheme::kAccentHover;
    const ImVec2 position(origin.x, origin.y + (size.y - text.y) * 0.5f);
    const std::string visible = std::string(pLabel).substr(0, std::string(pLabel).find("##"));
    ImGui::GetWindowDrawList()->AddText(position, ImGui::GetColorU32(hovered ? hoverColor : color), visible.c_str());
    return pressed;
}

bool CWidgets::IconButton(EIcon icon, const char* pHint, float size) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float side = pTheme->Px(size);
    ImGui::PushID(pHint);
    const bool pressed = ImGui::Button("##icon", ImVec2(side, side));
    ImGui::PopID();
    if (ImGui::IsItemHovered()) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pTheme->Px(10.0f), pTheme->Px(6.0f)));
        ImGui::SetTooltip("%s", pHint);
        ImGui::PopStyleVar();
    }

    Icon(icon, ImVec2(origin.x + side * 0.5f, origin.y + side * 0.5f), CTheme::kText);
    return pressed;
}

bool CWidgets::IconButton(EIcon icon, const char* pLabel, float width, float height) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 text = ImGui::CalcTextSize(pLabel);
    const float iconWidth = pTheme->Px(14.0f);
    const float gap = pTheme->Px(8.0f);
    ImGui::PushID(pLabel);
    const bool pressed = ImGui::Button("##button", ImVec2(width, height));
    ImGui::PopID();

    const float left = origin.x + (width - iconWidth - gap - text.x) * 0.5f;
    Icon(icon, ImVec2(left + iconWidth * 0.5f, origin.y + height * 0.5f), CTheme::kText);
    ImGui::GetWindowDrawList()->AddText(ImVec2(left + iconWidth + gap, origin.y + (height - text.y) * 0.5f), ImGui::GetColorU32(CTheme::kText), pLabel);
    return pressed;
}

void CWidgets::Icon(EIcon icon, ImVec2 center, const ImVec4& color) {
    ImDrawList* pList = ImGui::GetWindowDrawList();
    const ImU32 ink = ImGui::GetColorU32(color);
    const float line = pTheme->Px(1.6f);
    switch (icon) {
        case EIcon::Close: {
            const float r = pTheme->Px(5.0f);
            pList->AddLine(ImVec2(center.x - r, center.y - r), ImVec2(center.x + r, center.y + r), ink, line);
            pList->AddLine(ImVec2(center.x + r, center.y - r), ImVec2(center.x - r, center.y + r), ink, line);
            break;
        }
        case EIcon::Refresh: {
            const float r = pTheme->Px(5.0f);
            const float tip = pTheme->Px(3.2f);
            pList->PathArcTo(center, r, 0.0f, 5.5f, 24);
            pList->PathStroke(ink, line);
            const ImVec2 end(center.x + r * 0.71f, center.y - r * 0.71f);
            pList->AddLine(end, ImVec2(end.x, end.y - tip), ink, line);
            pList->AddLine(end, ImVec2(end.x - tip, end.y), ink, line);
            break;
        }
        case EIcon::Arrow: {
            const float r = pTheme->Px(4.0f);
            pList->PathLineTo(ImVec2(center.x - r, center.y - r * 0.5f));
            pList->PathLineTo(ImVec2(center.x, center.y + r * 0.5f));
            pList->PathLineTo(ImVec2(center.x + r, center.y - r * 0.5f));
            pList->PathStroke(ink, line);
            break;
        }
    }
}

void CWidgets::Stat(const char* pLabel, const std::string& value) {
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    Title(value.empty() ? "-" : value, 27.0f);
    Small(pLabel, CTheme::kMuted);
    ImGui::PopStyleVar();
    ImGui::EndGroup();
}

void CWidgets::Properties(const CPropertyGroup& group) {
    if (group.Items().empty()) {
        return;
    }

    ImGui::PushFont(pTheme->Bold(), 0.0f);
    Text(group.Title());
    ImGui::PopFont();
    if (ImGui::BeginTable(group.Title().c_str(), 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX)) {
        ImGui::TableSetupColumn("name", ImGuiTableColumnFlags_WidthStretch, 0.38f);
        ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch, 0.62f);
        for (const SProperty& item : group.Items()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            Wrapped(item.name, CTheme::kMuted);
            ImGui::TableNextColumn();
            Wrapped(item.value, CTheme::kText);
            if (ImGui::IsItemHovered()) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pTheme->Px(10.0f), pTheme->Px(6.0f)));
                ImGui::SetTooltip("%s", Tr("Click to copy", "Нажмите, чтобы скопировать"));
                ImGui::PopStyleVar();
            }
            if (ImGui::IsItemClicked()) {
                ImGui::SetClipboardText(item.value.c_str());
            }
        }
        ImGui::EndTable();
    }

    Gap(16.0f);
}

std::string CWidgets::Shorten(const std::string& text, float width) {
    if (ImGui::CalcTextSize(text.c_str()).x <= width) {
        return text;
    }

    std::string out = text;
    while (!out.empty() && ImGui::CalcTextSize((out + "...").c_str()).x > width) {
        while (out.size() > 1 && (static_cast<unsigned char>(out.back()) & 0xC0) == 0x80) { // the tail of a UTF-8 character
            out.pop_back();
        }
        out.pop_back();
    }
    return out + "...";
}
