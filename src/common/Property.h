#pragma once

#include <string>
#include <utility>
#include <vector>

struct SProperty {
    std::string name;
    std::string value;
};

class CPropertyGroup {
public:
    explicit CPropertyGroup(std::string title) : m_title(std::move(title)) {
    }

    void Add(std::string name, std::string value) {
        if (!value.empty()) {
            m_items.push_back({std::move(name), std::move(value)});
        }
    }

    const std::string& Title() const {
        return m_title;
    }

    const std::vector<SProperty>& Items() const {
        return m_items;
    }

private:
    std::string m_title;
    std::vector<SProperty> m_items;
};
