#include "gui/Theme.h"

#include "platform/WinHandle.h"
#include "platform/WinText.h"

#include <string>

namespace {
    constexpr ImVec4 kTransparent = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

    ImVec4 Fade(const ImVec4& color, float alpha) {
        return ImVec4(color.x, color.y, color.z, alpha);
    }
}

ImFont* CTheme::LoadFont(const char* pFile) {
    wchar_t windows[MAX_PATH] = {};
    GetWindowsDirectoryW(windows, MAX_PATH);
    const std::string path = CWinText::ToUtf8(windows) + "\\Fonts\\" + pFile;
    if (GetFileAttributesW(CWinText::ToWide(path).c_str()) == INVALID_FILE_ATTRIBUTES) {
        return nullptr;
    }
    return ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str());
}

void CTheme::LoadFonts() {
    ImFont* pRegular = LoadFont("segoeui.ttf");
    if (!pRegular) {
        pRegular = ImGui::GetIO().Fonts->AddFontDefault();
    }

    m_pBold = LoadFont("seguisb.ttf");
    if (!m_pBold) {
        m_pBold = pRegular;
    }

    m_pMono = LoadFont("consola.ttf");
    if (!m_pMono) {
        m_pMono = pRegular;
    }
}

void CTheme::Apply(float scale) {
    m_scale = scale;

    ImGuiStyle style;
    style.WindowPadding = ImVec2(0.0f, 0.0f);
    style.FramePadding = ImVec2(12.0f, 8.0f);
    style.CellPadding = ImVec2(6.0f, 5.0f);
    style.ItemSpacing = ImVec2(10.0f, 6.0f);
    style.ScrollbarSize = 10.0f;
    style.WindowRounding = kWindowRounding;
    style.ChildRounding = 0.0f;
    style.FrameRounding = kRounding;
    style.PopupRounding = kRounding;
    style.ScrollbarRounding = 5.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.FontSizeBase = kTextSize;
    SetColors(style);

    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;
    ImGui::GetStyle() = style;
}

void CTheme::SetColors(ImGuiStyle& style) {
    ImGui::StyleColorsDark(&style);

    struct SColor {
        ImGuiCol index;
        ImVec4 color;
    };

    const SColor colors[] = {
        {ImGuiCol_Text, kText},
        {ImGuiCol_TextDisabled, kMuted},
        {ImGuiCol_WindowBg, kBack},
        {ImGuiCol_ChildBg, kTransparent},
        {ImGuiCol_PopupBg, kBack},
        {ImGuiCol_Border, kOutline},
        {ImGuiCol_FrameBg, kTransparent},
        {ImGuiCol_FrameBgHovered, kTransparent},
        {ImGuiCol_FrameBgActive, kTransparent},
        {ImGuiCol_ScrollbarBg, kTransparent},
        {ImGuiCol_ScrollbarGrab, kOutline},
        {ImGuiCol_ScrollbarGrabHovered, kMuted},
        {ImGuiCol_ScrollbarGrabActive, kMuted},
        {ImGuiCol_Button, kRaised},
        {ImGuiCol_ButtonHovered, kRaisedHover},
        {ImGuiCol_ButtonActive, kRaisedHover},
        {ImGuiCol_Header, kRaised},
        {ImGuiCol_HeaderHovered, kRaised},
        {ImGuiCol_HeaderActive, kRaisedHover},
        {ImGuiCol_TextSelectedBg, Fade(kAccent, 0.35f)},
        {ImGuiCol_NavCursor, kAccent}
    };

    for (const SColor& row : colors) {
        style.Colors[row.index] = row.color;
    }
}
