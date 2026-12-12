#pragma once

#include <atomic>
#include <memory>

enum class ELang {
    English,
    Russian
};

class CLang {
public:
    void Set(ELang lang) {
        m_lang = lang;
    }

    ELang Get() const {
        return m_lang;
    }

    const char* Pick(const char* en, const char* ru) const {
        return m_lang == ELang::Russian ? ru : en;
    }

private:
    std::atomic<ELang> m_lang{ELang::English};
};

inline const std::unique_ptr<CLang> pLang = std::make_unique<CLang>();

inline const char* Tr(const char* en, const char* ru) {
    return pLang->Pick(en, ru);
}
