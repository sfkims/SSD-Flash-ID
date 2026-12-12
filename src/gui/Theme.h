#pragma once

#include <imgui.h>

#include <memory>

constexpr ImVec4 HexColor(unsigned rgb) {
    return ImVec4(static_cast<float>((rgb >> 16) & 0xFF) / 255.0f, static_cast<float>((rgb >> 8) & 0xFF) / 255.0f, static_cast<float>(rgb & 0xFF) / 255.0f, 1.0f);
}

class CTheme {
public:
    static constexpr ImVec4 kBack = HexColor(0x0D0F10);
    static constexpr ImVec4 kAccent = HexColor(0x2ED071);
    static constexpr ImVec4 kAccentHover = HexColor(0x5FE095);
    static constexpr ImVec4 kText = HexColor(0xE4E7E8);
    static constexpr ImVec4 kMuted = HexColor(0x8D9598);
    static constexpr ImVec4 kRaised = HexColor(0x1A1E20);
    static constexpr ImVec4 kRaisedHover = HexColor(0x262B2E);
    static constexpr ImVec4 kLine = HexColor(0x212527);
    static constexpr ImVec4 kOutline = HexColor(0x2A2F32);
    static constexpr ImVec4 kError = HexColor(0xF47C70);

    static constexpr float kWindowRounding = 14.0f;
    static constexpr float kRounding = 8.0f;
    static constexpr float kTextSize = 20.0f; // line height: 20 px of Segoe UI are 15 px in CSS
    static constexpr float kSmallSize = 17.0f;
    static constexpr float kMonoSize = 18.0f;

    void LoadFonts();
    void Apply(float scale); // 1.0 = 96 DPI

    float Px(float value) const { // design pixels to screen pixels
        return value * m_scale;
    }

    ImFont* Bold() const {
        return m_pBold;
    }

    ImFont* Mono() const {
        return m_pMono;
    }

private:
    static ImFont* LoadFont(const char* pFile);
    static void SetColors(ImGuiStyle& style);

    float m_scale = 1.0f;
    ImFont* m_pBold = nullptr;
    ImFont* m_pMono = nullptr;
};

inline const std::unique_ptr<CTheme> pTheme = std::make_unique<CTheme>();
