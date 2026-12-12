#pragma once

#include "common/Lang.h"

#include <imgui.h>

class CFlag { // small flags for the language list, 3:2
public:
    static constexpr float kWidth = 21.0f; // for a height of 14

    static void Draw(ELang lang, ImVec2 position, float height);

private:
    static void DrawRussian(ImVec2 position, ImVec2 size);
    static void DrawBritish(ImVec2 position, ImVec2 size);
};
