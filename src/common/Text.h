#pragma once

#include <cstdint>
#include <string>

#if defined(__GNUC__) || defined(__clang__)
#define SFI_PRINTF_FORMAT __attribute__((format(printf, 1, 2)))
#else
#define SFI_PRINTF_FORMAT
#endif

class CText {
public:
    SFI_PRINTF_FORMAT static std::string Format(const char* pFormat, ...);
    static std::string Trim(const std::string& s);
    static bool StartsWith(const std::string& s, const char* pPrefix);
    static bool Contains(const std::string& s, const char* pNeedle);

    static std::string Size(uint64_t bytes);   // "1.00 TB", decimal units as on the label
    static std::string Number(uint64_t value); // "1 234 567"
    static std::string JsonEscape(const std::string& s);
};
