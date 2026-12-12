#include "gui/Flag.h"

#include "gui/Theme.h"

void CFlag::Draw(ELang lang, ImVec2 position, float height) {
    const ImVec2 size(height * 1.5f, height);
    if (lang == ELang::Russian) {
        DrawRussian(position, size);
        return;
    }
    DrawBritish(position, size);
}

void CFlag::DrawRussian(ImVec2 position, ImVec2 size) {
    const ImVec4 stripes[] = {
        HexColor(0xFFFFFF),
        HexColor(0x0039A6),
        HexColor(0xD52B1E)
    };

    const float height = size.y / 3.0f;
    for (int i = 0; i < 3; ++i) {
        const float top = position.y + height * static_cast<float>(i);
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(position.x, top), ImVec2(position.x + size.x, top + height), ImGui::GetColorU32(stripes[i]));
    }
}

// taken from github, thanks
void CFlag::DrawBritish(ImVec2 position, ImVec2 size) {
    const ImU32 blue = ImGui::GetColorU32(HexColor(0x012169));
    const ImU32 white = ImGui::GetColorU32(HexColor(0xFFFFFF));
    const ImU32 red = ImGui::GetColorU32(HexColor(0xC8102E));
    const float unit = size.y / 40.0f;
    const ImVec2 end(position.x + size.x, position.y + size.y);
    const ImVec2 center(position.x + size.x * 0.5f, position.y + size.y * 0.5f);

    ImDrawList* pList = ImGui::GetWindowDrawList();
    pList->PushClipRect(position, end, true);
    pList->AddRectFilled(position, end, blue);
    pList->AddLine(position, end, white, unit * 8.0f);
    pList->AddLine(ImVec2(end.x, position.y), ImVec2(position.x, end.y), white, unit * 8.0f);
    pList->AddLine(position, end, red, unit * 3.0f);
    pList->AddLine(ImVec2(end.x, position.y), ImVec2(position.x, end.y), red, unit * 3.0f);
    pList->AddRectFilled(ImVec2(center.x - unit * 6.5f, position.y), ImVec2(center.x + unit * 6.5f, end.y), white);
    pList->AddRectFilled(ImVec2(position.x, center.y - unit * 6.5f), ImVec2(end.x, center.y + unit * 6.5f), white);
    pList->AddRectFilled(ImVec2(center.x - unit * 4.0f, position.y), ImVec2(center.x + unit * 4.0f, end.y), red);
    pList->AddRectFilled(ImVec2(position.x, center.y - unit * 4.0f), ImVec2(end.x, center.y + unit * 4.0f), red);
    pList->PopClipRect();
}
