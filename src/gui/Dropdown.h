#pragma once

#include <imgui.h>

#include <functional>
#include <string>
#include <vector>

struct SDropdownItem {
    std::string text;
    std::function<void(ImVec2 position, float height)> icon; // optional, drawn before the text
    float iconWidth = 0.0f;
};

class CDropdown { // button that opens a rounded list
public:
    explicit CDropdown(const char* pId) : m_pId(pId) { }

    bool Draw(const std::vector<SDropdownItem>& items, size_t& selected, float height, float listWidth); // true when another item was picked
    static float Width(const SDropdownItem& item);

    bool IsOpen() const {
        return m_open;
    }

private:
    static void DrawItem(const SDropdownItem& item, ImVec2 origin, float height);

    const char* m_pId;
    bool m_open = false;
};
