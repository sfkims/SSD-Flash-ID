#pragma once

#include "common/Property.h"

#include <imgui.h>

enum class EIcon {
    Close,
    Refresh,
    Arrow
};

class CWidgets {
public:
    static constexpr float kButtonHeight = 36.0f;

    static void Text(const std::string& text);
    static void Text(const std::string& text, const ImVec4& color);
    static void Wrapped(const std::string& text, const ImVec4& color);
    static void Title(const std::string& text, float size);
    static void Small(const std::string& text, const ImVec4& color);
    static void Mono(const std::string& text, const ImVec4& color); // on the same baseline as the normal text
    static void Gap(float height); // the only vertical distance between two blocks

    static bool PrimaryButton(const char* pLabel);
    static bool TextButton(const char* pLabel, const ImVec4& color);
    static bool IconButton(EIcon icon, const char* pHint, float size);
    static bool IconButton(EIcon icon, const char* pLabel, float width, float height);
    static void Icon(EIcon icon, ImVec2 center, const ImVec4& color);

    static void Stat(const char* pLabel, const std::string& value);
    static void Properties(const CPropertyGroup& group); // a click copies the value
    static std::string Shorten(const std::string& text, float width); // "Very long na..."
};
