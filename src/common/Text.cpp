#include "common/Text.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

std::string CText::Format(const char* pFormat, ...) {
    va_list arguments;
    va_start(arguments, pFormat);
    va_list copy;
    va_copy(copy, arguments);
    const int length = std::vsnprintf(nullptr, 0, pFormat, copy);
    va_end(copy);

    std::string out;
    if (length > 0) {
        out.resize(static_cast<size_t>(length) + 1);
        std::vsnprintf(&out[0], out.size(), pFormat, arguments);
        out.resize(static_cast<size_t>(length));
    }

    va_end(arguments);
    return out;
}

std::string CText::Trim(const std::string& s) {
    const size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    return s.substr(begin, s.find_last_not_of(" \t\r\n") - begin + 1);
}

bool CText::StartsWith(const std::string& s, const char* pPrefix) {
    return s.compare(0, std::strlen(pPrefix), pPrefix) == 0;
}

bool CText::Contains(const std::string& s, const char* pNeedle) {
    return s.find(pNeedle) != std::string::npos;
}

std::string CText::Size(uint64_t bytes) {
    static const char* const units[] = {
        "B",
        "KB",
        "MB",
        "GB",
        "TB",
        "PB"
    };

    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1000.0 && unit < 5) {
        value /= 1000.0;
        ++unit;
    }

    const int digits = unit == 0 ? 0 : value < 10 ? 2 : 1;
    return Format("%.*f %s", digits, value, units[unit]);
}

std::string CText::Number(uint64_t value) {
    const std::string digits = std::to_string(value);
    std::string out;
    for (size_t i = 0; i < digits.size(); ++i) {
        if (i != 0 && (digits.size() - i) % 3 == 0) {
            out.push_back(' ');
        }
        out.push_back(digits[i]);
    }
    return out;
}

std::string CText::JsonEscape(const std::string& s) {
    std::string out;
    for (const char c : s) {
        const auto code = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(c);
        }
        else if (code < 0x20) {
            out += Format("\\u%04x", static_cast<unsigned>(code));
        }
        else {
            out.push_back(c);
        }
    }
    return out;
}
