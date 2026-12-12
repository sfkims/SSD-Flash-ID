#include "gui/Dropdown.h"

#include "gui/Theme.h"
#include "gui/Widgets.h"

#include <algorithm>

namespace {
    constexpr float kPadding = 12.0f;
    constexpr float kGap = 8.0f;
    constexpr float kIconHeight = 14.0f;
    constexpr float kArrowWidth = 10.0f;
    constexpr float kItemHeight = 34.0f;
}

float CDropdown::Width(const SDropdownItem& item) {
    const float icon = item.icon ? pTheme->Px(item.iconWidth + kGap) : 0.0f;
    return icon + ImGui::CalcTextSize(item.text.c_str()).x + pTheme->Px(kPadding * 2.0f + kGap + kArrowWidth);
}

void CDropdown::DrawItem(const SDropdownItem& item, ImVec2 origin, float height) {
    float left = origin.x + pTheme->Px(kPadding);
    if (item.icon) {
        const float iconHeight = pTheme->Px(kIconHeight);
        item.icon(ImVec2(left, origin.y + (height - iconHeight) * 0.5f), iconHeight);
        left += pTheme->Px(item.iconWidth + kGap);
    }

    const float top = origin.y + (height - ImGui::GetTextLineHeight()) * 0.5f;
    ImGui::GetWindowDrawList()->AddText(ImVec2(left, top), ImGui::GetColorU32(ImGuiCol_Text), item.text.c_str());
}

bool CDropdown::Draw(const std::vector<SDropdownItem>& items, size_t& selected, float height, float listWidth) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(Width(items[selected]), pTheme->Px(height));
    ImGui::PushID(m_pId);
    if (ImGui::Button("##button", size)) {
        ImGui::OpenPopup("list");
    }

    DrawItem(items[selected], origin, size.y);
    CWidgets::Icon(EIcon::Arrow, ImVec2(origin.x + size.x - pTheme->Px(kPadding + kArrowWidth * 0.5f), origin.y + size.y * 0.5f), CTheme::kMuted);

    const float width = std::max(pTheme->Px(listWidth), size.x);
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float left = std::min(origin.x, display.x - width - pTheme->Px(24.0f));
    ImGui::SetNextWindowPos(ImVec2(left, origin.y + size.y + pTheme->Px(6.0f)));
    ImGui::SetNextWindowSize(ImVec2(width, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pTheme->Px(4.0f), pTheme->Px(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

    bool changed = false;
    m_open = ImGui::BeginPopup("list", ImGuiWindowFlags_NoMove);
    if (m_open) {
        for (size_t i = 0; i < items.size(); ++i) {
            const ImVec2 itemOrigin = ImGui::GetCursorScreenPos();
            const ImVec2 itemSize(ImGui::GetContentRegionAvail().x, pTheme->Px(kItemHeight));
            ImGui::PushID(static_cast<int>(i));
            const bool pressed = ImGui::InvisibleButton("##item", itemSize);
            ImGui::PopID();
            if (ImGui::IsItemHovered()) {
                ImGui::GetWindowDrawList()->AddRectFilled(itemOrigin, ImVec2(itemOrigin.x + itemSize.x, itemOrigin.y + itemSize.y), ImGui::GetColorU32(CTheme::kRaised), pTheme->Px(6.0f));
            }

            ImGui::PushStyleColor(ImGuiCol_Text, i == selected ? CTheme::kAccent : CTheme::kText);
            DrawItem(items[i], itemOrigin, itemSize.y);
            ImGui::PopStyleColor();
            if (pressed) {
                changed = i != selected;
                selected = i;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(2);
    ImGui::PopID();
    return changed;
}
