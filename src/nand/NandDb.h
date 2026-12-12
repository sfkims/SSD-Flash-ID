#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

using FlashId = std::array<uint8_t, 8>;

struct SFlashInfo { // empty and zero fields are unknown
    std::string manufacturer; // "Intel"
    std::string tech;         // "144L(N38A)"
    std::string cell;         // "QLC"
    std::string page;         // "16k"
    int dies = 0;             // dies behind one CE
    int densityGbit = 0;      // capacity behind one CE

    std::string Description() const; // "Intel 144L(N38A) QLC"
    std::string Density() const;     // "1 Tb"
};

class CNandDb {
public:
    const char* Manufacturer(uint8_t id) const; // nullptr if unknown
    SFlashInfo Decode(const FlashId& id) const;
    bool IsValidId(const uint8_t* pData, size_t length) const; // false for padding, text and user data

    static std::string ToString(const FlashId& id); // "0x89,0xd3,..."

private:
    static bool IsSolidigmLayout(const FlashId& id);
    static const char* CellType(const FlashId& id);
    static const char* PageSize(const FlashId& id);
    static std::string YmtcTech(const FlashId& id);
};

inline const std::unique_ptr<CNandDb> pNandDb = std::make_unique<CNandDb>();
